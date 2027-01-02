/*
 * c/src/codegen_ty.c — the layout bridge + node attrs (T6a split of the
 * codegen core, card 13844): AST type nodes -> BlccTy views, the struct
 * definition table (era struct_defs: fwd/def, redefinition LOUD, the
 * imm-bit posture), the fp-member walk, and the Node.attrs readers the
 * prologue/section/liveness laws consume. CENSUS: .tmp/T6a-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern size_t strlen(const char *s);
extern void sh_write(long fd, const void *buf, long n);
extern void sh_exit(long code);

/* ---- the layout bridge (AST type nodes -> BlccTy views) ------------- */

const BlccTy *cg_conv_ty(BlccCodegen *g, BlccNode *node)
{
	BlccCtx *c = g->c;

	switch (node->kind) {
	case BLCC_AST_BUILTIN_TYPE: {
		int bid = blcc_ty_builtin_id(node->text);

		if (bid >= 0) {
			return blcc_ty_builtin(c, bid, g->path, node->line,
			    node->col);
		}
		return blcc_ty_predef_typedef(c, node->text, g->path,
		    node->line, node->col);
	}
	case BLCC_AST_PTR_TYPE:
		return blcc_ty_ptr(c, cg_conv_ty(g, node->kids[0]), g->path,
		    node->line, node->col);
	case BLCC_AST_ARRAY_TYPE:
		if (node->imm == 1) {
			return blcc_ty_array(c, cg_conv_ty(g, node->kids[0]),
			    0, BLCC_ARR_FAM, g->path, node->line, node->col);
		}
		if (node->n_kids < 2) {
			return blcc_ty_array(c, cg_conv_ty(g, node->kids[0]),
			    0, BLCC_ARR_INCOMPLETE, g->path, node->line,
			    node->col);
		}
		if (node->kids[1]->kind == BLCC_AST_INT_LIT) {
			return blcc_ty_array(c, cg_conv_ty(g, node->kids[0]),
			    (long)node->kids[1]->imm, BLCC_ARR_OK, g->path,
			    node->line, node->col);
		}
		/* Constant-expression bound (e.g. (1<<n), 23+2, sizeof
		 * arithmetic): fold through the existing parse kernel
		 * (enum + sizeof aware) instead of panicking. A bound
		 * the fold refuses (a genuine VLA / runtime value) is
		 * still an ICE — the oracle's LOUD wall stands. */
		{
			long v;

			if (g->fp != 0
			    && blcc_fold_truthy(g->fp, node->kids[1], &v)) {
				return blcc_ty_array(c,
				    cg_conv_ty(g, node->kids[0]), v,
				    BLCC_ARR_OK, g->path, node->line,
				    node->col);
			}
		}
		cg_panic("vla array type");
		return 0;
	case BLCC_AST_FUNC_TYPE:
		return blcc_ty_func(c, cg_conv_ty(g, node->kids[0]), g->path,
		    node->line, node->col);
	case BLCC_AST_QUALIFIED:
		return blcc_ty_qual(c, cg_conv_ty(g, node->kids[0]), g->path,
		    node->line, node->col);
	case BLCC_AST_STRUCT_TYPE:
		return blcc_ty_view(c, node->text, (int)(node->imm & 1),
		    g->path, node->line, node->col);
	case BLCC_AST_TYPE_OF: {
		/* T11-pre gap 1 fallback: a typeof(expr) the parse-time
		 * light mirror could not type — resolve via cg_expr_ty
		 * (the codegen type-of-expression face). */
		const BlccTy *ot = node->n_kids > 0
		    ? cg_expr_ty(g, node->kids[0]) : 0;

		if (ot == 0) {
			cg_panic("typeof operand untypeable");
		}
		if ((node->imm & 1) != 0) {
			/* T11-pre29: __auto_type value conversion —
			 * decay, then drop top qualifiers. */
			ot = cg_decay(g, ot);
			if (ot->kind == BLCC_TY_QUAL) {
				ot = ot->inner;
			}
		}
		return ot;
	}
	default:
		cg_panic("ast type node");
		return 0;
	}
}

BlccSD *cg_sd_find(BlccCodegen *g, const char *tag)
{
	int i;

	for (i = 0; i < g->n_sd; i++) {
		if (strcmp(g->sd[i].tag, tag) == 0) {
			return &g->sd[i];
		}
	}
	return 0;
}

static BlccSD *cg_sd_add(BlccCodegen *g, const char *tag)
{
	if (g->n_sd == g->cap_sd) {
		int nc = g->cap_sd ? g->cap_sd * 2 : 16;
		BlccSD *nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(BlccSD) * (size_t)nc);
		int i;

		if (nv == 0) {
			return 0;
		}
		for (i = 0; i < g->n_sd; i++) {
			nv[i] = g->sd[i];
		}
		g->sd = nv;
		g->cap_sd = nc;
	}
	g->sd[g->n_sd].tag = tag;
	g->sd[g->n_sd].node = 0;
	g->sd[g->n_sd].ms = 0;
	g->sd[g->n_sd].n = 0;
	return &g->sd[g->n_sd++];
}

