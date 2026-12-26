/*
 * c/src/expr_lvalue.c — the lvalue law (expr_parser.py:855-882): stmt-expr transparency + the §5/§8 lvalue walls (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
const char *blcc_expr_what(BlccCtx *c, const BlccNode *n);
int ep_check_lvalue(BlccExpr *e, BlccNode *node, const Tok *tok,
                       const char *context);
BlccNode *ep_parse_primary(BlccExpr *e);

extern int strcmp(const char *a, const char *b);

/* ---- the lvalue law (expr_parser.py:855-882) ---------------------------- *
 * The M4 W-U group-as-lvalue route (StmtExpr dispatch, _se_lvalue_law,
 * se_transparent) rides the parse_stmts hook and is DEFERRED to T5d —
 * unreachable while the hook is NULL (ep_parse_primary answers the era
 * "expected an expression" at the `({` door, expr_parser.py:687-689).
 * The `.base` Select-forwarding walk is ported UNCHANGED (a plain `.a`
 * select must not hide a non-lvalue base check from the _LVALUE_KINDS
 * wall below; `->` and `[]` do NOT forward — era rows a23/a24/a25). */

/* era se_transparent (expr_parser.py:46, module-level): the group is
 * TRANSPARENT when it carries ONE expression statement and nothing else
 * (empty `;` statements and the value-lift tail carry no statement;
 * label wrappers are see-through). L1-L5 law, MC 12739. */
static int se_transparent(const BlccNode *n)
{
	long body = n->n_kids - (n->imm & 1), i;

	for (i = 0; i < body; i++) {
		const BlccNode *s = n->kids[i];

		while (s != 0 && s->kind == BLCC_AST_LABEL) {
			s = s->n_kids > 0 ? s->kids[0] : 0;
		}
		if (s != 0 && s->kind == BLCC_AST_EXPR_STMT
		    && s->n_kids == 0) {
			continue;
		}
		return 0;
	}
	return 1;
}

/* era _se_lvalue_law (expr_parser.py:883): THE statement-expression-as-
 * lvalue law at the ONE place that knows the position IS an lvalue
 * position. L2 (any other body statement kills it), L5 (volatile final)
 * and L4 (non-lvalue final) all refuse LOUD, gcc's sentence shape. */
static int se_lvalue_law(BlccExpr *e, BlccNode *n, const Tok *tok,
                        const char *context)
{
	while (n->kind == BLCC_AST_STMT_EXPR) {
		BlccNode *value = (n->imm & 1)
		    ? n->kids[n->n_kids - 1] : 0;

		if (value == 0 || !se_transparent(n)) {
			LOUD1("sema", tok, blcc_expr_what(e->c, n),
			    "lvalue required as %s operand \xe2\x80\x94 "
			    "'({...})' is not an lvalue here: the body "
			    "must be ONE expression statement whose final "
			    "expression is modifiable (\xc2\xa7" "2.4e, "
			    "gcc LOUD twin)", context);
		}
		if (e->h->volatile_final != 0
		    && e->h->volatile_final(e->h->ud, value)) {
			LOUD1("sema", tok, blcc_expr_what(e->c, n),
			    "lvalue required as %s operand \xe2\x80\x94 "
			    "the final expression of the '({...})' is "
			    "volatile-qualified, which is never an lvalue "
			    "(\xc2\xa7" "2.4e, gcc LOUD twin)", context);
		}
		n = value;
	}
	if (!(n->kind == BLCC_AST_IDENT || n->kind == BLCC_AST_INDEX
	    || n->kind == BLCC_AST_SELECT
	    || (n->kind == BLCC_AST_UNARY && strcmp(n->text, "*") == 0))) {
		LOUD1("sema", tok, blcc_expr_what(e->c, n),
		    "lvalue required as %s operand \xe2\x80\x94 the final "
		    "expression of the '({...})' is not an lvalue "
		    "(\xc2\xa7" "2.4e, gcc LOUD twin)", context);
	}
	return 0;
}

int ep_check_lvalue(BlccExpr *e, BlccNode *node, const Tok *tok,
                       const char *context)
{
	int ok;
	BlccNode *base;

	if (node->kind == BLCC_AST_STMT_EXPR) {
		return se_lvalue_law(e, node, tok, context);
	}
	base = node;
	while (base->kind == BLCC_AST_SELECT && base->imm == 0) {
		base = base->kids[0];
	}
	if (base->kind == BLCC_AST_STMT_EXPR) {
		return se_lvalue_law(e, base, tok, context);
	}
	ok = node->kind == BLCC_AST_IDENT || node->kind == BLCC_AST_INDEX
	    || node->kind == BLCC_AST_SELECT
	    || (node->kind == BLCC_AST_UNARY
	        && strcmp(node->text, "*") == 0);
	if (!ok) {
		LOUD1("parse", tok, blcc_expr_what(e->c, node),
		      "cannot apply %s to a non-l-value expression", context);
	}
	return 0;
}
