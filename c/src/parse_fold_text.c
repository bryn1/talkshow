/*
 * c/src/parse_fold_text.c — memfold.py (§2.17): visibility + the expansion TEXT helpers (the printers; the fold law arms ride them) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
const char *pf_cat2(BlccParser *p, const char *a, const char *b);
void pf_mem_e(BlccMemHost *h, const char *pre, const char *mid,
                  const char *post);
void pf_mem_err(BlccMemHost *h, const BlccNode *at, const char *found,
                    const char *msg);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern void *memcpy(void *d, const void *s, size_t n);
extern int memcmp(const void *a, const void *b, size_t n);
extern void *memset(void *d, int c, size_t n);

/* ---- memfold.py (§2.17): THE fold law + the expansion TEXT ---------------
 * The REAL frame/temp/label host is T6a's emitter; the LAW and the text
 * live HERE (the differential harness drives them through the stub
 * face pinned in tests/test_c_rewrite_fold.py). `door` answers ok=0
 * where the host's _fold_const raises the §8 face. */

int blcc_mem_visible(const char *name, int defined)
{
	static const char *const F[4] = {
		"__builtin_memcpy", "__builtin_memset", "__builtin_memcmp",
		"__builtin_memmove"
	};
	static const char *const P[4] = { "memcpy", "memset", "memcmp",
	                                   "memmove" };
	int i;

	for (i = 0; i < 4; i++) {
		if (strcmp(F[i], name) == 0) {
			return 1;
		}
	}
	for (i = 0; i < 4; i++) {
		if (strcmp(P[i], name) == 0) {
			return defined ? 0 : 1;
		}
	}
	return 0;
}

/* the tiny arena formatters (the product never links libc printf —
 * test_main.c:760 furniture law): decimal and lowercase hex into a
 * caller-sized scratch, rendered into arena strings for the lines. */
const char *pf_dec_str(BlccMemHost *h, long long v)
{
	char buf[24];
	int i = 0, j, neg = v < 0;
	unsigned long long u = neg ? 0ULL - (unsigned long long)v
	    : (unsigned long long)v;
	char *s;

	do {
		buf[i++] = (char)('0' + (int)(u % 10));
		u /= 10;
	} while (u);
	if (neg) {
		buf[i++] = '-';
	}
	s = blcc_arena_alloc(&h->c->arena, (size_t)i + 1);
	if (s == 0) {
		return "";
	}
	for (j = 0; j < i; j++) {
		s[j] = buf[i - 1 - j];
	}
	s[i] = '\0';
	return s;
}

const char *pf_hex_str(BlccMemHost *h, unsigned long long v)
{
	static const char HEX[] = "0123456789abcdef";
	char buf[17];
	int i = 0, j;
	char *s;

	if (v == 0) {
		buf[i++] = '0';
	}
	while (v) {
		buf[i++] = HEX[v & 0xF];
		v >>= 4;
	}
	s = blcc_arena_alloc(&h->c->arena, (size_t)i + 1);
	if (s == 0) {
		return "";
	}
	for (j = 0; j < i; j++) {
		s[j] = buf[i - 1 - j];
	}
	s[i] = '\0';
	return s;
}

static void mem_push(BlccMemHost *h, const char *s)
{
	if (h->n_lines == h->cap_lines) {
		int cap = h->cap_lines ? h->cap_lines * 2 : 32;
		char **v = blcc_arena_alloc(&h->c->arena,
		    (size_t)cap * sizeof(char *));
		int i;

		if (v == 0) {
			return;
		}
		for (i = 0; i < h->n_lines; i++) {
			v[i] = h->lines[i];
		}
		h->lines = v;
		h->cap_lines = cap;
	}
	h->lines[h->n_lines++] = (char *)s;
}

/* _e: the "    " prefix law; the bare-label lines ride mem_push raw
 * (the era appends label rows to fn.lines UNINDENTED). */
void pf_mem_e(BlccMemHost *h, const char *pre, const char *mid,
                  const char *post)
{
	size_t n = strlen(pre) + strlen(mid) + strlen(post) + 5;
	char *s = blcc_arena_alloc(&h->c->arena, n);

	if (s == 0) {
		return;
	}
	s[0] = ' ';
	s[1] = ' ';
	s[2] = ' ';
	s[3] = ' ';
	memcpy(s + 4, pre, strlen(pre));
	memcpy(s + 4 + strlen(pre), mid, strlen(mid));
	memcpy(s + 4 + strlen(pre) + strlen(mid), post, strlen(post));
	s[n - 1] = '\0';
	mem_push(h, s);
}

void pf_mem_lab(BlccMemHost *h, const char *lab)
{
	mem_push(h, lab);
}

/* era _t: the slot law "8*(++top)(%rsp)". */
const char *pf_mem_t(BlccMemHost *h)
{
	h->temp_top++;
	return pf_cat2(h->p, pf_dec_str(h, 8LL * h->temp_top), "(%rsp)");
}

const char *pf_mem_label(BlccMemHost *h, const char *what)
{
	h->label_n++;
	return blcc_msg(h->p, ".L", blcc_msg(h->p, what, "_",
	    pf_dec_str(h, h->label_n)), "");
}

void pf_mem_err(BlccMemHost *h, const BlccNode *at, const char *found,
                    const char *msg)
{
	h->err = 1;
	h->err_msg = msg;
	h->err_found = found;
	h->err_line = at->line;
	h->err_col = at->col;
}
