/*
 * c/src/lexer.c — the blcc C scanner driver (DESIGN-v2 §4.2; M8 T3,
 * MC 13792). Post-sweep face (card 13840): the scan tables live in
 * lex_tables.c, the §2.1 law + number scan in lex_number.c, the escape
 * core + literal scan + juxtaposed merge in lex_literal.c — the row's
 * four files, each named in DESIGN-v2 §3. This file keeps the token
 * vector, the §8 lex channel, the punct classifier (PUNCT: the table
 * whose matcher lives HERE) and tokenize (lex_scan.tokenize; lines
 * from the blob). §4.9 discipline holds everywhere: no libc, arena-only
 * growth, no struct assignment, all arithmetic long/u128.
 */
#include "blcc/token.h"
/* Punct table: lex_tables._PUNCT, order-pinned (first match wins; the
 * longer spellings lead their groups). */
static const char *const PUNCT[] = {
	"<<=", ">>=", "...",
	"->", "++", "--", "<<", ">>", "&&", "||", "==", "!=", "<=", ">=",
	"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
	"(", ")", "{", "}", "[", "]", ";", ",", ".", "+", "-", "*", "/", "%",
	"=", "!", "<", ">", "&", "|", "^", "~", "?", ":",
};
#define PUNCT_N ((long)(sizeof(PUNCT) / sizeof(PUNCT[0])))
/* ---- token vector (arena copy-doubling; §4.9: no struct assignment) ---- */


void tok_set(Tok *d, const Tok *s)
{
	d->kind = s->kind;
	d->file = s->file;
	d->line = s->line;
	d->col = s->col;
	d->text = s->text;
	d->len = s->len;
	d->imm = s->imm;
}

Tok *tok_push(BlccCtx *c, TokVec *tv)
{
	if (tv->n == tv->cap) {
		/* T11-pre gap 5: the arena is bump-only, so a doubling
		 * copy leaks every superseded array (~1x final cap).
		 * Extend in place when the array sits at the arena top;
		 * otherwise grow x4 (superseded waste <= cap/3). */
		long cap = (tv->cap != 0) ? tv->cap * 4 : 64;

		if (tv->v != 0
		    && (char *)tv->v + (size_t)tv->cap * sizeof(Tok)
			== (char *)c->arena.cur
		    && (long)(cap - tv->cap) * (long)sizeof(Tok)
			<= (long)(c->arena.end - c->arena.cur)) {
			c->arena.cur += (long)(cap - tv->cap) * sizeof(Tok);
			tv->cap = cap;
		} else {
			Tok *q = blcc_arena_alloc(&c->arena,
			    (size_t)cap * sizeof(Tok));
			long i = 0;

			while (i < tv->n) {
				tok_set(&q[i], &tv->v[i]);
				i++;
			}
			tv->v = q;
			tv->cap = cap;
		}
	}
	tv->n++;
	return &tv->v[tv->n - 1];
}

/* ---- the §8 lex channel -------------------------------------------------- */

void lex_err(BlccCtx *c, const BlccSrc *src, long line, long col,
                    const char *found, const char *msg)
{
	blcc_diag(c, "lex", src->path, (int)line, (int)col, found, "%s", msg);
}

/* found-face: an arena NUL copy of t[a..b) with the era SLICE law
 * (python slices clamp an over-length end — found faces must not run
 * off the line). */
const char *slice_cp(BlccCtx *c, const char *t, long n, long a, long b)
{
	if (b > n) {
		b = n;
	}
	if (b < a) {
		b = a;
	}
	return blcc_arena_strdup(&c->arena, t + a, (size_t)(b - a));
}
/* ---- tokenize (lex_scan.tokenize; lines from the blob) ------------------- */

/* splitlines' ASCII boundary set (parse_text.py:12 law; Unicode
 * boundaries are the disclosed non-port — no C byte source carries
 * them). */
static int is_line_b(char ch)
{
	return ch == '\n' || ch == '\r' || ch == 0x0b || ch == 0x0c ||
	       ch == 0x1c || ch == 0x1d || ch == 0x1e;
}

