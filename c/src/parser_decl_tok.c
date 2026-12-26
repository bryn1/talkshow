/*
 * c/src/parser_decl_tok.c — the decl-row token faces (acc/at keyword probes, the expect faces, the sync stack, pd_xexpr) + the node constructors pd_tok_node/pd_mk_builtin (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_expr_assign(BlccExpr *e);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_at_punct(BlccTS *s, const char *text);
int blcc_ts_accept_punct(BlccTS *s, const char *text);
BlccNode *pd_tok_node(BlccParser *p, int kind, const Tok *t);
BlccNode *pd_mk_builtin(BlccParser *p, const Tok *t, const char *name);
BlccNode *pd_xexpr(BlccParser *p);

extern int strcmp(const char *a, const char *b);

/* ---- node constructors -------------------------------------------------- */

BlccNode *pd_tok_node(BlccParser *p, int kind, const Tok *t)
{
	return blcc_ast_new(p->c, kind, 0, t->line, t->col);
}

BlccNode *pd_mk_builtin(BlccParser *p, const Tok *t, const char *name)
{
	BlccNode *n = pd_tok_node(p, BLCC_AST_BUILTIN_TYPE, t);

	if (n != 0) {
		n->text = name;
	}
	return n;
}

/* ---- token faces -------------------------------------------------------- */

#define AT_TS(s, txt) blcc_ts_at_punct(&(s)->s, txt)
#define NEXT() blcc_ts_next(&p->s)
#define PEEK() blcc_ts_peek(&p->s, 0)
#define PEEKK(k) blcc_ts_peek(&p->s, k)
#define AT_P(txt) blcc_ts_at_punct(&p->s, txt)
#define ACC_P(txt) blcc_ts_accept_punct(&p->s, txt)

#define IS_KW(t, s) ((t)->kind == BLCC_TOK_KW && strcmp((t)->text, s) == 0)
#define AT_KW(s) IS_KW(PEEK(), s)

Tok *pd_acc_kw(BlccParser *p, const char *w)
{
	if (AT_KW(w)) {
		return NEXT();
	}
	return 0;
}

int pd_at_kw2(BlccParser *p, const char *a, const char *b)
{
	Tok *t = PEEK();

	return t->kind == BLCC_TOK_KW
	    && (strcmp(t->text, a) == 0 || strcmp(t->text, b) == 0);
}

/* era expect_punct with the parser's own stream (same bytes as the T5b
 * expr face: "expected '%s'" at the offending token, phase parse). */
Tok *pd_expect_punct(BlccParser *p, const char *text)
{
	Tok *t;

	if (AT_P(text)) {
		return NEXT();
	}
	t = PEEK();
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
	    "expected '%s'", text);
	return 0;
}

Tok *pd_expect_id(BlccParser *p)
{
	Tok *t = PEEK();

	if (t->kind != BLCC_TOK_ID) {
		blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
		    "expected an identifier");
		return 0;
	}
	return NEXT();
}

/* era: p.expr.s IS p.s (ONE cursor). The C port keeps the streams as
 * struct fields; every crossing re-syncs the other side so both faces
 * advance the SAME position. BlccTS is a value struct: assignment is
 * the sync. */
/* push: the decl face drives, hand the cursor to the expression face. */
void pd_sync_push(BlccParser *p)
{
	p->expr.s = p->s;
}

/* pull: the expression face drove, hand the cursor back. */
void pd_sync_pull(BlccParser *p)
{
	p->s = p->expr.s;
}

BlccNode *pd_xexpr(BlccParser *p)
{
	BlccNode *n;

	pd_sync_push(p);
	n = blcc_expr_assign(&p->expr);
	pd_sync_pull(p);
	return n;
}
