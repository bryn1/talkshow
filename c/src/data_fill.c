/*
 * c/src/data_fill.c — the array fill plan (era _fill_plan/_whole_elem/
 * _leaf_cap, type_map.py:1009-1092: ONE shared item stream, brace
 * elision, tail zero as ONE run; T6c card 13863). The plan feeds
 * data_bytes.c; the stream writer rides data.c. CENSUS: .tmp/
 * T6c-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

void df_bvec_push(BlccCodegen *g, BlccBVec *v, int kind, long val,
                  const char *lab)
{
	BlccCtx *c = g->c;

	if (v->n == v->cap) {
		long nc = v->cap ? v->cap * 2 : 16;
		BlccByte *ne = blcc_arena_alloc(&c->arena,
		    sizeof(BlccByte) * (size_t)nc);
		int i;

		if (ne == 0) {
			return;
		}
		for (i = 0; i < v->n; i++) {
			ne[i] = v->e[i];
		}
		v->e = ne;
		v->cap = (int)nc;
	}
	v->e[v->n].kind = kind;
	v->e[v->n].v = val;
	v->e[v->n].lab = lab;
	v->n++;
}

long df_bytelen(BlccBVec *v)
{
	long t = 0;
	int i;

	for (i = 0; i < v->n; i++) {
		t += v->e[i].kind == 0 ? 1 : (v->e[i].kind == 2 ? v->e[i].v : 8);
	}
	return t;
}

static void plan_init_add(BlccCodegen *g, Plan *p, long off,
                          const BlccTy *ety, BlccNode *node);

typedef struct FillCtx {
	BlccCodegen *g;
	BlccNode **items;
	int n_items;
	Plan *plan;
	int pos;
} FillCtx;

int whole_elem(const BlccTy *inner, BlccNode *it)
{
	const BlccTy *el;

	if (it->kind == BLCC_AST_INIT_LIST) {
		return 1;
	}
	if (it->kind != BLCC_AST_STR_LIT || df_untype(inner)->kind
	    != BLCC_TY_ARRAY) {
		return 0;
	}
	el = df_untype(df_untype(inner)->inner);
	return el != 0 && el->kind == BLCC_TY_BUILTIN
	    && blcc_ty_builtin_size(el->bid) == 1;
}

/* era _leaf_cap: scalar slots one value of ty holds (0 = aggregate). */
long leaf_cap(const BlccTy *ty)
{
	ty = df_untype(ty);
	if (ty->kind == BLCC_TY_ARRAY && ty->arrkind == BLCC_ARR_OK) {
		return ty->len * leaf_cap(ty->inner);
	}
	return ty->kind == BLCC_TY_STRUCT ? 0 : 1;
}

static void fill_arr(FillCtx *fx, const BlccTy *a_ty, long base)
{
	BlccCodegen *g = fx->g;
	const BlccTy *inner = df_untype(a_ty->inner);
	long n = a_ty->len;
	long esz = cg_size(g, inner, 0);
	long i = 0;

	if (g->fail) {
		return;
	}
	while (i < n) {
		BlccNode *it;
		long off = base + i * esz;

		if (fx->pos >= fx->n_items) {
			df_bvec_push(g, &fx->plan->v, 2, esz * (n - i), 0);
			return;
		}
		it = fx->items[fx->pos];
		if (it->kind == BLCC_AST_ZERO_FILL) {
			fx->pos++;
			df_bvec_push(g, &fx->plan->v, 2, esz, 0);
			i++;
			continue;
		}
		if (inner->kind == BLCC_TY_ARRAY
		    && !whole_elem(inner, it)) {
			int mark = fx->plan->v.n;

			fill_arr(fx, inner, off);   /* elide: fill this row */
			if (fx->plan->v.n == mark) {
				return;         /* stream dry mid-row */
			}
			i++;
			continue;
		}
		fx->pos++;
		plan_init_add(g, fx->plan, off, a_ty->inner, it);
		i++;
	}
}

long df_fill_plan(BlccCodegen *g, const BlccTy *aty,
                  BlccNode **items, int n_items, Plan *plan)
{
	FillCtx fx;

	fx.g = g;
	fx.items = items;
	fx.n_items = n_items;
	fx.plan = plan;
	fx.pos = 0;
	fill_arr(&fx, df_untype(aty), 0);
	return fx.pos;
}

static void plan_init_add(BlccCodegen *g, Plan *p, long off,
                          const BlccTy *ety, BlccNode *node)
{
	BlccCtx *c = g->c;

	if (p->n_it == p->cap_it) {
		int nc = p->cap_it ? p->cap_it * 2 : 16;
		PlanItem *ni = blcc_arena_alloc(&c->arena,
		    sizeof(PlanItem) * (size_t)nc);
		int i;

		if (ni == 0) {
			return;
		}
		for (i = 0; i < p->n_it; i++) {
			ni[i] = p->it[i];
		}
		p->it = ni;
		p->cap_it = nc;
	}
	p->it[p->n_it].off = off;
	p->it[p->n_it].ety = ety;
	p->it[p->n_it].node = node;
	df_bvec_push(g, &p->v, 3, p->n_it, 0);
	p->n_it++;
}
