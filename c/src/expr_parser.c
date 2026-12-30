/*
 * c/src/expr_parser.c — the blcc C expression parser CORE (DESIGN-v2 §3
 * PARSER-SEMA row, §4.4; M8 T5b, MC 13792 card 13832): the precedence
 * tables and their walkers, the entry levels (comma/assign/?:/binary),
 * the primary face and the driver. The HY2 sweep (card 13841) executed
 * the split this file's header SCHEDULED: the §2 builtin intercepts
 * ride expr_builtin.c, postfix expr_postfix.c, the unary/sizeof family
 * expr_unary.c, the lvalue law expr_lvalue.c, the callable/type-start
 * views expr_callable.c, the what.py face expr_what.c, the stream face
 * expr_ts.c, _Generic expr_generic.c, the light mirror
 * expr_arith_light.c + expr_type_light.c (all §3-named). Precedence
 * tables stay WITH the climbing law; tables ride their only matcher.
 * §4.9(b): no libc — usable names externed; arena-owned strings.
 */

#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"

#include "blcc/parser_int.h"

/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *ep_node_tok(BlccExpr *e, int kind, const Tok *t);
BlccNode *ep_node_at(BlccExpr *e, int kind, const BlccNode *at);
int ep_check_lvalue(BlccExpr *e, BlccNode *node, const Tok *tok,
                       const char *context);
BlccNode *blcc_expr_assign(BlccExpr *e);
BlccNode *ep_parse_binary(BlccExpr *e, int min_prec);
BlccNode *ep_parse_unary(BlccExpr *e);
BlccNode *ep_parse_generic(BlccExpr *e, const Tok *t);
Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text);
Tok *blcc_ts_expect_id(BlccExpr *e, const char *phase);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_at_punct(BlccTS *s, const char *text);
int blcc_ts_accept_punct(BlccTS *s, const char *text);

/* §4.9(b): the usable library is the blob's own names; declared,
 * never included (argv.c/types.c idiom — after the umbrella so the
 * self-typed size_t is visible). */
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
/* ---- era tables (expr_parser.py:19-43), verbatim ---------------------- */

typedef struct { const char *op; int prec; } PrecRow;

/* BINARY_PREC (expr_parser.py:19-27): one table, walked — never a
 * restated dict. Unknown punct answers -1 (the era membership check). */
static const PrecRow PREC[] = {
	{ "||", 1 }, { "&&", 2 },
	{ "|", 3 }, { "^", 4 }, { "&", 5 },
	{ "==", 6 }, { "!=", 6 },
	{ "<", 7 }, { "<=", 7 }, { ">", 7 }, { ">=", 7 },
	{ "<<", 8 }, { ">>", 8 },
	{ "+", 9 }, { "-", 9 },
	{ "*", 10 }, { "/", 10 }, { "%", 10 }
};
/* COMPOUND_ASSIGN_OPS (expr_parser.py:28-29). */
static const char *const CMP_ASSIGN[] = {
	"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="
};
int ep_in_table(const char *const *t, int n, const char *s)
{
	int i;

	for (i = 0; i < n; i++) {
		if (strcmp(t[i], s) == 0) {
			return 1;
		}
	}
	return 0;
}
static int op_prec(const char *s)
{
	int i;

	for (i = 0; i < NELEMS(PREC); i++) {
		if (strcmp(PREC[i].op, s) == 0) {
			return PREC[i].prec;
		}
	}
	return -1;     /* the era membership check: an unknown punct
	                * BREAKS the walk (no prec-0 row exists) */
}
static BlccNode *struct_type(BlccExpr *e, const BlccNode *node)
{
	BlccNode *ty = e->h->expr_type(e->h->ud, node);

	return (ty != 0 && ty->kind == BLCC_AST_STRUCT_TYPE) ? ty : 0;
}
/* ---- forward decls -------------------------------------------------------- */

static BlccNode *cond_after_test(BlccExpr *e, BlccNode *test, const Tok *t);
static BlccNode *cond_tail(BlccExpr *e);
/* ---- the entry levels (expr_parser.py:175-246) --------------------------- */

