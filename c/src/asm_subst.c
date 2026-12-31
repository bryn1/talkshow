/*
 * c/src/asm_subst.c — inline-asm folding (M8 T7b, MC 13792 phase 2 /
 * card 13866; era blcc/asmsub.py §3.5/L4/L5 ported): the imm fold
 * closure {int, symbol, symbol+off} and the static memory fold
 * (locals -N(%rbp), globals sym+off(%rip)). Substitution lives in
 * asm_subst_scan.c; tables in asm_tables.c.
 */

#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

static BlccNode *strip_cast(BlccNode *n)
{
	/* A Cast's kids[0] is the TARGET TYPE node; kids[1] is the
	 * expression (expr_codegen.c Cast arm). Era _strip_cast
	 * follows Cast.operand — the expression, not the type. */
	while (n != 0 && n->kind == BLCC_AST_CAST) {
		n = n->n_kids > 1 ? n->kids[1] : 0;
	}
	return n;
}

int asm_fold(BlccCodegen *g, BlccNode *e, int *is_sym, long *val,
    const char **sym_name, long *sym_off)
{
	long k;

	(void)g;
	e = strip_cast(e);
	if (e == 0) {
		return 0;
	}
	switch (e->kind) {
	case BLCC_AST_INT_LIT:
	case BLCC_AST_CHAR_LIT:
		*is_sym = 0;
		*val = (long)e->imm;
		return 1;
	case BLCC_AST_SIZEOF: {
		/* T11-pre16: oracle _asm_fold falls back to _fold_const
		 * (sizeof); the C fold had no sizeof arm, so every
		 * `sizeof(...)` in an 'i' operand was a false loud. */
		const BlccTy *ty = 0;
		long sz;

		if (e->n_kids > 0) {
			BlccNode *kid = e->kids[0];

			if (kid->kind == BLCC_AST_BUILTIN_TYPE
			    || kid->kind == BLCC_AST_PTR_TYPE
			    || kid->kind == BLCC_AST_ARRAY_TYPE
			    || kid->kind == BLCC_AST_STRUCT_TYPE
			    || kid->kind == BLCC_AST_FUNC_TYPE
			    || kid->kind == BLCC_AST_QUALIFIED) {
				ty = cg_conv_ty(g, kid);
			} else {
				ty = cg_expr_ty(g, kid);
			}
		}
		if (ty == 0) {
			return 0;
		}
		sz = cg_size(g, ty, e);
		if (sz < 0) {
			return 0;
		}
		*is_sym = 0;
		*val = sz;
		return 1;
	}
	case BLCC_AST_IDENT: {
		/* T11-pre24: era _asm_fold order — _inl_imm first, then
		 * the function-address symbol (era _asm_sym Ident arm). */
		int i;

		for (i = 0; i < g->inl_imm_n; i++) {
			if (strcmp(g->inl_imm_name[i], e->text) == 0) {
				*is_sym = 0;
				*val = g->inl_imm_val[i];
				return 1;
			}
		}
		if (cg_sig_get(g, e->text) != 0) {
			*is_sym = 1;
			*sym_name = e->text;
			*sym_off = 0;
			return 1;
		}
		return 0;
	}
	case BLCC_AST_UNARY:
		if (strcmp(e->text, "-") == 0 && e->n_kids > 0
		    && asm_fold(g, e->kids[0], is_sym, val, sym_name, sym_off)) {
			if (*is_sym) {
				*sym_off = -*sym_off;
			} else {
				*val = -*val;
			}
			return 1;
		}
		if (strcmp(e->text, "+") == 0 && e->n_kids > 0
		    && asm_fold(g, e->kids[0], is_sym, val, sym_name, sym_off)) {
			return !*is_sym;
		}
		if (strcmp(e->text, "~") == 0 && e->n_kids > 0
		    && asm_fold(g, e->kids[0], is_sym, val, sym_name, sym_off)) {
			if (!*is_sym) {
				*val = ~*val;
				return 1;
			}
			return 0;
		}
		if (strcmp(e->text, "!") == 0 && e->n_kids > 0
		    && asm_fold(g, e->kids[0], is_sym, val, sym_name, sym_off)) {
			if (!*is_sym) {
				*val = !*val;
				return 1;
			}
			return 0;
		}
		if (strcmp(e->text, "&") == 0 && e->n_kids > 0) {
			BlccNode *in = strip_cast(e->kids[0]);

			if (in != 0 && in->kind == BLCC_AST_IDENT) {
				*is_sym = 1;
				*sym_name = in->text;
				*sym_off = 0;
				return 1;
			}
		}
		return 0;
	case BLCC_AST_BINARY:
		if (e->n_kids == 2 && (strcmp(e->text, "+") == 0
		    || strcmp(e->text, "-") == 0)) {
			int ls, rs;
			long lv, rv, lo, ro;
			const char *ln, *rn;

			if (asm_fold(g, e->kids[0], &ls, &lv, &ln, &lo)
			    && asm_fold(g, e->kids[1], &rs, &rv, &rn, &ro)) {
				if (ls && !rs) {
					*is_sym = 1;
					*sym_name = ln;
					*sym_off = strcmp(e->text, "+") == 0
					    ? lo + rv : lo - rv;
					return 1;
				}
				if (!ls && rs && strcmp(e->text, "+") == 0) {
					*is_sym = 1;
					*sym_name = rn;
					*sym_off = ro + lv;
					return 1;
				}
				if (!ls && !rs) {
					*is_sym = 0;
					*val = strcmp(e->text, "+") == 0
					    ? lv + rv : lv - rv;
					return 1;
				}
			}
		}
		/* T11-pre24: pure-int trees fold through _fold_const in
		 * the oracle (shifts, &, |, ^, *, /, %, comparisons). */
		if (e->n_kids == 2 && strcmp(e->text, "+") != 0
		    && strcmp(e->text, "-") != 0) {
			int ls, rs;
			long lv, rv;
			const char *ln, *rn;
			long lo, ro;

			if (asm_fold(g, e->kids[0], &ls, &lv, &ln, &lo)
			    && asm_fold(g, e->kids[1], &rs, &rv, &rn, &ro)
			    && !ls && !rs) {
				if (!strcmp(e->text, "*")) {
					*val = lv * rv;
				} else if (!strcmp(e->text, "/")) {
					if (rv == 0) {
						return 0;
					}
					*val = lv / rv;
				} else if (!strcmp(e->text, "%")) {
					if (rv == 0) {
						return 0;
					}
					*val = lv % rv;
				} else if (!strcmp(e->text, "<<")) {
					*val = lv << rv;
				} else if (!strcmp(e->text, ">>")) {
					*val = lv >> rv;
				} else if (!strcmp(e->text, "&")) {
					*val = lv & rv;
				} else if (!strcmp(e->text, "|")) {
					*val = lv | rv;
				} else if (!strcmp(e->text, "^")) {
					*val = lv ^ rv;
				} else if (!strcmp(e->text, "==")) {
					*val = lv == rv;
				} else if (!strcmp(e->text, "!=")) {
					*val = lv != rv;
				} else if (!strcmp(e->text, "<")) {
					*val = lv < rv;
				} else if (!strcmp(e->text, ">")) {
					*val = lv > rv;
				} else if (!strcmp(e->text, "<=")) {
					*val = lv <= rv;
				} else if (!strcmp(e->text, ">=")) {
					*val = lv >= rv;
				} else {
					return 0;
				}
				*is_sym = 0;
				return 1;
			}
		}
		return 0;
	default:
		break;
	}
	if (cg_asm_const(e, &k)) {
		*is_sym = 0;
		*val = k;
		return 1;
	}
	return 0;
}

