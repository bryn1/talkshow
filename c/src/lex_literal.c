/*
 * c/src/lex_literal.c — the §2.3 escape core + literal scan + the
 * juxtaposed-string merge (esc_decode/lex_scan._literal/
 * _merge_juxtaposed; split byte-faithful from lexer.c by the MC 13792
 * phase-2 hygiene sweep / card 13840, DESIGN-v2 §3 LEXER-AST row).
 * ONE mechanism: the literal scan and the str-value decode share the
 * escape core (the file's law restated).
 */
#include "blcc/token.h"
/* ---- §2.3 escape core (ONE mechanism: literal scan + str-value) --------- */

/* Decodes literal CONTENTS (between the quotes); length or -1. */
static long esc_decode(const char *p, long n, char *out)
{
	long i = 0, o = 0;

	while (i < n) {
		char ch = p[i];

		if (ch != '\\') {
			out[o] = ch;
			o++;
			i++;
			continue;
		}
		if (i + 1 >= n) {
			return -1; /* the unterminated-escape row */
		}
		if (p[i + 1] == 'x') {
			long j = i + 2, v = 0;

			while (j < n && c_in(HEXD, p[j]) && j - (i + 2) < 2) {
				v = v * 16 + hexv(p[j]);
				j++;
			}
			if (j == i + 2) {
				return -1; /* '\x' needs at least one hex digit */
			}
			out[o] = esc_byte(v);
			o++;
			i = j;
			continue;
		}
		if (p[i + 1] >= '0' && p[i + 1] <= '7') {
			long j = i + 1, v = 0; /* octal WITHOUT a leading zero is
			                             legal; max 3 digits; \400 wraps */

			while (j < n && c_in(OCTD, p[j]) && j - (i + 1) < 3) {
				v = v * 8 + (p[j] - '0');
				j++;
			}
			out[o] = esc_byte(v);
			o++;
			i = j;
			continue;
		}
		{
			int v = esc_simple(p[i + 1]);

			if (v < 0) {
				return -1; /* the unknown-escape row */
			}
			out[o] = (char)v;
			o++;
			i += 2;
		}
	}
	return o;
}

char *blcc_lex_str_value(BlccCtx *c, const Tok *t, size_t *out_len)
{
	const char *s = t->text;
	long n = (long)t->len;
	long f = 0, l, inner, got;
	char *buf;

	if (t->kind != BLCC_TOK_STR && t->kind != BLCC_TOK_WSTR) {
		return 0;
	}
	while (f < n && s[f] != '"') {
		f++; /* WSTR: step over the L prefix (M6k K-5 spelling face) */
	}
	if (f >= n) {
		return 0;
	}
	l = n - 1;
	while (l > f && s[l] != '"') {
		l--;
	}
	if (l <= f) {
		return 0;
	}
	inner = l - f - 1;
	buf = blcc_arena_alloc(&c->arena, (size_t)(inner + 1));
	if (inner == 0) {
		buf[0] = 0;
		*out_len = 0;
		return buf;
	}
	got = esc_decode(s + f + 1, inner, buf);
	if (got < 0) {
		return 0; /* the disclosed merged-backslash corner (token-hood
		           * already proves validity; see token.h law row) */
	}
	buf[got] = 0;
	*out_len = (size_t)got;
	return buf;
}

/* ---- literal scan (lex_scan._literal, line-internal) -------------------- */

/* The str token carries the RAW spelling (era text law); validation
 * rides the ONE escape core; CHAR lands its decoded byte in imm (era
 * char_value: 0-255). Returns the new index, or -1 after the §8 row. */
