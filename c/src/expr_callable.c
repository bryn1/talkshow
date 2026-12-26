/*
 * c/src/expr_callable.c — the callable + type-start views (expr_parser.py:108-171): the §8 callable law, the twin-measured arm, ep_starts_type with the CAST_KW table riding its matcher (the HY1 punct-rides-its-matcher idiom) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
int ep_in_table(const char *const *t, int n, const char *s);
int ep_starts_type(BlccExpr *e, int k);
Tok *blcc_ts_peek(BlccTS *s, int k);

/* _CAST_KW (expr_parser.py:31-42): type words in cast position, incl.
 * the M4 W-B __int128-class row, the §1 row 6c typeof family and the W2
 * _Bool row. */
static const char *const CAST_KW[] = {
	"char", "short", "int", "long", "void", "const", "struct", "union",
	"enum", "float", "double", "unsigned", "signed", "__signed__",
	"__signed", "volatile", "__volatile__", "restrict", "__restrict",
	"__restrict__", "__int128", "typeof", "__typeof__", "__typeof",
	"_Bool"
};

/* ---- the callable views (expr_parser.py:108-171) ----------------------- *
 * TYPE knowledge rides the AST type nodes the parse_type hook builds:
 * the era _callable_view inspects ast.Qualified/FuncType/PtrType; the
 * C view inspects the mirror kinds. Node identity is never observed. */

static BlccNode *callable_view(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		ty = ty->kids[0];
	}
	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_FUNC_TYPE) {
		return ty;
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		BlccNode *in = ty->kids[0];

		while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
			in = in->kids[0];
		}
		if (in != 0 && in->kind == BLCC_AST_FUNC_TYPE) {
			return in;
		}
	}
	return 0;
}

/* _callable_ty as a TEST (era None → 0; the S14/S18/S22 arms exact):
 * the Cast TYPE IS the target type; Cond arms are function values (the
 * gnu elvis has arm1 absent → 2 kids → arm2 rides); the fn-name
 * designator is truthy-only (the era "designator" string). */
int ep_callable_ty(BlccExpr *e, BlccNode *node)
{
	const BlccExprHooks *h = e->h;

	if (node->kind == BLCC_AST_CAST) {
		return callable_view(node->kids[0]) != 0;
	}
	if (node->kind == BLCC_AST_COND) {
		if (node->n_kids == 2) {
			return ep_callable_ty(e, node->kids[1]);
		}
		return ep_callable_ty(e, node->kids[1])
		    || ep_callable_ty(e, node->kids[2]);
	}
	if (node->kind == BLCC_AST_IDENT
	    && h->callable_known(h->ud, node->text)) {
		return 1;
	}
	return callable_view(h->expr_type(h->ud, node)) != 0;
}

/* _twin_measured (expr_parser.py:152-171, W-AG TAG LAW): the '(§8 — gcc
 * rc1 twin)' claim rides ONLY the MEASURED concrete scalar/struct/
 * union/array class; Ptr/Func/TypeOf wrappers and None answer 0 —
 * untagged-LOUD stays legal, a false twin tag is the defect. */
int ep_twin_measured(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		ty = ty->kids[0];
	}
	if (ty == 0 || ty->kind == BLCC_AST_PTR_TYPE
	    || ty->kind == BLCC_AST_FUNC_TYPE
	    || ty->kind == BLCC_AST_TYPE_OF) {
		return 0;
	}
	return ty->kind == BLCC_AST_BUILTIN_TYPE
	    || ty->kind == BLCC_AST_STRUCT_TYPE
	    || ty->kind == BLCC_AST_ARRAY_TYPE;
}

int ep_starts_type(BlccExpr *e, int k)
{
	Tok *t = blcc_ts_peek(&e->s, k);

	if (t->kind == BLCC_TOK_KW) {
		return ep_in_table(CAST_KW, NELEMS(CAST_KW), t->text);
	}
	return t->kind == BLCC_TOK_ID
	    && e->h->is_typename(e->h->ud, t->text);
}
