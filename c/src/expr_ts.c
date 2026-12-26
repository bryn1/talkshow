/*
 * c/src/expr_ts.c — init + the era TokenStream expect face (lex_model.py:79-93; the stream the row minted, one mechanism T5c/T5d ride) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_expr_init(BlccExpr *e, BlccCtx *c, Tok *toks, int n,
                    const char *path, const BlccExprHooks *h);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_at_punct(BlccTS *s, const char *text);

extern int strcmp(const char *a, const char *b);

/* ---- init + the stream expect face (lex_model.py:79-93) ------------------ */

void blcc_expr_init(BlccExpr *e, BlccCtx *c, Tok *toks, int n,
                    const char *path, const BlccExprHooks *h)
{
	e->c = c;
	e->s.toks = toks;
	e->s.n = n;
	e->s.i = 0;
	e->path = path;
	e->h = h;
	e->lenient_calls = 0;
	e->choose_folded = 0;
}

Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text)
{
	Tok *t;

	if (blcc_ts_at_punct(&e->s, text)) {
		return blcc_ts_next(&e->s);
	}
	t = blcc_ts_peek(&e->s, 0);
	blcc_diag(e->c, phase, e->path, t->line, t->col, t->text,
	    "expected '%s'", text);
	return 0;
}

Tok *blcc_ts_expect_id(BlccExpr *e, const char *phase)
{
	Tok *t = blcc_ts_peek(&e->s, 0);

	if (t->kind != BLCC_TOK_ID) {
		blcc_diag(e->c, phase, e->path, t->line, t->col, t->text,
		    "expected an identifier");
		return 0;
	}
	return blcc_ts_next(&e->s);
}

/* The pure stream-cursor half (era peek/next/at/accept; NO diag face —
 * the expect_* above own the §8 channel). */
Tok *blcc_ts_peek(BlccTS *s, int k)
{
	int j = s->i + k;

	if (j >= s->n) {
		j = s->n - 1;
	}
	return &s->toks[j];
}

Tok *blcc_ts_next(BlccTS *s)
{
	Tok *t = blcc_ts_peek(s, 0);

	if (t->kind != BLCC_TOK_EOF) {
		s->i++;
	}
	return t;
}

int blcc_ts_at_punct(BlccTS *s, const char *text)
{
	Tok *t = blcc_ts_peek(s, 0);

	return t->kind == BLCC_TOK_PUNCT && strcmp(t->text, text) == 0;
}

int blcc_ts_accept_punct(BlccTS *s, const char *text)
{
	if (blcc_ts_at_punct(s, text)) {
		blcc_ts_next(s);
		return 1;
	}
	return 0;
}
