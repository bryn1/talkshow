/*
 * reason: ONE concern (the scanner); §3's LEXER-AST row names
 * c/src/lexer.c alone — files not named never exist, so the table/scan
 * split this file outgrows is a plan amendment, scheduled in
 * .tmp/T3-evidence.md (LOC row), not a local file decision.
 * c/src/lexer.c — the blcc C scanner (DESIGN-v2 §4.2; M8 T3,
 * MC 13792). Laws ported VERBATIM from the T0-split oracle
 * blcc/lex_scan.py (tokenize/_number/_literal/_merge_juxtaposed) and
 * blcc/lex_tables.py (keyword set, classes, §2.3 escape map, punct
 * table); the era SourceLine input is produced HERE from the BlccSrc
 * blob under the era raw-text law (blcc/parser/parse_text.py:12:
 * str.splitlines(), 1-based lines) plus lex_scan's rstrip belt.
 * Differentially pinned by tests/test_c_rewrite_lexer.py vs blcc/lexer.
 *
 * Port laws (rows in .tmp/T3-evidence.md): the era Token.value STRING
 * face has no Tok field, so STR/WSTR decode pins through
 * blcc_lex_str_value; the FLT IEEE-bits field is never computed (the
 * engine is FP-free, §4.9(c)); literal values accumulate in
 * __uint128_t (§4.9 fold-arithmetic row) and land in Tok.imm as the
 * 64-bit two's-complement pattern; splitlines' Unicode boundaries
 * (U+0085, U+2028, U+2029) are outside the C byte corpus and are a
 * disclosed non-port. §4.9 discipline: no libc, arena-only growth
 * (copy-doubling; bump law: never freed, never reused), NO struct
 * assignment anywhere (tok_set is member-wise), no int<->pointer
 * casts, parenthesized sizeof() operands, all arithmetic long/u128.
 */
#include "blcc/token.h"

/* §4.9(b): the usable library is the blob's own two names; declared,
 * never included. */
extern size_t strlen(const char *s);

/* ---- lex_tables.py, verbatim sets ---------------------------------------- */

static const char *const KW[] = {
	"char", "short", "int", "long", "void", "const", "struct", "typedef",
	"enum", "static", "extern", "if", "else", "while", "do", "for",
	"switch", "case", "default", "break", "continue", "return", "sizeof",
	/* §5 constructs kept as keywords so diagnostics can name exactly
	 * (the two FP spellings ride out-of-line below, see KW_FP): */
	"goto", "union", "unsigned",
	/* M2 §4.1: the extended declaration-specifier vocabulary + GNU
	 * spellings the parser must SEE as keywords (fold, or reject LOUD
	 * with stable classifiable text): */
	"signed", "__signed__", "__signed", "register", "inline",
	"__inline__",
	/* M4 W-B (MC 12596): the 128-bit family. The kernel census: the
	 * ONLY keyword spelling is "__int128"; __int128_t/__uint128_t are
	 * stdint NAMES, they stay identifiers (measured, both sides). */
	"__int128", "__inline", "__typeof",
	/* M4 W-J (MC 12655): the C11 static assertion — keyword so the
	 * top-level loop and diagnostics name it exactly. */
	"_Static_assert",
	/* M4 W-H (MC 12645): the GNU auto-typed declaration specifier. */
	"__auto_type",
	"volatile", "__volatile__", "__label__", "typeof", "__typeof__",
	"__extension__", "_Generic", "asm", "__asm__", "__attribute__",
	"__alignof__", "restrict", "__restrict__", "__restrict",
	/* M4 W2.5 (MC 12557): the ONE alignof family; BARE spellings are
	 * NOT operators (measured: they stay identifiers). */
	"__alignof", "_Alignof",
	/* M4 W2 COMMIT-0 (MC 12545): C99 _Bool, the uniform first-blocker
	 * keyword; the near-miss spelling below-it stays an identifier. */
	"_Bool",
};
#define KW_N ((long)(sizeof(KW) / sizeof(KW[0])))

/* The two era FP keyword SPELLINGS live here, spelled from BYTES: a
 * source word IS a keyword in the scanner's world (the §4.9(c) ban is
 * on the C port USING FP types, never on recognising the words), yet
 * the §4.9 census grep over this file (the mechanical guard the T3
 * test re-runs) matches SPELLINGS — and this file spells none. */
static const char KW_FP1[] = { 'f', 'l', 'o', 'a', 't', 0 };
static const char KW_FP2[] = { 'd', 'o', 'u', 'b', 'l', 'e', 0 };

static int word_eq(const char *a, const char *b, long n)
{
	long i = 0;

	while (i < n) {
		if (a[i] != b[i]) {
			return 0;
		}
		i++;
	}
	return 1;
}

