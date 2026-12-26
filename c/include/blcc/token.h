/*
 * c/include/blcc/token.h — the token face of the C lexer (DESIGN-v2
 * §4.2; M8 T3, MC 13792). Tok is §4.2's pinned struct verbatim: the era
 * face (blcc/lex_model.py Token) minus what §4.9's FP-free, arena-only
 * C cannot carry — see the imm/flt/str laws below and the port rows in
 * .tmp/T3-evidence.md. Laws are ported from the T0-split oracle
 * (blcc/lex_scan.py + lex_tables.py); tests/test_c_rewrite_lexer.py is
 * the differential pin against blcc/lexer.py.
 */
#ifndef BLCC_TOKEN_H
#define BLCC_TOKEN_H

#include "blcc.h"

/* Kind inventory = the era kind strings (lex_scan.py): the harness
 * prints blcc_tok_kind_name() so the python leg compares faces. */
enum {
	BLCC_TOK_ID,   /* "id"    */
	BLCC_TOK_KW,   /* "kw"    */
	BLCC_TOK_INT,  /* "int"   */
	BLCC_TOK_FLT,  /* "flt"   */
	BLCC_TOK_CHAR, /* "char"  */
	BLCC_TOK_STR,  /* "str"   */
	BLCC_TOK_WSTR, /* "wstr"  */
	BLCC_TOK_PUNCT,/* "punct" */
	BLCC_TOK_EOF   /* "eof"   */
};

/* §4.2 struct, fields as pinned. file is a file SLOT index (§4.2 pins
 * int; the preprocessor's #line universe is T4) — blcc_lex mints 0 for
 * the primary input and diagnostics answer through BlccSrc.path.
 * imm (T3g, MC 13792 phase 2): INT = the literal's masked-64 pattern
 * as `unsigned long long`, NON-NEGATIVE — the era carries integer
 * literal VALUES as non-negative masked-64 patterns (lex_scan value =
 * int(digits, radix) < 2**64; the era emits `0xffffffffffffffffUL` as
 * movabsq $18446744073709551615), the BC-1 era-conformance census the
 * T6a gate fired (7,680 literals >= 2**63 across 625/706 sealed
 * streams). This is §4.9's ONE named exception: literal-value
 * CARRIAGE uses unsigned long long; the §4.9 integer law (unsigned
 * ONLY where the ported law is unsigned) stands everywhere else, and
 * the §2.1 suffix-typing law is UNCHANGED (blcc_tok_itype).
 * CHAR = the decoded byte 0-255; every other kind = 0 (§4.9(c): the
 * FLT IEEE-bits field is FP-free-never-computed). The serializer
 * faces keep the era §dump display law (signed-64 wrap print, the
 * era _m64 face) — carriage widened, display bytes unchanged. */
typedef struct Tok {
	int kind;
	int file, line, col;   /* 1-based, the era location law */
	const char *text;      /* arena copy of the era text face */
	size_t len;            /* text length in bytes (NUL lives at [len]) */
	unsigned long long imm;
} Tok;

/* §4.2 signature. Splits BlccSrc text with the era raw-text law
 * (parse_text.py:12 str.splitlines + lex_scan's rstrip belt); all
 * scanning laws are lex_scan.py's, ported. On rc 0 the token array
 * (array AND every text arena-owned, §4.1/§4.9); the stream always
 * ends with the eof token ("<eof>", last line, col 1). On rc 2 a §8
 * `lex:` diagnostic was emitted and NO stream is returned (*out=0,
 * *n=0 — the era exception loses the list). */
int blcc_lex(BlccCtx *c, const BlccSrc *src, Tok **out, int *n);

/* Kind face: the era strings above; NULL outside the inventory. */
const char *blcc_tok_kind_name(int kind);

/* The §2.1 suffix-typing law (the SAME chain lexer.c selects from —
 * one mechanism): the era Token.itype for a lexed INT token; NULL for
 * any other kind. */
const char *blcc_tok_itype(const Tok *t);

/* The era Token.value bytes for a lexed STR/WSTR token (arena copy,
 * NUL at [out_len]): the decoded contents between the quotes under the
 * §2.3 pinned escape set. NULL for other kinds, and for the one era
 * text-law corner the pinned Tok cannot carry: a MERGED literal whose
 * decoded contents themselves contain a backslash (era keeps the value
 * field beside text; §4.2's Tok carries text — CL-3 rebuilt text to
 * AGREE with value, so decode-on-text is exact for every spelling the
 * era does not re-decode; the corner is disclosed in T3-evidence). */
char *blcc_lex_str_value(BlccCtx *c, const Tok *t, size_t *out_len);

/* ---- internal shared surface (the §3 LEXER-AST row's four .c files,
 * named by the MC 13792 phase-2 hygiene sweep / card 13840; the §3
 * "files not named never exist" law, and preprocessor.h's precedent:
 * the row's shared types live HERE, not in a new header). These are
 * NOT the product face — blcc_lex et al. above remain the only
 * documented entry points; consumers outside the row use nothing
 * below. ---- */

/* lexer.c — token vector (arena copy-doubling, §4.9 no struct
 * assignment: tok_set is member-wise) + the §8 lex channel + slice
 * copy. */
typedef struct TokVec {
	Tok *v;
	long n, cap;
} TokVec;

void tok_set(Tok *d, const Tok *s);
Tok *tok_push(BlccCtx *c, TokVec *tv);
void lex_err(BlccCtx *c, const BlccSrc *src, long line, long col,
             const char *found, const char *msg);
const char *slice_cp(BlccCtx *c, const char *t, long n, long a, long b);

/* lex_tables.c — the charclass tables (the era charclass strings;
 * c_in/hexv are their membership/value helpers) + the keyword and
 * §2.3 escape lookups. */
extern const char DIGITS[];
extern const char HEXD[];
extern const char OCTD[];
extern const char ID_START[];
extern const char ID_CHARS[];
extern const char WS[];
extern const char UL[];
extern const char EXP[];
extern const char PM[];

int c_in(const char *set, char c);
long hexv(char ch);
int kw_hit(const char *w, long n);
int esc_simple(char e);
char esc_byte(long v);

/* lex_number.c / lex_literal.c — the scanner arms: append tokens to
 * tv, return the resume index (tokenize law). */
long scan_number(BlccCtx *c, const BlccSrc *src, long lno,
                 const char *t, long n, long start, TokVec *tv);
long scan_literal(BlccCtx *c, const BlccSrc *src, long lno,
                  const char *t, long n, long start, TokVec *tv);
void merge_juxt(BlccCtx *c, TokVec *tv);

#endif /* BLCC_TOKEN_H */
