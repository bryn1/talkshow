/*
 * c/src/expr_generic_emit.c — _Generic emission (MC 13792 phase 2 /
 * T11-pre13): era codegen_core.py _ex_generic — emits ONLY the chosen
 * arm. Selection is the shared compat law (parse_fold_compat.c):
 * dup check first, control through blcc_lvalue_convert_light,
 * blcc_generic_match_light; no match and no default: LOUD.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* Strict _Generic key match (era _generic_match_law): nominal by
 * tag for structs, bid for builtins, structural for ptr/array. */
static int generic_ty_eq(const BlccTy *a, const BlccTy *b)
{
	while (a != 0 && a->kind == BLCC_TY_QUAL) {
		a = a->inner;
	}
	while (b != 0 && b->kind == BLCC_TY_QUAL) {
		b = b->inner;
	}
	if (a == 0 || b == 0 || a->kind != b->kind) {
		return 0;
	}
	switch (a->kind) {
	case BLCC_TY_BUILTIN:
		return a->bid == b->bid;
	case BLCC_TY_STRUCT:
		return a->is_union == b->is_union
		    && a->tag != 0 && b->tag != 0
		    && strcmp(a->tag, b->tag) == 0;
	case BLCC_TY_PTR:
	case BLCC_TY_ARRAY:
		return generic_ty_eq(a->inner, b->inner);
	default:
		return 0;
	}
}

BlccNode *cg_generic_select(BlccCodegen *g, BlccNode *n)
{
	BlccNode *cty, *sel;

	if (n->n_kids < 1 || g->fp == 0) {
		cg_ice(g, "_Generic selection");
		return 0;
	}
	if (blcc_generic_dup_light(g->fp, n)) {
		cg_ice(g, "_Generic duplicate association");
		return 0;
	}
	cty = blcc_expr_type_light(g->fp, n->kids[0]);
	if (cty != 0) {
		sel = blcc_generic_match_light(g->fp, n,
		    blcc_lvalue_convert_light(g->fp, cty));
		if (sel != 0) {
			return sel;
		}
	} else {
		/* light typing misses some codegen-only bindings (params):
		 * fall back to the BlccTy face with the same strict law
		 * (top quals stripped, array adjusted to pointer). */
		const BlccTy *ct = cg_expr_ty(g, n->kids[0]);
		int nassoc = (int)n->n_kids - 1;
		int i;

		if (ct == 0) {
			cg_ice(g, "_Generic control type");
			return 0;
		}
		while (ct->kind == BLCC_TY_QUAL) {
			ct = ct->inner;
		}
		if (ct->kind == BLCC_TY_ARRAY) {
			/* keys are never arrays after adjustment; a
			 * pointer-to-element key may match, so compare
			 * against a synthetic PTR view below. */
			BlccTy *pt = blcc_ty_ptr(g->c, ct->inner, g->path,
			    n->line, n->col);

			ct = pt;
		}
		nassoc = nassoc % 2 == 0 ? nassoc / 2 : (nassoc - 1) / 2;
		for (i = 0; i < nassoc; i++) {
			const BlccTy *kt = cg_conv_ty(g, n->kids[1 + 2 * i]);

			if (kt != 0 && generic_ty_eq(ct, kt)) {
				return n->kids[2 + 2 * i];
			}
		}
		if (nassoc * 2 + 1 < (int)n->n_kids) {
			return n->kids[n->n_kids - 1]; /* default */
		}
	}
	cg_ice(g, "_Generic no matching association");
	return 0;
}

const BlccTy *cg_generic_ty(BlccCodegen *g, BlccNode *n)
{
	BlccNode *sel = cg_generic_select(g, n);

	return sel != 0 ? cg_expr_ty(g, sel) : 0;
}

void cg_generic(BlccCodegen *g, BlccNode *n)
{
	BlccNode *sel = cg_generic_select(g, n);
	int save_in_generic = g->in_generic;

	if (sel != 0) {
		/* era _inl_sites: Generic assocs are not descended, so
		 * calls in the chosen arm keep the call law. */
		g->in_generic = 1;
		cg_expr(g, sel);
		g->in_generic = save_in_generic;
	}
}
