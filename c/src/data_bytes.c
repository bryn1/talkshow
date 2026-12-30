/*
 * reason: the era _bytes_of switch is one law; the fill plan
 * c/src/data_bytes.c — the initializer byte-stream (era data.py
 * _bytes_of + _fill_plan + the scalar brace door, T6c card 13863).
 * Emits the ('b',byte) ('q',label) ('z',count) stream for one object;
 * the stream writer (data.c) turns it into .byte/.quad/.zero lines.
 * CENSUS: .tmp/T6c-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* leaf count (era _leaf_count): brace lists recurse, strings count
 * their NUL, anything else is one leaf. */
static long df_leaf_count(BlccNode *it)
{
	long t = 0;
	int i;

	if (it->kind == BLCC_AST_INIT_LIST) {
		for (i = 0; i < it->n_kids; i++)
			t += df_leaf_count(it->kids[i]);
	} else if (it->kind == BLCC_AST_STR_LIT) {
		t += (long)it->len + 1;
	} else {
		t += 1;
	}
	return t;
}

/* member type by layout-slot name (recurses into anonymous nests);
 * lay.slots vs sd->ms counts drift by one (task_struct 119 vs 120),
 * so named slots must not be read by index. */
static const BlccTy *df_member_ty(BlccCodegen *g, BlccSD *sd, int i,
                                  const char *name)
{
	const BlccTy *m = name != 0 ? cg_sd_member(g, sd, name) : 0;

	return m != 0 ? m : (i >= 0 && i < sd->n ? sd->ms[i].ty : 0);
}

