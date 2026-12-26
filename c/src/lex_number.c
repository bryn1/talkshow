/*
 * c/src/lex_number.c — the §2.1 typing law + number scan (the
 * num_type/suffix law and lex_scan._number; split byte-faithful from
 * lexer.c by the MC 13792 phase-2 hygiene sweep / card 13840, DESIGN-v2
 * §3 LEXER-AST row). ONE mechanism: blcc_lex's number arm and
 * blcc_tok_itype share this file's chain (the token.h law restated).
 */
#include "blcc/token.h"
/* ---- the §2.1 typing law (ONE mechanism: lexer + blcc_tok_itype) -------- */

typedef struct ChainRow {
	long w;          /* suffix-width rank 1..3 */
	const char *t;   /* era itype name */
	long bits;
	long uns;
} ChainRow;

/* DECIMAL reaches SIGNED types first (era comment, gcc-verified); the
 * 4th row is the tail every other spelling shares. */
static const ChainRow CHAIN_SIGNED[4] = {
	{ 1, "int", 32, 0 }, { 2, "long", 64, 0 }, { 3, "long long", 64, 0 },
	{ 3, "unsigned long long", 64, 1 }
};

/* HEX/OCTAL/BINARY may take the unsigned type EARLY (LP64 widths). */
static const ChainRow CHAIN_GEN[6] = {
	{ 1, "int", 32, 0 }, { 1, "unsigned int", 32, 1 },
	{ 2, "long", 64, 0 }, { 2, "unsigned long", 64, 1 },
	{ 3, "long long", 64, 0 }, { 3, "unsigned long long", 64, 1 }
};

static const char *num_type(__uint128_t v, long radix, long uns, long width)
{
	const ChainRow *chain;
	long i, cn;

	if (radix == 10 && uns == 0) {
		chain = CHAIN_SIGNED;
		cn = 4;
	} else {
		chain = CHAIN_GEN;
		cn = 6;
	}
	for (i = 0; i < cn; i++) {
		__uint128_t lim;

		if (uns != 0 && chain[i].uns == 0) {
			continue; /* u-suffix: the unsigned arm only */
		}
		if (width > 1 && chain[i].w < width) {
			continue; /* explicit l/ll: the width is reached for */
		}
		lim = (__uint128_t)1 << (chain[i].bits - (chain[i].uns == 0 ? 1 : 0));
		if (v < lim) {
			return chain[i].t;
		}
	}
	return 0; /* the era's out-of-range raise; the caller names it */
}

/* The suffix law (era sfx set + width ranks), shared by scan_number and
 * blcc_tok_itype. Returns 0 for a spelling OUTSIDE the pinned set
 * ("1zz": the malformed row — the scanner raises on it). */
static int sfx_law(const char *s, long m, long *uns, long *width)
{
	char a = 0, b = 0, c = 0;

	if (m > 0) {
		a = s[0];
	}
	if (m > 1) {
		b = s[1];
	}
	if (m > 2) {
		c = s[2];
	}
	if (a >= 'A' && a <= 'Z') {
		a = (char)(a + 32);
	}
	if (b >= 'A' && b <= 'Z') {
		b = (char)(b + 32);
	}
	if (c >= 'A' && c <= 'Z') {
		c = (char)(c + 32);
	}
	*uns = 0;
	*width = 1;
	if (m == 0) {
		return 1;
	}
	if (m == 1) {
		if (a == 'u') {
			*uns = 1;
			return 1;
		}
		if (a == 'l') {
			*width = 2;
			return 1;
		}
		return 0;
	}
	if (m == 2) {
		if ((a == 'u' && b == 'l') || (a == 'l' && b == 'u')) {
			*uns = 1; /* BOTH orders of the u+l pair are unsigned */
			*width = 2;
			return 1;
		}
		if (a == 'l' && b == 'l') {
			*width = 3;
			return 1;
		}
		return 0;
	}
	if (m == 3) {
		if ((a == 'u' && b == 'l' && c == 'l') ||
		    (a == 'l' && b == 'l' && c == 'u')) {
			*uns = 1;
			*width = 3;
			return 1;
		}
		return 0;
	}
	return 0; /* > 3 suffix chars: era malformed */
}