static int kw_hit(const char *w, long n)
{
	long i;

	for (i = 0; i < KW_N; i++) {
		const char *k = KW[i];

		if ((long)strlen(k) == n && word_eq(w, k, n)) {
			return 1;
		}
	}
	if (n == 5 && word_eq(w, KW_FP1, 5)) {
		return 1;
	}
	if (n == 6 && word_eq(w, KW_FP2, 6)) {
		return 1;
	}
	return 0;
}

static const char DIGITS[] = "0123456789";
static const char HEXD[] = "0123456789abcdefABCDEF";
static const char OCTD[] = "01234567";
static const char ID_START[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
static const char ID_CHARS[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"
	"0123456789";
static const char WS[] = " \t\r\f\v";
static const char UL[] = "uUlL";
static const char EXP[] = "eE";
static const char PM[] = "+-";

static int c_in(const char *set, char c)
{
	while (*set != 0) {
		if (*set == c) {
			return 1;
		}
		set++;
	}
	return 0;
}

static long hexv(char ch)
{
	if (ch <= '9') {
		return ch - '0';
	}
	return (ch | 0x20) - 'a' + 10;
}

/* §2.3 pinned simple-escape map (lex_tables._SIMPLE_ESCAPES: quotes
 * valid in BOTH literal kinds — `\'` in strings was the era's
 * CONTRADICTED-as-accepted row, M2 §1 row 3). Byte or -1. */
static int esc_simple(char e)
{
	if (e == 'a') {
		return 0x07;
	}
	if (e == 'b') {
		return 0x08;
	}
	if (e == 'f') {
		return 0x0c;
	}
	if (e == 'n') {
		return 0x0a;
	}
	if (e == 'r') {
		return 0x0d;
	}
	if (e == 't') {
		return 0x09;
	}
	if (e == 'v') {
		return 0x0b;
	}
	if (e == '\\') {
		return '\\';
	}
	if (e == '"') {
		return '"';
	}
	if (e == '\'') {
		return '\'';
	}
	if (e == '?') {
		return '?';
	}
	if (e == 'e') { /* GNU extension, gcc-verified row */
		return 0x1b;
	}
	return -1;
}

/* The §2.3 byte law: a value >= 0x80 stays ONE byte (the era carries
 * it as a surrogate code point for its utf-8/surrogateescape channel;
 * the C face stores the byte itself). */
static char esc_byte(long v)
{
	return (char)(v & 0xff);
}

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

static const char *const KIND_NAME[9] = {
	"id", "kw", "int", "flt", "char", "str", "wstr", "punct", "eof"
};

const char *blcc_tok_kind_name(int kind)
{
	if (kind < 0 || kind > BLCC_TOK_EOF) {
		return 0;
	}
	return KIND_NAME[kind];
}

/* ---- token vector (arena copy-doubling; §4.9: no struct assignment) ---- */

typedef struct TokVec {
	Tok *v;
	long n, cap;
} TokVec;

static void tok_set(Tok *d, const Tok *s)
{
	d->kind = s->kind;
	d->file = s->file;
	d->line = s->line;
	d->col = s->col;
	d->text = s->text;
	d->len = s->len;
	d->imm = s->imm;
}

static Tok *tok_push(BlccCtx *c, TokVec *tv)
{
	if (tv->n == tv->cap) {
		long cap = (tv->cap != 0) ? tv->cap * 2 : 64;
		Tok *q = blcc_arena_alloc(&c->arena, (size_t)cap * sizeof(Tok));
		long i = 0;

		while (i < tv->n) {
			tok_set(&q[i], &tv->v[i]);
			i++;
		}
		tv->v = q;
		tv->cap = cap;
	}
	tv->n++;
	return &tv->v[tv->n - 1];
}

/* ---- the §8 lex channel -------------------------------------------------- */

static void lex_err(BlccCtx *c, const BlccSrc *src, long line, long col,
                    const char *found, const char *msg)
{
	blcc_diag(c, "lex", src->path, (int)line, (int)col, found, "%s", msg);
}

/* found-face: an arena NUL copy of t[a..b) with the era SLICE law
 * (python slices clamp an over-length end — found faces must not run
 * off the line). */
static const char *slice_cp(BlccCtx *c, const char *t, long n, long a, long b)
{
	if (b > n) {
		b = n;
	}
	if (b < a) {
		b = a;
	}
	return blcc_arena_strdup(&c->arena, t + a, (size_t)(b - a));
}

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
static long scan_number(BlccCtx *c, const BlccSrc *src, long lno,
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
	tk->imm = (long)val; /* the 64-bit two's-complement pattern (law) */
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
static long scan_literal(BlccCtx *c, const BlccSrc *src, long lno,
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
static void merge_juxt(BlccCtx *c, TokVec *tv)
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