/* era _collect StructDecl arm + _stmt StructDecl arm: the (re)defini-
 * tion law, then the layout registration (tm_def over converted mem-
 * bers; the bitfield width rides the wrapper imm, era None = -1). */
void cg_reg_struct(BlccCodegen *g, BlccNode *sdn, int at_file)
{
	BlccSD *sd = cg_sd_find(g, sdn->text);
	int has_members = (int)(sdn->imm & 1);
	int is_union = (int)((sdn->imm >> 1) & 1);
	int i;

	if (!has_members) {
		if (sd == 0) {
			BlccSD *ns = cg_sd_add(g, sdn->text);

			if (ns != 0) {
				blcc_tm_fwd(&g->tm, sdn->text);
			}
		}
		return;
	}
	if (sd != 0 && sd->node != 0) {
		if (!at_file && sd->node == sdn) {
			return; /* SAME node re-registered (era W-P twin) */
		}
		cg_err(g, sdn, "sema", sdn->text,
		    cg_fmt(g->c, "redefinition of struct '%s'", sdn->text));
		return;
	}
	if (sd == 0) {
		sd = cg_sd_add(g, sdn->text);
		if (sd == 0) {
			return;
		}
	}
	sd->node = sdn;
	sd->is_union = is_union;
	sd->n = (int)sdn->n_kids;
	sd->ms = blcc_arena_alloc(&g->c->arena,
	    sizeof(BlccTyMember) * (size_t)(sdn->n_kids > 0 ? sdn->n_kids : 1));
	if (sd->ms == 0) {
		return;
	}
	for (i = 0; i < (int)sdn->n_kids; i++) {
		BlccNode *w = sdn->kids[i];

		sd->ms[i].name = w->text;
		sd->ms[i].ty = cg_conv_ty(g, w->kids[0]);
		sd->ms[i].width = w->imm > 0 ? (long)w->imm - 1 : -1;
	}
	if (g->fail) {
		return;
	}
	blcc_tm_def(&g->tm, sdn->text, is_union, sd->ms, sd->n);
	blcc_tm_packed(&g->tm, sdn->text, (int)((sdn->imm >> 2) & 1));
}

/* era _struct_has_fp (types/type_map.py:1314): float/double ANYWHERE
 * through the registered member walk (by-value struct cannot cycle;
 * _seen belt: the registry walk already terminates by depth). */
int cg_struct_has_fp(BlccCodegen *g, const BlccTy *ty)
{
	BlccSD *sd;
	int i;

	if (ty->kind != BLCC_TY_STRUCT) {
		return 0;
	}
	sd = cg_sd_find(g, ty->tag);
	if (sd == 0 || sd->node == 0 || sd->n == 0) {
		return 0; /* undefined/empty: nothing fp to find */
	}
	for (i = 0; i < sd->n; i++) {
		const BlccTy *m = sd->ms[i].ty;

		if (cg_ty_is_fp(m)) {
			return 1;
		}
		if (m->kind == BLCC_TY_ARRAY) {
			const BlccTy *e = m->inner;

			while (e != 0 && e->kind == BLCC_TY_QUAL) {
				e = e->inner;
			}
			if (e != 0 && (cg_ty_is_fp(e)
			        || (e->kind == BLCC_TY_STRUCT
			            && cg_struct_has_fp(g, e)))) {
				return 1;
			}
		}
		if (m->kind == BLCC_TY_STRUCT && cg_struct_has_fp(g, m)) {
			return 1;
		}
	}
	return 0;
}

/* ---- node attrs (era Node.attrs tuples; the parser T6a wiring) ----- */

const char *cg_attr_section(BlccNode *n)
{
	int i;

	for (i = 0; i < n->n_attrs; i++) {
		if (strcmp(n->attrs[i].nm, "section") == 0) {
			return n->attrs[i].str;
		}
	}
	return 0;
}

const char *cg_attr_str(BlccNode *n, const char *nm)
{
	int i;

	for (i = 0; i < n->n_attrs; i++) {
		if (strcmp(n->attrs[i].nm, nm) == 0) {
			return n->attrs[i].str;
		}
	}
	return 0;
}

int cg_attr_has(BlccNode *n, const char *nm)
{
	int i;

	for (i = 0; i < n->n_attrs; i++) {
		if (strcmp(n->attrs[i].nm, nm) == 0) {
			return 1;
		}
	}
	return 0;
}

long cg_attr_aligned(BlccNode *n)
{
	int i;

	for (i = 0; i < n->n_attrs; i++) {
		if (strcmp(n->attrs[i].nm, "aligned") == 0) {
			/* era: al = 16 if the arg is bare; parser folded
			 * the argument into the attr record (0 = bare). */
			return n->attrs[i].arg != 0
			    ? (long)n->attrs[i].arg->imm : 16;
		}
	}
	return 0;
}
