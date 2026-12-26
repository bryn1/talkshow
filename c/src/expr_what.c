/*
 * c/src/expr_what.c — the node/text helpers: node mint + the era what.py found= face (blcc/what.py; the law behind every §5/§8 found-text) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/parser_int.h"

extern size_t strlen(const char *s);

/* ---- node + text helpers ------------------------------------------------- */

BlccNode *ep_node_tok(BlccExpr *e, int kind, const Tok *t)
{
	return blcc_ast_new(e->c, kind, 0, t->line, t->col);
}

BlccNode *ep_node_at(BlccExpr *e, int kind, const BlccNode *at)
{
	return blcc_ast_new(e->c, kind, at->file, at->line, at->col);
}

/* era `.format` sites over arena/.rodata text: join "<a> <b>" (the
 * types.c ty_what arena-join idiom). */
static const char *join2(BlccCtx *c, const char *a, const char *b)
{
	size_t la = strlen(a), lb = strlen(b), i = 0;
	char *s = blcc_arena_alloc(&c->arena, la + lb + 2);

	if (s == 0) {
		return "construct";                          /* §4.1 halted */
	}
	for (i = 0; i < la; i++) {
		s[i] = a[i];
	}
	s[la] = ' ';
	for (i = 0; i < lb; i++) {
		s[la + 1 + i] = b[i];
	}
	s[la + 1 + lb] = '\0';
	return s;
}

/* blcc/types/what.py ported, arm for arm (the §8 literal-naming law).
 * The BlccTy-facing TYPE arms live in types.c ty_what (T5a) — one era
 * module, per-face payload dispatch (.tmp/T5b-evidence.md census). */
const char *blcc_expr_what(BlccCtx *c, const BlccNode *n)
{
	switch (n->kind) {
	case BLCC_AST_IDENT:
		return n->text;                              /* what.py:11 */
	case BLCC_AST_INT_LIT:
		return "integer literal";
	case BLCC_AST_CHAR_LIT:
		return "char literal";
	case BLCC_AST_FLOAT_LIT:
		return "floating literal";
	case BLCC_AST_STR_LIT:
		return "string literal";
	case BLCC_AST_LABEL_ADDR:
		return "&&label";
	case BLCC_AST_STMT_EXPR:
		return "statement expression";
	case BLCC_AST_TYPE_OF:
		return "__typeof__";
	case BLCC_AST_QUALIFIED:
		return blcc_expr_what(c, n->kids[0]);
	case BLCC_AST_CALL:
		return "call expression";
	case BLCC_AST_CAST:
		return "cast expression";
	case BLCC_AST_SIZEOF:
		return "sizeof expression";
	case BLCC_AST_ALIGNOF:
		return "alignof expression";
	case BLCC_AST_BINARY:
		return join2(c, n->text, "expression");      /* "{op} expr" */
	case BLCC_AST_COND:
		return "conditional expression";
	case BLCC_AST_COMMA:
		return "comma expression";
	case BLCC_AST_UNARY:
		return join2(c, n->text, "expression");
	case BLCC_AST_BUILTIN_TYPE:
		return n->text;
	case BLCC_AST_PTR_TYPE:
		return "pointer";
	case BLCC_AST_ARRAY_TYPE:
		return "array";
	case BLCC_AST_FUNC_TYPE:
		return "function";
	case BLCC_AST_STRUCT_TYPE:
		return join2(c, "struct", n->text);          /* "struct tag" */
	case BLCC_AST_INIT_LIST:
		return "{";
	default:
		return "construct";                          /* what.py:57 */
	}
}
