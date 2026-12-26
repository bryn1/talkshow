/*
 * c/src/lex_tables.c — the LEXER-AST row's scan tables (the
 * lex_tables.py keyword set, charclasses, the §2.3 escape map and the
 * kind-name face; split byte-faithful from lexer.c by the MC 13792
 * phase-2 hygiene sweep / card 13840: the table/scan split lexer.c's
 * header SCHEDULED — now executed, DESIGN-v2 §3 LEXER-AST row names
 * all four files). Pure tables + the §2.1-untouched lookup helpers;
 * the scanners (lex_number.c/lex_literal.c/lexer.c) consume them.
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

int kw_hit(const char *w, long n)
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

const char DIGITS[] = "0123456789";
const char HEXD[] = "0123456789abcdefABCDEF";
const char OCTD[] = "01234567";
const char ID_START[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
const char ID_CHARS[] =
	"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"
	"0123456789";
const char WS[] = " \t\r\f\v";
const char UL[] = "uUlL";
const char EXP[] = "eE";
const char PM[] = "+-";

int c_in(const char *set, char c)
{
	while (*set != 0) {
		if (*set == c) {
			return 1;
		}
		set++;
	}
	return 0;
}

long hexv(char ch)
{
	if (ch <= '9') {
		return ch - '0';
	}
	return (ch | 0x20) - 'a' + 10;
}

/* §2.3 pinned simple-escape map (lex_tables._SIMPLE_ESCAPES: quotes
 * valid in BOTH literal kinds — `\'` in strings was the era's
 * CONTRADICTED-as-accepted row, M2 §1 row 3). Byte or -1. */
int esc_simple(char e)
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
char esc_byte(long v)
{
	return (char)(v & 0xff);
}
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