long scan_literal(BlccCtx *c, const BlccSrc *src, long lno,
                         const char *t, long n, long start, TokVec *tv)
{
	char quote = t[start];
	long col = start + 1;
	long i = start + 1;
	char *buf = blcc_arena_alloc(&c->arena, (size_t)(n - start + 1));
	long dl = 0;
	Tok *tk;

	for (;;) {
		if (i >= n) {
			lex_err(c, src, lno, col, slice_cp(c, t, n, start, i),
			        (quote == '"') ? "unterminated string literal"
			                        : "unterminated char literal");
			return -1;
		}
		if (t[i] == quote) {
			i++;
			break;
		}
		if (t[i] == '\\') {
			char e;
			long j, v;

			if (i + 1 >= n) {
				lex_err(c, src, lno, col, slice_cp(c, t, n, start, i),
				        "unterminated escape in literal");
				return -1;
			}
			e = t[i + 1];
			if (e == 'x') {
				j = i + 2;
				while (j < n && c_in(HEXD, t[j]) && j - (i + 2) < 2) {
					j++;
				}
				if (j == i + 2) {
					lex_err(c, src, lno, i + 1,
					        slice_cp(c, t, n, i, j + 1),
					"'\\x' escape needs at least one hex digit");
					return -1;
				}
				{
					long k2 = i + 2, v2 = 0;

					while (k2 < j) {
						v2 = v2 * 16 + hexv(t[k2]);
						k2++;
					}
					buf[dl] = esc_byte(v2);
					dl++;
				}
				i = j;
				continue;
			}
			if (e >= '0' && e <= '7') {
				j = i + 1;
				v = 0;
				while (j < n && c_in(OCTD, t[j]) && j - (i + 1) < 3) {
					v = v * 8 + (t[j] - '0');
					j++;
				}
				buf[dl] = esc_byte(v);
				dl++;
				i = j;
				continue;
			}
			v = esc_simple(e);
			if (v >= 0) {
				buf[dl] = (char)v;
				dl++;
				i += 2;
				continue;
			}
			{
				char ebuf[2];
				char fbuf[3];

				ebuf[0] = e;
				ebuf[1] = 0;
				fbuf[0] = '\\';
				fbuf[1] = e;
				fbuf[2] = 0;
				blcc_diag(c, "lex", src->path, (int)lno, (int)(i + 1),
				          fbuf,
					"unknown escape '\\%s' is not in the pinned "
					"escape set (§3)", ebuf);
			}
			return -1;
		}
		buf[dl] = t[i];
		dl++;
		i++;
	}
	if (quote == '"') {
		tk = tok_push(c, tv);
		tk->kind = BLCC_TOK_STR;
		tk->file = 0;
		tk->line = (int)lno;
		tk->col = (int)col;
		tk->text = slice_cp(c, t, n, start, i);
		tk->len = (size_t)(i - start);
		tk->imm = 0;
		return i;
	}
	if (dl == 0) {
		lex_err(c, src, lno, col, slice_cp(c, t, n, start, i),
		        "empty char literal");
		return -1;
	}
	if (dl > 1) {
		lex_err(c, src, lno, col, slice_cp(c, t, n, start, i),
		        "char literal too long");
		return -1;
	}
	tk = tok_push(c, tv);
	tk->kind = BLCC_TOK_CHAR;
	tk->file = 0;
	tk->line = (int)lno;
	tk->col = (int)col;
	tk->text = slice_cp(c, t, n, start, i);
	tk->len = (size_t)(i - start);
	tk->imm = (unsigned char)buf[0]; /* era char_value: the byte */
	return i;
}

/* ---- juxtaposed-string merge (lex_scan._merge_juxtaposed, CL-3 law) ---- */

/* Whitespace and comments emit NO token, so consecutive STR tokens ARE
 * juxtaposed literals (same-line gap, zero gap, cross-line). ONE merged
 * literal: quotes OUTSIDE, concatenated CONTENTS inside (M4 W19 CL-3:
 * text AGREEs with value — the old raw join gave the attribute-name
 * readers `.data""`-family names). Position = the opener's. */
void merge_juxt(BlccCtx *c, TokVec *tv)
{
	Tok *o = tv->v;
	long m = 0, k;

	for (k = 0; k < tv->n; k++) {
		if (o[k].kind == BLCC_TOK_STR && m > 0 &&
		    o[m - 1].kind == BLCC_TOK_STR) {
			Tok *p = &o[m - 1];
			size_t v1 = 0, v2 = 0;
			char *a = blcc_lex_str_value(c, p, &v1);
			char *b = blcc_lex_str_value(c, &o[k], &v2);
			char *text;
			long x = 0, len = (long)(v1 + v2) + 2;

			if (a == 0 || b == 0) {
				continue; /* era: the value always exists here */
			}
			text = blcc_arena_alloc(&c->arena, (size_t)len + 1);
			text[0] = '"';
			while (x < (long)v1) {
				text[1 + x] = a[x];
				x++;
			}
			while (x - (long)v1 < (long)v2) {
				text[1 + x] = b[x - (long)v1];
				x++;
			}
			text[len - 1] = '"';
			text[len] = 0;
			p->text = text;
			p->len = (size_t)len;
			p->imm = 0;
		} else {
			if (m != k) {
				tok_set(&o[m], &o[k]);
			}
			m++;
		}
	}
	tv->n = m;
}
