/*
 * c/src/parser_stmt_util.c — the row token faces + the sync stack + the era out-list growth vector (the growing-node-array idiom) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_expr_comma(BlccExpr *e);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_at_punct(BlccTS *s, const char *text);
int blcc_ts_accept_punct(BlccTS *s, const char *text);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);

extern int strcmp(const char *a, const char *b);

int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);

#define PEEK()   blcc_ts_peek(&p->s, 0)
#define PEEK1()  blcc_ts_peek(&p->s, 1)
#define NEXT()   blcc_ts_next(&p->s)
#define AT_P(x)  blcc_ts_at_punct(&p->s, (x))
#define ACC_P(x) blcc_ts_accept_punct(&p->s, (x))

int sp_at_kw(BlccParser *p, const char *text)
{
	Tok *t = PEEK();

	return t->kind == BLCC_TOK_KW && strcmp(t->text, text) == 0;
}

Tok *sp_acc_kw(BlccParser *p, const char *text)
{
	if (!sp_at_kw(p, text)) {
		return 0;
	}
	return NEXT();
}

/* era TokenStream.expect_punct / expect_id (lex_model.py:81-93): peek,
 * LOUD, NO consume on the failure face. */
Tok *sp_expect_punct(BlccParser *p, const char *text)
{
	Tok *t = PEEK();

	if (AT_P(text)) {
		return NEXT();
	}
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
	    "expected '%s'", text);
	return 0;
}

Tok *sp_expect_id(BlccParser *p)
{
	Tok *t = PEEK();

	if (t->kind == BLCC_TOK_ID) {
		return NEXT();
	}
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
	    "expected an identifier");
	return 0;
}

/* arena decimal (era str(int) on the §8 payload/format faces). */
const char *sp_dec(BlccParser *p, long v)
{
	char tmp[24];
	int i = 0, neg = v < 0;
	long x = neg ? -v : v;
	char *d;
	int j;

	do {
		tmp[i++] = (char)('0' + (int)(x % 10));
		x /= 10;
	} while (x != 0);
	if (neg) {
		tmp[i++] = '-';
	}
	d = (char *)blcc_arena_alloc(&p->c->arena, (size_t)(i + 1));
	if (d == 0) {
		return 0;
	}
	for (j = 0; j < i; j++) {
		d[j] = tmp[i - 1 - j];
	}
	d[i] = '\0';
	return d;
}

/* push/pull the expression cursor (parser_decl.c law, same face). */
static void s_push(BlccParser *p)
{
	p->expr.s = p->s;
}

static void s_pull(BlccParser *p)
{
	p->s = p->expr.s;
}

/* era parse_comma_expression on the statement stream. */
BlccNode *s_comma(BlccParser *p)
{
	BlccNode *n;

	s_push(p);
	n = blcc_expr_comma(&p->expr);
	s_pull(p);
	return n;
}

/* ---- growing node arrays (the era out-list idiom) ---------------------- */

int arr_add(BlccParser *p, BlccArr *a, BlccNode *x)
{
	if (a->n >= a->cap) {
		BlccNode **v = (BlccNode **)blcc_grow(p, (void *)a->v,
		    &a->cap, a->cap + 9, sizeof(BlccNode *));

		if (v == 0) {
			return 0;
		}
		a->v = v;
	}
	a->v[a->n++] = x;
	return 1;
}
