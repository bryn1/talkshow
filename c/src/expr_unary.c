/*
 * c/src/expr_unary.c — unary, casts, the sizeof family (expr_parser.py:271-362); UNARY_PUNCT + ALIGNOF_WORDS ride their only matcher ep_parse_unary (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccNode *ep_node_tok(BlccExpr *e, int kind, const Tok *t);
int ep_starts_type(BlccExpr *e, int k);
int ep_check_lvalue(BlccExpr *e, BlccNode *node, const Tok *tok,
                       const char *context);
BlccNode *ep_parse_comma_w(BlccExpr *e);
BlccNode *ep_parse_unary(BlccExpr *e);
BlccNode *ep_postfix_from(BlccExpr *e, BlccNode *node);
BlccNode *ep_parse_primary(BlccExpr *e);
Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_at_punct(BlccTS *s, const char *text);

extern int strcmp(const char *a, const char *b);

/* _UNARY_PUNCT (expr_parser.py:30). */
static const char *const UNARY_PUNCT[] = { "-", "+", "!", "~", "&", "*" };

/* The W2.5 alignof family (expr_parser.py:345): `alignof` (no
 * underscores) is NOT an operator — identifier. */
static const char *const ALIGNOF_WORDS[] = {
	"__alignof__", "__alignof", "_Alignof"
};

/* ---- unary, casts, the sizeof family (expr_parser.py:271-362) ---------- */

static BlccNode *parse_sizeof(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_next(&e->s);                   /* 'sizeof' */
	BlccNode *nd, *kid;

	if (blcc_ts_at_punct(&e->s, "(")) {
		blcc_ts_next(&e->s);
		if (ep_starts_type(e, 0)) {
			kid = h->parse_type(h->ud);           /* parenthesized TYPE */
			if (kid == 0) {
				return 0;
			}
			if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
				return 0;
			}
			/* §1 row 10a sizeof arm: the literal is built and
			 * DISCARDED; the answer is the TYPE's size (§5
			 * compound literals, gcc-measured; era :303-315). */
			if (blcc_ts_at_punct(&e->s, "{") && h->parse_init != 0) {
				BlccNode *init = h->parse_init(h->ud);

				if (init != 0 && h->norm_init != 0) {
					init = h->norm_init(h->ud, kid, init, t);
				}
				if (init == 0) {
					return 0;
				}
			}
			nd = ep_node_tok(e, BLCC_AST_SIZEOF, t);
			blcc_ast_add(e->c, nd, kid);
			return nd;
		}
		kid = ep_parse_comma_w(e);                     /* the W-G arm */
		if (kid == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
			return 0;
		}
		nd = ep_node_tok(e, BLCC_AST_SIZEOF, t);
		blcc_ast_add(e->c, nd, kid);
		return nd;
	}
	if (ep_starts_type(e, 0)) {
		kid = h->parse_type(h->ud);
		if (kid == 0) {
			return 0;
		}
		nd = ep_node_tok(e, BLCC_AST_SIZEOF, t);
		blcc_ast_add(e->c, nd, kid);
		return nd;
	}
	kid = ep_parse_unary(e);                           /* unary operator */
	if (kid == 0) {
		return 0;
	}
	nd = ep_node_tok(e, BLCC_AST_SIZEOF, t);
	blcc_ast_add(e->c, nd, kid);
	return nd;
}

static BlccNode *parse_alignof(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_next(&e->s);                   /* an alignof word */
	BlccNode *nd, *kid;

	if (blcc_ts_at_punct(&e->s, "(")) {
		blcc_ts_next(&e->s);
		if (!ep_starts_type(e, 0)) {
			kid = ep_parse_comma_w(e);               /* the W2.5 arm */
			if (kid == 0) {
				return 0;
			}
			if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
				return 0;
			}
			nd = ep_node_tok(e, BLCC_AST_ALIGNOF, t);
			blcc_ast_add(e->c, nd, kid);
			return nd;
		}
		kid = h->parse_type(h->ud);
		if (kid == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
			return 0;
		}
		nd = ep_node_tok(e, BLCC_AST_ALIGNOF, t);
		blcc_ast_add(e->c, nd, kid);
		return nd;
	}
	/* Bare form takes an EXPRESSION (era :359-361: the type word
	 * answers the parse wall, matching gcc rc1) — WRAPPED in the
	 * Alignof node, the era arm builds Alignof(t, None, primary). */
	{
		BlccNode *arg = ep_parse_primary(e);
		BlccNode *nd;

		if (arg == 0) {
			return 0;
		}
		nd = ep_node_tok(e, BLCC_AST_ALIGNOF, t);
		blcc_ast_add(e->c, nd, arg);
		return nd;
	}
}