/* ---- number scan (lex_scan._number, line-internal) ---------------------- */

/* Returns the new index, or -1 after the §8 diagnostic was emitted. */
long scan_number(BlccCtx *c, const BlccSrc *src, long lno,
                        const char *t, long n, long start, TokVec *tv)
{
	long i = start;
	long radix = 10;
	long dstart, dend, k;
	__uint128_t val = 0;
	long uns, width;
	const char *ty;
	Tok *tk;

	if (t[i] == '0' && i + 1 < n && c_in("xX", t[i + 1])) {
		radix = 16;
		i += 2;
		k = i;
		while (k < n && c_in(HEXD, t[k])) {
			k++;
		}
		if (k == i) {
			lex_err(c, src, lno, start + 1,
			        slice_cp(c, t, n, start, i + 1),
			        "malformed hex integer literal");
			return -1;
		}
		i = k;
	} else if (t[i] == '0' && i + 1 < n && c_in("bB", t[i + 1])) {
		radix = 2;
		i += 2;
		k = i;
		while (k < n && (t[k] == '0' || t[k] == '1')) {
			k++;
		}
		if (k == i) {
			lex_err(c, src, lno, start + 1,
			        slice_cp(c, t, n, start, i + 1),
			        "malformed binary integer literal");
			return -1;
		}
		i = k;
	} else if (t[i] == '0' && i + 1 < n && c_in(DIGITS, t[i + 1])) {
		radix = 8;
		i += 1;
		k = i;
		while (k < n && c_in(OCTD, t[k])) {
			k++;
		}
		if (k < n && (t[k] == '8' || t[k] == '9')) {
			char dg[2];

			dg[0] = t[k];
			dg[1] = 0;
			blcc_diag(c, "lex", src->path, (int)lno, (int)(start + 1),
			          slice_cp(c, t, n, start, k + 1),
			          "octal literal has invalid digit '%s'", dg);
			return -1;
		}
		i = k;
	} else {
		while (i < n && c_in(DIGITS, t[i])) {
			i++;
		}
	}
	dstart = (radix == 16 || radix == 2) ? start + 2
	                                     : ((radix == 8) ? start + 1
	                                                      : start);
	dend = i;

	/* FLT spellings: '.' exponent part or e/E exponent — DECIMAL radix
	 * only (hex keeps the base posture: 0x1.5 lexes int '.' int). The
	 * era IEEE-754 BITS value field is never computed here: the engine
	 * is FP-free (§4.9(c)) and nothing downstream reads it. */
	if (radix == 10 && i < n && t[i] == '.') {
		i++;
		while (i < n && c_in(DIGITS, t[i])) {
			i++;
		}
		if (i < n && c_in(EXP, t[i])) {
			i++;
			if (i < n && c_in(PM, t[i])) {
				i++;
			}
			while (i < n && c_in(DIGITS, t[i])) {
				i++;
			}
		}
		if (i < n && (t[i] == 'f' || t[i] == 'F')) {
			i++;
		} else if (i < n && (t[i] == 'l' || t[i] == 'L')) {
			i++;
		}
		tk = tok_push(c, tv);
		tk->kind = BLCC_TOK_FLT;
		tk->file = 0;
		tk->line = (int)lno;
		tk->col = (int)(start + 1);
		tk->text = slice_cp(c, t, n, start, i);
		tk->len = (size_t)(i - start);
		tk->imm = 0;
		return i;
	} else if (radix == 10 && i < n && c_in(EXP, t[i])) {
		long j = i + 1;
		long m = j;

		if (j < n && c_in(PM, t[j])) {
			j++;
		}
		while (m < n && c_in(DIGITS, t[m])) {
			m++;
		}
		if (m > j) { /* real exponent: the era's is_float-arm */
			i = m;
			if (i < n && (t[i] == 'f' || t[i] == 'F')) {
				i++;
			} else if (i < n && (t[i] == 'l' || t[i] == 'L')) {
				i++;
			}
			tk = tok_push(c, tv);
			tk->kind = BLCC_TOK_FLT;
			tk->file = 0;
			tk->line = (int)lno;
			tk->col = (int)(start + 1);
			tk->text = slice_cp(c, t, n, start, i);
			tk->len = (size_t)(i - start);
			tk->imm = 0;
			return i;
		}
		/* "1e" stays a malformed NUMBER row, era (not a spelling) */
	}

	/* integer suffix: u/U + l/ll in ANY order (era `1lU` is valid). */
	{
		long sfx_start = i;

		while (i < n && c_in(UL, t[i])) {
			i++;
		}
		if (sfx_law(t + sfx_start, i - sfx_start, &uns, &width) == 0) {
			long j = i;

			while (j < n && c_in(ID_CHARS, t[j])) {
				j++;
			}
			lex_err(c, src, lno, start + 1,
			        slice_cp(c, t, n, start, j),
			        "malformed number literal");
			return -1;
		}
		if (i < n && c_in(ID_CHARS, t[i])) {
			long j = i;

			while (j < n && c_in(ID_CHARS, t[j])) {
				j++;
			}
			lex_err(c, src, lno, start + 1,
			        slice_cp(c, t, n, start, j),
			        "malformed number literal");
			return -1;
		}
	}

	for (k = dstart; k < dend; k++) {
		val = val * (__uint128_t)radix + (__uint128_t)hexv(t[k]);
	}
	ty = num_type(val, radix, uns, width);
	if (ty == 0) {
		lex_err(c, src, lno, start + 1, slice_cp(c, t, n, start, i),
		        "integer constant out of range");
		return -1;
	}
	tk = tok_push(c, tv);
	tk->kind = BLCC_TOK_INT;
	tk->file = 0;
	tk->line = (int)lno;
	tk->col = (int)(start + 1);
	tk->text = slice_cp(c, t, n, start, i);
	tk->len = (size_t)(i - start);
	tk->imm = (unsigned long long)val; /* the era value, masked-64 non-negative
	                                    * (token.h T3g law; num_type above already
	                                    * rejected >= 2**64, so no mask is lost) */
	(void)ty;
	return i;
}

