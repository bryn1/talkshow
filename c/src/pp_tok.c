/*
 * c/src/pp_tok.c — the PREPROC row's tokenizer + logical lines (the
 * era pp_expand/tokenize.py _CHUNK_RE first-match law and pp_text.py
 * pass-0 backslash splice / pass-1 comment strip: source text in,
 * token runs per logical line out; M8 T4, MC 13792; split
 * byte-faithful from pp_text.c by the MC 13792 phase-2 hygiene sweep /
 * card 13840, DESIGN-v2 §3).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s); /* §4.9(b) usable library */
extern int strcmp(const char *a, const char *b);
/* ---- tokenize (pp_expand/tokenize.py _CHUNK_RE, first-match order) ---- */

static const char *OPS[] = {
	"<<=", ">>=", "...", "->", "++", "--", "<<", ">>", "&&", "||",
	"==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", "%=", "&=",
	"^=", "|=", "##", 0
};

void pp_tokenize(BlccCtx *c, const char *text, PpTokVec *out)
{
	long i = 0, n = (long)strlen(text);
	while (i < n) {
		int b = (unsigned char)text[i];
		long j = i;
		if (b == '"' || b == '\'') {
			j++;
			while (j < n && (unsigned char)text[j] != b) {
				if ((unsigned char)text[j] == '\\' && j + 1 < n)
					j += 2;
				else
					j++;
			}
			if (j < n)
				j++;
		} else if (pp_ident_start(b)) {
			j++;
			while (j < n && pp_ident_cont((unsigned char)text[j]))
				j++;
		} else if (b >= '0' && b <= '9') {
			while (j < n && (pp_ident_cont((unsigned char)text[j])
			    || text[j] == '.'))
				j++;
		} else if (pp_in_set(WS_SET, b)) {
			while (j < n && pp_in_set(WS_SET, (unsigned char)text[j]))
				j++;
		} else {
			const char **op;
			for (op = OPS; *op; op++) {
				const char *o = *op;
				long k = 0, l = (long)strlen(o);
				int fits = 1;
				for (k = 0; k < l; k++) {
					if (i + k >= n || text[i + k] != o[k]) {
						fits = 0;
						break;
					}
				}
				if (fits) {
					j = i + l;
					break;
				}
			}
			if (j == i)
				j = i + 1;              /* final "." = any char */
		}
		pp_tv_push(c, out, blcc_arena_strdup(&c->arena, text + i,
		    (size_t)(j - i)));
		i = j;
	}
}

/* ---- pass 0 splice + pass 1 comment strip (pp_text.py _splice/
 * _strip_comments: backslash-newline joins logical lines, EVERY segment
 * that ends in a backslash loses that one char, a block comment becomes
 * ONE space carried across logical lines, strings opaque, "//" drops
 * the rest). ---- */

static int ends_bs(const char *s)
{
	size_t l = strlen(s);
	return l > 0 && s[l - 1] == '\\';
}

static char *join_segs(BlccCtx *c, char **segs, long ns)
{
	size_t total = 1, p = 0;
	long k;
	char *out;
	for (k = 0; k < ns; k++)
		total += strlen(segs[k]);
	out = blcc_arena_alloc(&c->arena, total);
	for (k = 0; k < ns; k++) {
		size_t l = strlen(segs[k]), j;
		for (j = 0; j < l; j++)
			out[p++] = segs[k][j];
	}
	out[p] = '\0';
	return out;
}

int pp_lines(BlccCtx *c, const char *text, PpLine **out, long *n_out)
{
	BlccArena *a = &c->arena;
	char **raw;
	long np = 1, i, nl = 0;
	PpLine *lines;
	int in_block = 0;
	const char *p;

	for (p = text; *p != '\0'; p++)
		if (*p == '\n')
			np++;
	raw = blcc_arena_alloc(a, (size_t)np * sizeof(char *));
	p = text;
	for (i = 0; i < np; i++) {
		const char *q = p;
		while (*q != '\0' && *q != '\n')
			q++;
		raw[i] = blcc_arena_strdup(a, p, (size_t)(q - p));
		p = *q != '\0' ? q + 1 : q;
	}
	lines = blcc_arena_alloc(a, (size_t)np * sizeof(PpLine));
	i = 0;
	while (i < np) {
		long start = i, k;
		char **segs;
		long ns = 0;
		char *flat, *buf;
		size_t fn, bp = 0, fp = 0;
		while (ends_bs(raw[i]) && i + 1 < np)
			i++;
		segs = blcc_arena_alloc(a, (size_t)(i - start + 1)
		    * sizeof(char *));
		for (k = start; k <= i; k++) {
			size_t l = strlen(raw[k]);
			if (ends_bs(raw[k]))
				l--;
			segs[ns++] = blcc_arena_strdup(a, raw[k], l);
		}
		flat = join_segs(c, segs, ns);
		fn = strlen(flat);
		buf = blcc_arena_alloc(a, fn + 1);
		while (fp < fn) {
			if (in_block) {
				long f = -1;
				size_t q;
				for (q = fp; q + 1 < fn; q++) {
					if (flat[q] == '*' && flat[q + 1] == '/') {
						f = (long)q;
						break;
					}
				}
				if (f < 0)
					fp = fn;
				else {
					in_block = 0;
					fp = (size_t)f + 2;
					buf[bp++] = ' ';
				}
				continue;
			}
			if (flat[fp] == '/' && fp + 1 < fn && flat[fp + 1] == '*') {
				in_block = 1;
				fp += 2;
				buf[bp++] = ' ';
				continue;
			}
			if (flat[fp] == '/' && fp + 1 < fn && flat[fp + 1] == '/')
				break;
			if (flat[fp] == '"' || flat[fp] == '\'') {
				int q = (unsigned char)flat[fp];
				size_t j = fp + 1, e;
				while (j < fn && (unsigned char)flat[j] != q) {
					if (flat[j] == '\\' && j + 1 < fn)
						j += 2;
					else
						j++;
				}
				e = j + 1 <= fn ? j + 1 : fn;
				while (fp < e)
					buf[bp++] = flat[fp++];
				continue;
			}
			buf[bp++] = flat[fp++];
		}
		buf[bp] = '\0';
		lines[nl].text = buf;
		lines[nl].origin = start + 1;
		nl++;
		i++;
	}
	*out = lines;
	*n_out = nl;
	return 0;
}