int blcc_lex(BlccCtx *c, const BlccSrc *src, Tok **out, int *n)
{
	TokVec tv;
	long pos = 0, lno = 0, total = (long)src->len;
	int in_block = 0;
	long blk_line = 0, blk_col = 0;

	tv.v = 0;
	tv.n = 0;
	tv.cap = 0;
	*out = 0;
	*n = 0;
	while (pos < total) {
		long start = pos;
		long e = pos;
		const char *t = src->text + start;
		long ln, i = 0;

		while (e < total && !is_line_b(src->text[e])) {
			e++;
		}
		if (e < total) {
			pos = e + ((src->text[e] == '\r' && e + 1 < total &&
			            src->text[e + 1] == '\n') ? 2 : 1);
		} else {
			pos = e;
		}
		ln = e - start;
		while (ln > 0 && t[ln - 1] == '\r') {
			ln--; /* lex_scan's rstrip belt, ported verbatim (under
			       * the boundary law it never fires; the era carries
			       * it for the preprocessor's line faces) */
		}
		lno++;
		while (i < ln) {
			char ch = t[i];

			if (in_block != 0) {
				long j = i;

				while (j + 1 < ln &&
				       !(t[j] == '*' && t[j + 1] == '/')) {
					j++;
				}
				if (j + 1 >= ln) {
					i = ln; /* close-marker miss: whole line gone */
				} else {
					in_block = 0;
					i = j + 2;
				}
				continue;
			}
			if (c_in(WS, ch)) {
				i++;
				continue;
			}
			if (i + 1 < ln && t[i] == '/' && t[i + 1] == '/') {
				break; /* line comment: era `break` = line done */
			}
			if (i + 1 < ln && t[i] == '/' && t[i + 1] == '*') {
				in_block = 1;
				blk_line = lno; /* the opener keeps the EOF row */
				blk_col = i + 1;
				i += 2;
				continue;
			}
			if (ch == '#') {
				lex_err(c, src, lno, i + 1,
				        slice_cp(c, t, ln, i, i + 1),
				        "stray '#' outside a preprocessor directive");
				return 2;
			}
			if (c_in(ID_START, ch)) {
				long j = i;
				Tok *tk2;

				while (j < ln && c_in(ID_CHARS, t[j])) {
					j++;
				}
				if (j - i == 1 && t[i] == 'L' && j < ln && t[j] == '"') {
					/* M6k K-5 (card 13665): L glued to a string is
					 * the WIDE literal (quirks.c:80 `= L"DUMMY"`;
					 * the base read `L` as an identifier and walled
					 * `expected ';', found '"DUMMY"'`). Same escape
					 * scanner, kind wstr, position = the L's column
					 * (the era re-mints the token at i+1). The
					 * U"/u"/u8" spellings keep the base posture
					 * (named LOUD, not lexed) — volume 0 in the
					 * measured universe. */
					long lcol = i + 1;
					long idx = tv.n;

					i = scan_literal(c, src, lno, t, ln, j, &tv);
					if (i < 0) {
						return 2;
					}
					tk2 = &tv.v[idx];
					{
						const char *old = tk2->text;
						long oldn = (long)tk2->len;
						char *nt = blcc_arena_alloc(&c->arena,
						                            (size_t)oldn + 2);
						long x = 0;

						nt[0] = 'L';
						while (x < oldn) {
							nt[1 + x] = old[x];
							x++;
						}
						nt[1 + oldn] = 0;
						tk2->kind = BLCC_TOK_WSTR;
						tk2->col = (int)lcol;
						tk2->text = nt;
						tk2->len = (size_t)(oldn + 1);
					}
					continue;
				}
				tk2 = tok_push(c, &tv);
				tk2->kind = kw_hit(t + i, j - i) ? BLCC_TOK_KW
				                                 : BLCC_TOK_ID;
				tk2->file = 0;
				tk2->line = (int)lno;
				tk2->col = (int)(i + 1);
				tk2->text = slice_cp(c, t, ln, i, j);
				tk2->len = (size_t)(j - i);
				tk2->imm = 0;
				i = j;
				continue;
			}
			if (c_in(DIGITS, ch)) {
				i = scan_number(c, src, lno, t, ln, i, &tv);
				if (i < 0) {
					return 2;
				}
				continue;
			}
			if (ch == '"' || ch == '\'') {
				i = scan_literal(c, src, lno, t, ln, i, &tv);
				if (i < 0) {
					return 2;
				}
				continue;
			}
			{
				long p, plen = 0;

				for (p = 0; p < PUNCT_N; p++) {
					long q = 0;

					while (PUNCT[p][q] != 0 && i + q < ln &&
					       t[i + q] == PUNCT[p][q]) {
						q++;
					}
					if (PUNCT[p][q] == 0) {
						plen = q;
						break;
					}
				}
				if (plen == 0) {
					lex_err(c, src, lno, i + 1,
					        slice_cp(c, t, ln, i, i + 1),
					        "unclassifiable input");
					return 2;
				}
				{
					Tok *tk3 = tok_push(c, &tv);

					tk3->kind = BLCC_TOK_PUNCT;
					tk3->file = 0;
					tk3->line = (int)lno;
					tk3->col = (int)(i + 1);
					tk3->text = slice_cp(c, t, ln, i, i + plen);
					tk3->len = (size_t)plen;
					tk3->imm = 0;
				}
				i += plen;
			}
		}
	}
	if (in_block != 0) {
		lex_err(c, src, blk_line, blk_col, "/*",
		        "unterminated block comment");
		return 2;
	}
	merge_juxt(c, &tv);
	{
		Tok *tk4 = tok_push(c, &tv);

		tk4->kind = BLCC_TOK_EOF;
		tk4->file = 0;
		tk4->line = (int)((lno != 0) ? lno : 1);
		tk4->col = 1;
		tk4->text = blcc_arena_strdup(&c->arena, "<eof>", 5);
		tk4->len = 5;
		tk4->imm = 0;
	}
	*out = tv.v;
	*n = (int)tv.n;
	return 0;
}