/* ---- the one bytes engine (era _bytes_of, ctx "global") -------------- */
void df_bytes(BlccCodegen *g, const BlccTy *ty0, BlccNode *init,
              BlccNode *at, BlccBVec *out)
{
	BlccCtx *c = g->c;
	const BlccTy *ty = df_untype(ty0);

	if (g->fail) {
		return;
	}
	if (init != 0 && init->kind == BLCC_AST_ZERO_FILL) {
		long sz = cg_size(g, ty, at);

		if (g->fail) {
			return;
		}
		df_bvec_push(g, out, 2, sz, 0);
		return;
	}
	if (init != 0 && init->kind == BLCC_AST_COMPOUND_LIT) {
		BlccNode *lit = init;
		const BlccTy *lty = df_untype(cg_conv_ty(g, lit->kids[0]));

		if ((lty->kind == BLCC_TY_ARRAY || lty->kind == BLCC_TY_STRUCT)
		    && (ty->kind == BLCC_TY_BUILTIN || ty->kind == BLCC_TY_PTR)) {
			long sz = cg_size(g, ty, at);

			if (sz != 8) {
				df_err_set(g, lit, "address initializer needs "
				           "an 8-byte pointer type (§4)",
				           "initializer");
				return;
			}
			df_bvec_push(g, out, 1, 0, df_anon(g, lit));
			return;
		}
		init = lit->kids[1];               /* byte-equal braces */
	}
	if (ty->kind == BLCC_TY_STRUCT && ty->is_union
	    && init != 0 && init->kind == BLCC_AST_INIT_LIST) {
		/* union materialization: bytes + one label window per q-run */
		BlccTyLayout lay;
		unsigned char *buf;
		const char **labs;
		BlccNode **items = init->kids;
		int n_items = (int)init->n_kids;
		int i;

		if (blcc_ty_layout(&g->tm, ty, ty, &lay) != 0) {
			cg_ice(g, "union layout (T6c)");
			return;
		}
		buf = blcc_arena_alloc(&c->arena, (size_t)lay.total);
		labs = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * (size_t)(lay.total + 1));
		if (buf == 0 || labs == 0) {
			return;
		}
		{
			int z;

			for (z = 0; z < lay.total; z++) {
				buf[z] = 0;
				labs[z] = 0;
			}
			labs[lay.total] = 0;
		}
		for (i = 0; i < lay.n_slots; i++) {
			BlccBVec sub;

			if (lay.slots[i].is_bit) {
				if (i < n_items
				    && items[i]->kind != BLCC_AST_ZERO_FILL) {
					/* era union twin: the value lands at bit 0
					 * of the zeroed extent, masked to w bits. */
					DfBfSup s;
					int p;

					if (!df_bf_collect(g, items[i],
					    &lay.slots[i].bit, &s)) {
						return;
					}
					for (p = 0; p < (s.width + 7) / 8; p++) {
						buf[p] = (unsigned char)(
						    (s.v & (((long long)1 << s.width)
						             - 1)) >> (8 * p));
					}
				}
				continue;
			}
			if (i < n_items && items[i]->kind != BLCC_AST_ZERO_FILL) {
				const BlccTy *mty;
				BlccSD *sd = cg_sd_find(g, ty->tag);
				long pos = 0;
				int k;

				if (sd == 0 || sd->n < 0 || i >= sd->n) {
					cg_ice(g, "union member type (T6c)");
					return;
				}
				mty = sd->ms[i].ty;
				sub.e = 0; sub.n = sub.cap = 0;
				df_bytes(g, mty, items[i], at, &sub);
				if (g->fail) {
					return;
				}
				for (k = 0; k < sub.n; k++) {
					long mo = lay.slots[i].off;

					if (sub.e[k].kind == 0) {
						buf[mo + pos] =
						    (unsigned char)sub.e[k].v;
						pos++;
					} else if (sub.e[k].kind == 2) {
						pos += sub.e[k].v;
					} else {
						if ((mo + pos) % 8 != 0
						    || mo + pos + 8 > lay.total) {
							df_err_set(g, init,
							    "address initializer inside a "
							    "union initializer is not in "
							    "the subset (§5)",
							    "initializer");
							return;
						}
						labs[mo + pos] = sub.e[k].lab;
						pos += 8;
					}
				}
			}
		}
		{
			int i2 = 0;

			while (i2 < lay.total) {
				if (labs[i2] != 0) {
					df_bvec_push(g, out, 1, 0,
					    labs[i2]);
					i2 += 8;
					continue;
				}
				if (buf[i2] == 0) {
					int k = 0;

					while (i2 + k < lay.total
					    && buf[i2 + k] == 0
					    && labs[i2 + k] == 0) {
						k++;
					}
					df_bvec_push(g, out, 2, k, 0);
					i2 += k;
					continue;
				}
				df_bvec_push(g, out, 0, buf[i2], 0);
				i2++;
			}
		}
		return;
	}
	if (ty->kind == BLCC_TY_BUILTIN || ty->kind == BLCC_TY_PTR) {
		long sz = cg_size(g, ty, at);
		DfVal v;

		if (g->fail) {
			return;
		}
		if (ty->kind == BLCC_TY_BUILTIN
		    && (ty->bid == BLCC_B_FLOAT || ty->bid == BLCC_B_DOUBLE)) {
			cg_ice(g, "floating initializer (T6c DEFERRED)");
			return;
		}
		if (init == 0) {
			df_bvec_push(g, out, 2, sz, 0);
			return;
		}
		if (init->kind == BLCC_AST_INIT_LIST) {
			/* era _scalar_brace: collapse the gnu89 brace chain */
			while (init->kind == BLCC_AST_INIT_LIST
			       && init->n_kids >= 1) {
				BlccNode *first = init->kids[0];
				int has_desig = 0;
				long k;

				for (k = 0; k < init->n_kids; k++) {
					if (init->kids[k]->kind
					    == BLCC_AST_DESIG) {
						has_desig = 1;
					}
				}
				if (has_desig) {
					break;
				}
				init = first;
			}
			if (init->kind == BLCC_AST_INIT_LIST) {
				df_err_set(g, init, "brace initializer for a "
				           "scalar (§4)", "{");
				return;
			}
		}
		if (init->kind == BLCC_AST_STR_LIT && ty->kind == BLCC_TY_PTR) {
			/* the string-in-pointer-slot door: anon static + .quad */
			BlccNode *syn;
			const char *lab;

			syn = blcc_arena_alloc(&c->arena, sizeof(BlccNode));
			if (syn == 0) {
				return;
			}
			/* a char[] literal sized from this initializer */
			*syn = *init;
			syn->kind = BLCC_AST_COMPOUND_LIT;
			{
				BlccNode *aty = blcc_arena_alloc(&c->arena,
				    sizeof(BlccNode));
				BlccNode *ach = blcc_arena_alloc(&c->arena,
				    sizeof(BlccNode));

				if (aty == 0 || ach == 0) {
					return;
				}
				aty->kind = BLCC_AST_ARRAY_TYPE;
				aty->n_kids = 2;
				aty->kids = blcc_arena_alloc(&c->arena,
				    sizeof(BlccNode *) * 2);
				ach->kind = BLCC_AST_BUILTIN_TYPE;
				ach->text = "char";
				aty->kids[0] = ach;
				aty->kids[1] = 0;          /* unsized: from the init */
				syn->kids = blcc_arena_alloc(&c->arena,
				    sizeof(BlccNode *) * 2);
				syn->n_kids = 2;
				syn->kids[0] = aty;
				syn->kids[1] = init;
			}
			lab = df_anon(g, syn);
			if (g->fail) {
				return;
			}
			df_bvec_push(g, out, 1, 0, lab);
			return;
		}
		if (!df_const(g, init, &v)) {
			return;                      /* pending error set */
		}
		if (!v.is_lab) {
			long i;

			if (ty->kind == BLCC_TY_BUILTIN && ty->bid == BLCC_B_BOOL) {
				v.v = v.v != 0 ? 1 : 0;   /* the DATA-time 0/1 rule */
			}
			for (i = 0; i < sz; i++) {
				df_bvec_push(g, out, 0, (v.v >> (8 * i)) & 255, 0);
			}
			return;
		}
		if (sz != 8) {
			df_err_set(g, init, "address initializer needs an 8-byte "
			           "pointer type (§4)", "initializer");
			return;
		}
		df_bvec_push(g, out, 1, 0, v.lab);
		return;
	}
	if (ty->kind == BLCC_TY_ARRAY) {
		long n = ty->arrkind == BLCC_ARR_OK ? ty->len : 0;
		BlccNode **items;
		int n_items;
		Plan plan;
		long used;
		int k;

		if (init != 0 && init->kind == BLCC_AST_STR_LIT) {
			const unsigned char *sv =
			    (const unsigned char *)init->text;
			long sl = (long)init->len;
			long raw = sl + 1;

			if (ty->arrkind != BLCC_ARR_OK) {
				n = sl + 1;       /* [] sized by the string */
			}
			if (ty->arrkind == BLCC_ARR_OK && sl > n) {
				df_err_set(g, init, cg_fmt(c,
				    "string initializer longer than char[%ld] "
				    "(§4)", n), "initializer");
				return;
			}
			if (raw > n) {
				raw = n;               /* exact fit: no terminator */
			}
			for (k = 0; k < (int)raw; k++) {
				df_bvec_push(g, out, 0, k < (int)sl ? sv[k] : 0, 0);
			}
			if (n - raw > 0) {
				df_bvec_push(g, out, 2, n - raw, 0);
			}
			return;
		}
		if (init != 0 && init->kind == BLCC_AST_WSTR_LIT) {
			cg_ice(g, "wide string initializer (T6c DEFERRED)");
			return;
		}
		items = 0;
		n_items = 0;
		if (init != 0 && init->kind == BLCC_AST_INIT_LIST) {
			items = init->kids;
			n_items = (int)init->n_kids;
		} else if (init != 0) {
			df_err_set(g, init, "array initializer must be a brace "
			           "list or string literal (§4)",
			           cg_what(init));
			return;
		}
		for (k = 0; k < n_items; k++) {
			if (items[k]->kind == BLCC_AST_DESIG) {
				cg_ice(g, "raw designator at data (T6c DEFERRED)");
				return;
			}
		}
		plan.v.e = 0; plan.v.n = plan.v.cap = 0;
		plan.it = 0; plan.n_it = plan.cap_it = 0;
		if (ty->arrkind == BLCC_ARR_INCOMPLETE && n_items > 0) {
			/* era _sized_array_decl: a [] array reaching here
			 * (compound literal, qualified typedef) is sized
			 * from its initializer, never 0. */
			long lc = 0, capn;
			int i, allw = 1;

			for (i = 0; i < n_items; i++) {
				lc += df_leaf_count(items[i]);
				if (df_untype(ty->inner)->kind == BLCC_TY_ARRAY
				    && !whole_elem(df_untype(ty->inner),
				        items[i]))
					allw = 0;
			}
			n = n_items;
			capn = leaf_cap(df_untype(ty->inner));
			if (!allw && capn > 0)
				n = (lc + capn - 1) / capn;
			ty = blcc_ty_array(c, ty->inner, n, BLCC_ARR_OK,
			    ty->file, ty->line, ty->col);
		}
		used = df_fill_plan(g, ty, items, n_items, &plan);
		if (used < 0) {
			return;
		}
		if (used < n_items) {
			long cap = n;
			const BlccTy *ie = df_untype(ty->inner);
			int allw = 1, w;

			for (w = 0; w < n_items; w++) {
				if (!whole_elem(ie, items[w])) {
					allw = 0;
				}
			}
			if (ie->kind == BLCC_TY_ARRAY && n_items > 0
			    && !allw) {
				cap = n * leaf_cap(ie);
			}
			cg_err(g, init, "sema", "initializer",
			    cg_fmt(c, "too many initializers for %ld elements "
			           "(§4)", cap));
			return;
		}
		for (k = 0; k < plan.v.n; k++) {
			if (plan.v.e[k].kind == 2) {
				df_bvec_push(g, out, 2, plan.v.e[k].v, 0);
			} else {
				PlanItem *pi = &plan.it[plan.v.e[k].v];

				df_bytes(g, pi->ety, pi->node, at, out);
				if (g->fail) {
					return;
				}
			}
		}
		return;
	}
	if (ty->kind == BLCC_TY_STRUCT) {
		BlccTyLayout lay;
		BlccSD *sd;
		BlccNode **items = 0;
		int n_items = 0;
		long ran, rbase;
		int i;
		DfBfSup *bsup;
		int n_bsup = 0;
		BlccBVec fam;

		rbase = df_bytelen(out);
		ran = 0;
		if (blcc_ty_layout(&g->tm, ty, ty, &lay) != 0) {
			cg_ice(g, "struct layout (T6c)");
			return;
		}
		sd = cg_sd_find(g, ty->tag);
		if (sd == 0 || sd->n < 0) {
			cg_ice(g, "struct registry lookup (T6c)");
			return;
		}
		if (init != 0 && init->kind == BLCC_AST_INIT_LIST) {
			items = init->kids;
			n_items = (int)init->n_kids;
		} else if (init != 0) {
			df_err_set(g, init, "struct initializer must be a brace "
			           "list of member constants (§4)", "initializer");
			return;
		}
		if (n_items > lay.n_slots) {
			df_err_set(g, init != 0 ? init : at,
			    "struct initializer must be a brace list of "
			    "member constants (§4)", "initializer");
			return;
		}
		fam.e = 0; fam.n = fam.cap = 0;
		bsup = blcc_arena_alloc(&c->arena,
		    sizeof(DfBfSup) * (size_t)(lay.n_slots > 0 ? lay.n_slots : 1));
		if (bsup == 0) {
			return;
		}
		for (i = 0; i < lay.n_slots; i++) {
			long gap = lay.slots[i].off - (df_bytelen(out) - rbase);

			if (gap > 0) {
				df_bvec_push(g, out, 2, gap, 0);
			}
			if (i < n_items
			    && items[i]->kind != BLCC_AST_ZERO_FILL) {
				if (lay.slots[i].is_bit) {
					/* era _bytes_of struct twin: constant
					 * truncated mod 2^w at its bit position
					 * inside its (unpacked) unit. */
					DfBfSup s;
					int bid = blcc_ty_builtin_id(
					    lay.slots[i].bit.unit_name);
					const BlccTy *ut;

					if (bid < 0) {
						cg_ice(g, "bitfield unit type "
						       "has no extraction model");
						return;
					}
					ut = blcc_ty_builtin(g->c, bid,
					    g->path, at->line, at->col);
					if (!df_bf_collect(g, items[i],
					    &lay.slots[i].bit, &s)) {
						return;
					}
					s.ub = cg_size(g, ut, at);
					if (g->fail) {
						return;
					}
					bsup[n_bsup++] = s;
					continue;
				}
				if (lay.slots[i].is_fam) {
					if (i != lay.n_slots - 1) {
						cg_ice(g, "fam init (T6c)");
						return;
					}
					if (items[i]->kind
					    != BLCC_AST_INIT_LIST) {
						df_err_set(g, init,
						    "a flexible array member "
						    "initializer is not in the "
						    "subset (§5 — §1 row 13)",
						    "initializer");
						return;
					}
					{
						const BlccTy *ie =
						    df_untype(
						        df_untype(
						            df_member_ty(g, sd, i,
						                lay.slots[i].name))
						        ->inner);
						const BlccTy *fty =
						    blcc_ty_array(c, ie,
						            items[i]->n_kids,
						            BLCC_ARR_OK,
						            ty->file, ty->line,
						            ty->col);
						BlccBVec f2;
						int fk;

						f2.e = 0; f2.n = f2.cap = 0;
						df_bytes(g, fty, items[i],
						    at, &f2);
						for (fk = 0; fk < f2.n; fk++) {
							df_bvec_push(g, &fam,
							    f2.e[fk].kind,
							    f2.e[fk].v,
							    f2.e[fk].lab);
						}
					}
					continue;
				}
				{
					const BlccTy *mty = df_member_ty(g,
					    sd, i, lay.slots[i].name);

					df_bytes(g, mty, items[i], at, out);
					if (g->fail) {
						return;
					}
					continue;
				}
			}
		}
		if (lay.total - (df_bytelen(out) - rbase) > 0) {
			df_bvec_push(g, out, 2,
			    lay.total - (df_bytelen(out) - rbase), 0);
		}
		if (n_bsup > 0) {
			/* `out` is shared with the enclosing object: merge only
			 * this struct's byte slice [rbase, rbase+total). */
			BlccBVec sub;
			long acc = 0;
			int start = 0, tail;

			while (start < out->n && acc < rbase) {
				acc += out->e[start].kind == 0 ? 1
				    : out->e[start].kind == 2
				        ? out->e[start].v : 8;
				start++;
			}
			sub.e = 0; sub.n = sub.cap = 0;
			for (tail = start; tail < out->n; tail++) {
				df_bvec_push(g, &sub, out->e[tail].kind,
				    out->e[tail].v, out->e[tail].lab);
			}
			df_bf_merge(g, lay.total, &sub, bsup, n_bsup, init);
			if (g->d_err) {
				return;
			}
			out->n = start;
			for (tail = 0; tail < sub.n; tail++) {
				df_bvec_push(g, out, sub.e[tail].kind,
				    sub.e[tail].v, sub.e[tail].lab);
			}
		}
		for (i = 0; i < fam.n; i++) {
			df_bvec_push(g, out, fam.e[i].kind, fam.e[i].v,
			    fam.e[i].lab);
		}
		return;
	}
	cg_ice(g, "cannot initialize this type (T6c)");
}