BlccNode *ep_parse_comma_w(BlccExpr *e)
{
	BlccNode *left = blcc_expr_assign(e);

	while (left != 0 && blcc_ts_accept_punct(&e->s, ",")) {
		BlccNode *right = blcc_expr_assign(e);
		BlccNode *nd;

		if (right == 0) {
			return 0;
		}
		nd = ep_node_at(e, BLCC_AST_COMMA, left);
		blcc_ast_add(e->c, nd, left);
		blcc_ast_add(e->c, nd, right);
		left = nd;
	}
	return left;
}
BlccNode *blcc_expr_comma(BlccExpr *e)
{
	return ep_parse_comma_w(e);
}
BlccNode *blcc_expr_assign(BlccExpr *e)
{
	BlccNode *left = ep_parse_binary(e, 0);
	Tok *t;
	const char *op;

	if (left == 0) {
		return 0;
	}
	t = blcc_ts_peek(&e->s, 0);
	if (t->kind != BLCC_TOK_PUNCT) {
		return left;
	}
	op = t->text;
	if (strcmp(op, "?") == 0) {
		/* §1c AMENDMENT v4.2 (MC 12486): `?:` IS the entry
		 * level's operator; assignment binds LOOSER than it. */
		return cond_after_test(e, left, t);
	}
	if (strcmp(op, "=") == 0
	    || ep_in_table(CMP_ASSIGN, NELEMS(CMP_ASSIGN), op)) {
		BlccNode *value;
		int plain = strcmp(op, "=") == 0;

		blcc_ts_next(&e->s);
		value = blcc_expr_assign(e);             /* right-associative */
		if (value == 0) {
			return 0;
		}
		if (ep_check_lvalue(e, left, t, "assignment") != 0) {
			return 0;
		}
		if (!plain && struct_type(e, left) != 0) {
			/* W-H COMMIT-2 (expr_parser.py:189-201): the plain
			 * `=` moved to the MEASURED block-copy law decided
			 * by FULL types at codegen; the COMPOUND ops keep
			 * the shipped §5 sentence (`s += t` is gcc rc1). */
			LOUDN("sema", t, op,
				"'struct assignment' is not in the subset (§5) — assign member by member");
		}
		{ /* era location law: the node rides the LEFT position. */
			BlccNode *nd = ep_node_at(e,
			    plain ? BLCC_AST_ASSIGN : BLCC_AST_ASSIGN_OP,
			    left);

			if (!plain) {
				nd->text = op;
			}
			blcc_ast_add(e->c, nd, left);
			blcc_ast_add(e->c, nd, value);
			return nd;
		}
	}
	return left;
}
static BlccNode *cond_after_test(BlccExpr *e, BlccNode *test, const Tok *t)
{
	BlccNode *nd = ep_node_tok(e, BLCC_AST_COND, t);

	blcc_ts_next(&e->s);                            /* consume '?' */
	if (blcc_ts_at_punct(&e->s, ":")) {
		/* GNU `a ?: b` — a evaluated ONCE, its value when true
		 * (expr_parser.py:212-217): arm1 None → 2 kids, gnu=1. */
		BlccNode *tail;

		blcc_ts_next(&e->s);
		tail = cond_tail(e);
		if (tail == 0) {
			return 0;
		}
		nd->imm = 1;
		blcc_ast_add(e->c, nd, test);
		blcc_ast_add(e->c, nd, tail);
		return nd;
	}
	{ /* MIDDLE = a full comma expression; THIRD = a conditional-
	   * expression WITHOUT the assignment level (`a ? b : c = d`
	   * is a syntax error, gcc rc1 — the harness trailing check). */
		BlccNode *middle = ep_parse_comma_w(e);
		BlccNode *third;

		if (middle == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ":") == 0) {
			return 0;
		}
		third = cond_tail(e);
		if (third == 0) {
			return 0;
		}
		blcc_ast_add(e->c, nd, test);
		blcc_ast_add(e->c, nd, middle);
		blcc_ast_add(e->c, nd, third);
		return nd;
	}
}
/* _parse_cond_tail (expr_parser.py:223-230): binary + nested `?:`,
 * right-assoc chains ride the recursion — no assignment. */
static BlccNode *cond_tail(BlccExpr *e)
{
	BlccNode *left = ep_parse_binary(e, 0);
	Tok *t;

	if (left == 0) {
		return 0;
	}
	t = blcc_ts_peek(&e->s, 0);
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "?") == 0) {
		return cond_after_test(e, left, t);
	}
	return left;
}
/* ---- binary: precedence climbing, left-associative (250-267) ------------ */