const char *plus_off(char *buf, size_t cap, long off)
{
	if (off == 0) {
		buf[0] = '\0';
	} else if (off > 0) {
		snprintf(buf, cap, "+%ld", off);
	} else {
		snprintf(buf, cap, "-%ld", -off);
	}
	return buf;
}

/* Static memory text: -N(%rbp) / sym+off(%rip); 0 when computed. */
const char *asm_static(BlccCodegen *g, BlccNode *e)
{
	BlccNode *cur = strip_cast(e);
	long off = 0;

	while (cur != 0) {
		if (cur->kind == BLCC_AST_UNARY && strcmp(cur->text, "&") == 0
		    && cur->n_kids > 0) {
			cur = cur->kids[0];
			continue;
		}
		if (cur->kind == BLCC_AST_IDENT) {
			const BlccLoc *l = cg_loc_find(g, cur->text);
			int i;

			if (l != 0 && l->ty != 0 && l->ty->kind != BLCC_TY_ARRAY) {
				return asm_fmt(g, "%ld(%%rbp)", l->off + off);
			}
			for (i = 0; i < g->n_gl; i++) {
				if (strcmp(g->gl_name[i], cur->text) == 0) {
					char pb[32];

					return asm_fmt(g, "%s%s(%%rip)",
					    cur->text, plus_off(pb, sizeof(pb), off));
				}
			}
			return 0;
		}
		if (cur->kind == BLCC_AST_INDEX && cur->n_kids == 2) {
			long k;

			if (!cg_asm_const(cur->kids[1], &k)) {
				return 0;
			}
			{
				const BlccTy *bt = cg_expr_ty(g, cur->kids[0]);
				long esz;

				while (bt != 0 && bt->kind == BLCC_TY_QUAL) {
					bt = bt->inner; /* era _untype */
				}
				if (bt == 0 || bt->kind != BLCC_TY_ARRAY) {
					return 0;
				}
				esz = cg_size(g, bt->inner, cur);
				if (esz <= 0) {
					return 0;
				}
				off += k * esz;
				cur = cur->kids[0];
				continue;
			}
		}
		if (cur->kind == BLCC_AST_SELECT && cur->imm == 0
		    && cur->n_kids == 1) {
			const BlccTy *bt = cg_expr_ty(g, cur->kids[0]);
			BlccTyLayout lay;

			if (bt == 0 || blcc_ty_layout(&g->tm, bt, 0, &lay) != 0) {
				return 0;
			}
			{
				int i;

				for (i = 0; i < lay.n_offs; i++) {
					if (strcmp(lay.offs[i].name, cur->text) == 0) {
						off += lay.offs[i].off;
						cur = cur->kids[0];
						goto next;
					}
				}
				/* era _asm_member_off: the flat offs map omits
				 * union members (v32 in __div_u64_rem); the
				 * layout slots carry them at their (zero)
				 * offset — mirror member_off's slot search
				 * before giving up to a computed address. */
				for (i = 0; i < lay.n_slots; i++) {
					if (lay.slots[i].name != 0
					    && !lay.slots[i].is_bit
					    && strcmp(lay.slots[i].name,
						cur->text) == 0) {
						off += lay.slots[i].off;
						cur = cur->kids[0];
						goto next;
					}
				}
				return 0;
			}
		}
		return 0; /* unmatched kind (e.g. deref): not a static address */
	next:; /* SELECT hit only: continue the root walk */
		continue;
	}
	return 0;
}

/* Static VALUE text for a plain scalar ident (its own slot). */
const char *asm_static_value(BlccCodegen *g, BlccNode *e)
{
	BlccNode *n = strip_cast(e);
	const BlccLoc *l;

	if (n == 0 || n->kind != BLCC_AST_IDENT) {
		return 0;
	}
	l = cg_loc_find(g, n->text);
	if (l != 0 && l->ty != 0 && l->ty->kind != BLCC_TY_ARRAY) {
		return asm_fmt(g, "%ld(%%rbp)", l->off);
	}
	{
		int i;

		for (i = 0; i < g->n_gl; i++) {
			if (strcmp(g->gl_name[i], n->text) == 0) {
				return asm_fmt(g, "%s(%%rip)", n->text);
			}
		}
	}
	return 0;
}

/* ---- substitution --------------------------------------------------- */