BlccNode *ep_parse_unary(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_peek(&e->s, 0);

	if (t->kind == BLCC_TOK_PUNCT) {
		if (ep_in_table(UNARY_PUNCT, NELEMS(UNARY_PUNCT), t->text)) {
			BlccNode *operand, *nd;

			blcc_ts_next(&e->s);
			operand = ep_parse_unary(e);
			if (operand == 0) {
				return 0;
			}
			/* M4 W-U &-of-a-group rides _se_lvalue_law — the
			 * StmtExpr route DEFERRED to T5d (unreachable:
			 * no StmtExpr node can exist behind a NULL
			 * parse_stmt_expr hook). */
			nd = ep_node_tok(e, BLCC_AST_UNARY, t);
			nd->text = t->text;
			blcc_ast_add(e->c, nd, operand);
			return nd;
		}
		if (strcmp(t->text, "++") == 0 || strcmp(t->text, "--") == 0) {
			BlccNode *operand, *nd;

			blcc_ts_next(&e->s);
			operand = ep_parse_unary(e);
			if (operand == 0) {
				return 0;
			}
			if (ep_check_lvalue(e, operand, t,
			        t->text[0] == '+' ? "'++'" : "'--'") != 0) {
				return 0;
			}
			nd = ep_node_tok(e, BLCC_AST_INCDEC, t);
			nd->text = t->text;
			nd->imm = 1;                            /* prefix */
			blcc_ast_add(e->c, nd, operand);
			return nd;
		}
	}
	if (t->kind == BLCC_TOK_KW) {
		if (strcmp(t->text, "sizeof") == 0) {
			return parse_sizeof(e);
		}
		if (ep_in_table(ALIGNOF_WORDS, NELEMS(ALIGNOF_WORDS), t->text)) {
			return parse_alignof(e);
		}
	}
	if (strcmp(t->text, "(") == 0 && t->kind == BLCC_TOK_PUNCT
	    && ep_starts_type(e, 1)) {
		BlccNode *typ, *nd;

		blcc_ts_next(&e->s);                        /* '(' */
		typ = h->parse_type_cast != 0 ? h->parse_type_cast(h->ud)
		    : h->parse_type(h->ud);
		if (typ == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
			return 0;
		}
		if (blcc_ts_at_punct(&e->s, "{") && h->parse_init != 0) {
			BlccNode *init = h->parse_init(h->ud);
			BlccNode *cl;

			if (init == 0) {
				return 0;
			}
			if (h->norm_init != 0) {
				init = h->norm_init(h->ud, typ, init, t);
				if (init == 0) {
					return 0;
				}
			}
			cl = ep_node_tok(e, BLCC_AST_COMPOUND_LIT, t);
			blcc_ast_add(e->c, cl, typ);
			blcc_ast_add(e->c, cl, init);
			return ep_postfix_from(e, cl);             /* §5 row 10a */
		}
		{
			BlccNode *operand = ep_parse_unary(e);     /* NOT postfix:
			 * (T)E is unary; `p->f` must not bind tighter */

			if (operand == 0) {
				return 0;
			}
			nd = ep_node_tok(e, BLCC_AST_CAST, t);
			blcc_ast_add(e->c, nd, typ);
			blcc_ast_add(e->c, nd, operand);
			return nd;
		}
	}
	{
		BlccNode *node = ep_parse_primary(e);

		return node == 0 ? 0 : ep_postfix_from(e, node);
	}
}
