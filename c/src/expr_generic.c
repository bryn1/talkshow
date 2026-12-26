/*
 * c/src/expr_generic.c — _Generic selection (§1 row 6e, expr_parser.py:805-851) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccNode *ep_node_tok(BlccExpr *e, int kind, const Tok *t);
int ep_vec_push(BlccExpr *e, NodeVec *a, BlccNode *nd);
BlccNode *blcc_expr_assign(BlccExpr *e);
Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_accept_punct(BlccTS *s, const char *text);

extern int strcmp(const char *a, const char *b);

/* ---- _Generic (§1 row 6e, expr_parser.py:805-851) ----------------------- */

BlccNode *ep_parse_generic(BlccExpr *e, const Tok *t)
{
	const BlccExprHooks *h = e->h;
	BlccNode *control, *def = 0, *nd;
	NodeVec assocs;
	int old, have_default = 0;

	assocs.v = 0;
	assocs.n = assocs.cap = 0;
	if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
		return 0;
	}
	control = blcc_expr_assign(e);
	if (control == 0) {
		return 0;
	}
	for (;;) {
		Tok *d;
		BlccNode *ty, *expr;

		if (!blcc_ts_accept_punct(&e->s, ",")) {
			break;
		}
		d = blcc_ts_peek(&e->s, 0);
		old = e->lenient_calls;
		e->lenient_calls = 1;             /* §2.12/§6: every
		                                 * association PARSES */
		if (d->kind == BLCC_TOK_KW && strcmp(d->text, "default") == 0) {
			blcc_ts_next(&e->s);
			if (have_default) {
				e->lenient_calls = old;
				LOUDN("sema", d, "default",
					"'_Generic' has more than one 'default' association (§2.6d)");
			}
			if (blcc_ts_expect_punct(e, "parse", ":") == 0) {
				e->lenient_calls = old;
				return 0;
			}
			def = blcc_expr_assign(e);
			e->lenient_calls = old;
			if (def == 0) {
				return 0;
			}
			have_default = 1;
			continue;
		}
		if (d->kind == BLCC_TOK_ID
		    && !h->is_typename(h->ud, d->text)) {
			e->lenient_calls = old;
			LOUDN("parse", d, d->text,
				"_Generic association needs a type name, not identifier '%s'",
				d->text);
		}
		ty = h->parse_type(h->ud);
		if (ty == 0) {
			e->lenient_calls = old;
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ":") == 0
		    || ep_vec_push(e, &assocs, ty) == 0) {
			e->lenient_calls = old;
			return 0;
		}
		expr = blcc_expr_assign(e);
		e->lenient_calls = old;
		if (expr == 0 || ep_vec_push(e, &assocs, expr) == 0) {
			return 0;
		}
	}
	if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
		return 0;
	}
	nd = ep_node_tok(e, BLCC_AST_GENERIC, t);
	blcc_ast_add(e->c, nd, control);
	{
		int i;

		for (i = 0; i < assocs.n; i++) {
			blcc_ast_add(e->c, nd, assocs.v[i]);
		}
	}
	if (def != 0) {
		blcc_ast_add(e->c, nd, def);            /* field order: last */
	}
	return nd;
}