/* INT-kind suffix law re-derived from the RAW spelling — the
 * blcc_tok_itype arm of the SAME chain (blcc_lex already rejected
 * every invalid spelling, so this never fails on a token it minted). */
const char *blcc_tok_itype(const Tok *t)
{
	const char *s = t->text;
	long n = (long)t->len;
	long radix = 10;
	long dstart, i = 0, k, uns, width;
	__uint128_t val = 0;

	if (t->kind != BLCC_TOK_INT) {
		return 0;
	}
	if (n > 1 && s[0] == '0' && c_in("xX", s[1])) {
		radix = 16;
		i = 2;
	} else if (n > 1 && s[0] == '0' && c_in("bB", s[1])) {
		radix = 2;
		i = 2;
	} else if (n > 1 && s[0] == '0' && c_in(DIGITS, s[1])) {
		radix = 8;
		i = 1;
	}
	dstart = i;
	if (radix == 16) {
		while (i < n && c_in(HEXD, s[i])) {
			i++;
		}
	} else if (radix == 8) {
		while (i < n && c_in(OCTD, s[i])) {
			i++;
		}
	} else if (radix == 2) {
		while (i < n && (s[i] == '0' || s[i] == '1')) {
			i++;
		}
	} else {
		while (i < n && c_in(DIGITS, s[i])) {
			i++;
		}
	}
	for (k = dstart; k < i; k++) {
		val = val * (__uint128_t)radix + (__uint128_t)hexv(s[k]);
	}
	if (sfx_law(s + i, n - i, &uns, &width) == 0) {
		return 0;
	}
	return num_type(val, radix, uns, width);
}