BlccNode *ep_parse_binary(BlccExpr *e, int min_prec)
{
	BlccNode *left = ep_parse_unary(e);

	while (left != 0) {
		Tok *t = blcc_ts_peek(&e->s, 0);
		int prec;
		BlccNode *right, *nd;

		if (t->kind != BLCC_TOK_PUNCT) {
			return left;
		}
		prec = op_prec(t->text);
		if (prec < min_prec) {
			return left;
		}
		blcc_ts_next(&e->s);
		right = ep_parse_binary(e, prec + 1);
		if (right == 0) {
			return 0;
		}
		if (strcmp(t->text, "==") == 0 || strcmp(t->text, "!=") == 0) {
			if (struct_type(e, left) != 0
			    || struct_type(e, right) != 0) {
				LOUDN("sema", t, t->text,
				      "'struct comparison' is not in the subset (§5)");
			}
		}
		nd = ep_node_tok(e, BLCC_AST_BINARY, t);
		nd->text = t->text;
		blcc_ast_add(e->c, nd, left);
		blcc_ast_add(e->c, nd, right);
		left = nd;
	}
	return 0;                                       /* ep_parse_unary 0 */
}
/* ---- primary (656-701) --------------------------------------------------- */

BlccNode *ep_parse_primary(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_next(&e->s);
	BlccNode *nd;

	if (t->kind == BLCC_TOK_INT) {
		nd = ep_node_tok(e, BLCC_AST_INT_LIT, t);
		nd->imm = t->imm;
		nd->text = blcc_tok_itype(t);
		return nd;
	}
	if (t->kind == BLCC_TOK_CHAR) {
		nd = ep_node_tok(e, BLCC_AST_CHAR_LIT, t);
		nd->imm = t->imm;
		return nd;
	}
	if (t->kind == BLCC_TOK_FLT) {
		/* §4.2 imm law: the C Tok carries NO IEEE-bits face
		 * (FP-free); keep the decimal spelling instead — the
		 * data layer (data_float.c) turns it into IEEE bits,
		 * and _ty reads the f/F suffix from the spelling. */
		nd = ep_node_tok(e, BLCC_AST_FLOAT_LIT, t);
		nd->imm = t->imm;
		nd->text = t->text;
		nd->len = t->len;
		return nd;
	}
	if (t->kind == BLCC_TOK_STR || t->kind == BLCC_TOK_WSTR) {
		size_t vl = 0;
		char *v = blcc_lex_str_value(e->c, t, &vl);

		nd = ep_node_tok(e,
		    t->kind == BLCC_TOK_STR ? BLCC_AST_STR_LIT
		    : BLCC_AST_WSTR_LIT, t);
		if (v != 0) {
			nd->text = v;
			nd->len = vl;
		} else {
			/* The merged-literal-with-backslash corner the T3
			 * port disclosed: the era value face survives,
			 * the C text rebuild is the face (T3-evidence). */
			nd->text = t->text;
			nd->len = t->len;
		}
		return nd;
	}
	if (t->kind == BLCC_TOK_ID) {
		nd = ep_node_tok(e, BLCC_AST_IDENT, t);
		nd->text = t->text;
		nd->len = t->len;
		return nd;
	}
	if (t->kind == BLCC_TOK_KW && strcmp(t->text, "_Generic") == 0) {
		return ep_parse_generic(e, t);
	}
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "&&") == 0) {
		/* §2.6 labels-as-values: `&&label` is a primary
		 * (_THIS_IP_). gcc accepts the parse, codegen LOUDs. */
		Tok *lt = blcc_ts_expect_id(e, "parse");

		if (lt == 0) {
			return 0;
		}
		nd = ep_node_tok(e, BLCC_AST_LABEL_ADDR, t);
		nd->text = lt->text;
		return nd;
	}
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "(") == 0) {
		if (blcc_ts_at_punct(&e->s, "{")) {
			/* §1 row 6 / §2.4 GNU statement-expression: the
			 * era bare-unit face (parse_stmts hook absent)
			 * answers the SAME parse wall T5d replaces. */
			if (h->parse_stmt_expr == 0) {
				LOUDN("parse", t, "{",
				      "expected an expression");
			}
			return h->parse_stmt_expr(h->ud, t);
		}
		/* §1c: the PARENTHESIZED form admits the full
		 * `expression` (W-G PROMOTION). */
		nd = ep_parse_comma_w(e);
		if (nd == 0) {
			return 0;
		}
		return blcc_ts_expect_punct(e, "parse", ")") != 0 ? nd : 0;
	}
	LOUDN("parse", t, t->text, "expected an expression");
}
