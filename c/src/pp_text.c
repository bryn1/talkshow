/*
 * c/src/pp_text.c — pass-0/pass-1 + PREPROC row text ops (the era
 * pp_text.py charclasses, the arena string/vector mechanics, the item
 * vec helpers shared with the expansion row, and the leaf
 * escape/decode/canon_attr laws; M8 T4, MC 13792). Post-sweep face
 * (MC 13792 phase-2 hygiene sweep / card 13840 — the tokenizer/
 * serializer split this file's header SCHEDULED, now executed,
 * DESIGN-v2 §3 PREPROC row names all files): the tokenizer + logical
 * lines live in pp_tok.c, the -E serializer + CLI operand merger in
 * pp_emit.c. Byte model (disclosed non-port, evidence law): the era
 * decodes bytes utf-8-else-latin-1 and its str charclasses are
 * codepoint-based; the C port scans BYTES. ASCII and latin-1-embedded
 * corpora answer identically; a UTF-8 multi-byte run whose
 * continuation bytes fall in 0x80..0xA9 answers differently in the
 * name/UCN classes — no corpus input (M1 matrix + samples) uses one.
 * §4.9 C-subset laws hold (no libc include; strlen/strcmp are the
 * usable library; arena-only).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s); /* §4.9(b) usable library */
extern int strcmp(const char *a, const char *b);
/* ---- byte predicates (the era charclasses, byte model) ---- */

int pp_in_set(const char *set, int b)
{
	while (*set) {
		if ((unsigned char)*set++ == (unsigned char)b)
			return 1;
	}
	return 0;
}

/* Python str.strip()/\s whitespace (ASCII half; unicode half = the
 * disclosed byte-model non-port above). */
const char WS_SET[] = " \t\n\v\f\r\034\035\036\037";

int pp_is_ws(const char *t)
{
	while (*t) {
		if (!pp_in_set(WS_SET, (unsigned char)*t++))
			return 0;
	}
	return 1;
}

int pp_ident_cont(int b) /* the expander is_id continuation class */
{
	return (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z')
		|| (b >= '0' && b <= '9') || b == '_';
}

int pp_ident_start(int b)
{
	return (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') || b == '_';
}

int pp_is_id(const char *t) /* _NAME_RE / is_id fullmatch */
{
	long i;
	if (!pp_ident_start((unsigned char)t[0]))
		return 0;
	for (i = 1; t[i] != '\0'; i++) {
		if (!pp_ident_cont((unsigned char)t[i]))
			return 0;
	}
	return 1;
}

int pp_is_digits(const char *s) /* str.isdigit() (ASCII, byte model) */
{
	if (s[0] == '\0')
		return 0;
	while (*s) {
		if (*s < '0' || *s > '9')
			return 0;
		s++;
	}
	return 1;
}

/* ---- arena string + vector mechanics (the one allocation law) ---- */

const char *pp_scat(BlccCtx *c, const char *a, const char *b)
{
	size_t la = strlen(a), lb = strlen(b);
	char *r = blcc_arena_alloc(&c->arena, la + lb + 1);
	size_t i;
	for (i = 0; i < la; i++)
		r[i] = a[i];
	for (i = 0; i < lb; i++)
		r[la + i] = b[i];
	r[la + lb] = '\0';
	return r;
}

char *pp_ltoa(BlccCtx *c, long v)
{
	unsigned long u = (unsigned long)v;
	char buf[24];
	long nd = 0;
	int neg = 0;
	size_t n;
	char *out;
	long i;
	if (v < 0) {
		neg = 1;
		u = 0UL - u;
	}
	buf[nd++] = (char)('0' + (u % 10UL));
	while (u >= 10UL) {
		u /= 10UL;
		buf[nd++] = (char)('0' + (u % 10UL));
	}
	n = (size_t)nd + (size_t)neg + 1;
	out = blcc_arena_alloc(&c->arena, n);
	i = 0;
	if (neg)
		out[i++] = '-';
	while (nd > 0)
		out[i++] = buf[--nd];          /* buf holds the digits
		                                * reversed */
	out[i] = '\0';
	return out;
}

/* Arena-top extension law (lexer tok_push precedent, T11-pre37):
 * the arena is bump-only, so a copy-doubling growth abandons the
 * superseded array (~1x final cap per vec). Extend in place when
 * the array sits at the arena top; otherwise grow x4 (superseded
 * waste <= cap/3). */
static int arena_top_extend(BlccCtx *c, const void *v, long cap,
			    long ncap, size_t esz)
{
	if (v == 0 || (char *)v + (size_t)cap * esz != (char *)c->arena.cur)
		return 0;
	if ((long)(ncap - cap) * (long)esz > (long)(c->arena.end - c->arena.cur))
		return 0;
	c->arena.cur += (long)(ncap - cap) * (long)esz;
	return 1;
}

static void grow_tv(BlccCtx *c, PpTokVec *a)
{
	long ncap = a->cap ? a->cap * 4 : 8;
	long i;
	if (arena_top_extend(c, a->v, a->cap, ncap, sizeof(const char *))) {
		a->cap = ncap;
		return;
	}
	{
		const char **nv = blcc_arena_alloc(&c->arena,
		    (size_t)ncap * sizeof(const char *));
		for (i = 0; i < a->n; i++)
			nv[i] = a->v[i];
		a->v = nv;
		a->cap = ncap;
	}
}

void pp_tv_push(BlccCtx *c, PpTokVec *a, const char *s)
{
	if (a->n == a->cap)
		grow_tv(c, a);
	a->v[a->n] = s;
	a->n++;
}

void pp_tv_take(BlccCtx *c, PpTokVec *a, const char **v, long n)
{
	long i;
	while (a->cap < a->n + n)
		grow_tv(c, a);
	for (i = 0; i < n; i++)
		a->v[a->n + i] = v[i];
	a->n += n;
}

void pp_iv_push(BlccCtx *c, PpItVec *a, const char *tok,
                const char **ex, long nex)
{
	if (a->n == a->cap) {
		long ncap = a->cap ? a->cap * 4 : 8;
		long i;
		if (arena_top_extend(c, a->v, a->cap, ncap, sizeof(PpItem))) {
			a->cap = ncap;
		} else {
			PpItem *nv = blcc_arena_alloc(&c->arena,
			    (size_t)ncap * sizeof(PpItem));
			for (i = 0; i < a->n; i++) {
				nv[i].tok = a->v[i].tok;
				nv[i].ex = a->v[i].ex;
				nv[i].nex = a->v[i].nex;
			}
			a->v = nv;
			a->cap = ncap;
		}
	}
	a->v[a->n].tok = tok;
	a->v[a->n].ex = ex;
	a->v[a->n].nex = nex;
	a->n++;
}

char *pp_text_of(BlccCtx *c, const char **v, long i, long n) /* "".join */
{
	size_t total = 1, p = 0;
	long k;
	char *out;
	for (k = i; k < n; k++)
		total += strlen(v[k]);
	out = blcc_arena_alloc(&c->arena, total);
	for (k = i; k < n; k++) {
		size_t l = strlen(v[k]), j;
		for (j = 0; j < l; j++)
			out[p++] = v[k][j];
	}
	out[p] = '\0';
	return out;
}

char *pp_sp_of(BlccCtx *c, const char **v, long i, long n) /* " ".join */
{
	size_t total = 1, p = 0;
	long k;
	char *out;
	for (k = i; k < n; k++)
		total += strlen(v[k]) + 1;
	out = blcc_arena_alloc(&c->arena, total);
	for (k = i; k < n; k++) {
		size_t l = strlen(v[k]), j;
		if (k > i)
			out[p++] = ' ';
		for (j = 0; j < l; j++)
			out[p++] = v[k][j];
	}
	out[p] = '\0';
	return out;
}

long pp_skip_ws(const char **v, long n, long i)
{
	while (i < n && pp_is_ws(v[i]))
		i++;
	return i;
}

/* ---- item vec helpers (the expansion row's vec mechanics, moved HERE by the MC 13792 phase-2 hygiene sweep / card 13840: the row's arena vec ops live in ONE file, beside pp_iv_push) ---- */


void pp_iv_extend(BlccCtx *c, PpItVec *dst, PpItVec *src)
{
	long i;
	for (i = 0; i < src->n; i++)
		pp_iv_push(c, dst, src->v[i].tok, src->v[i].ex,
		    src->v[i].nex);
}

void pp_iv_copy(PpItVec *dst, PpItVec *src) /* member-wise (no =) */
{
	dst->v = src->v;
	dst->n = src->n;
	dst->cap = src->cap;
}

void pp_iv_trim_ends(PpItVec *a)
{
	while (a->n > 0 && pp_is_ws(a->v[0].tok)) {
		long i;
		for (i = 0; i + 1 < a->n; i++) {
			a->v[i].tok = a->v[i + 1].tok;
			a->v[i].ex = a->v[i + 1].ex;
			a->v[i].nex = a->v[i + 1].nex;
		}
		a->n--;
	}
	while (a->n > 0 && pp_is_ws(a->v[a->n - 1].tok))
		a->n--;
}

/* ---- string helpers (escape/decode laws) ---- */

char *pp_escape_string(BlccCtx *c, const char *s)
{
	size_t l = strlen(s), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l * 2 + 3);
	size_t i;
	out[p++] = '"';
	for (i = 0; i < l; i++) {
		if (s[i] == '\\' || s[i] == '"')
			out[p++] = '\\';
		out[p++] = s[i];
	}
	out[p++] = '"';
	out[p] = '\0';
	return out;
}

char *pp_decode_string_raw(BlccCtx *c, const char *tok)
{
	size_t l = strlen(tok), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l * 2 + 1);
	size_t i;
	for (i = 0; i < l; i++) {
		if (tok[i] == '"' || tok[i] == '\\')
			out[p++] = '\\';
		out[p++] = tok[i];
	}
	out[p] = '\0';
	return out;
}

char *pp_decode_string(BlccCtx *c, const char *tok) /* only \" \\ \n \t
 * decode (era pragma re-emission law); \\x stays */
{
	size_t l = strlen(tok), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l + 1);
	size_t b = 0, e = l;
	if (l >= 2 && tok[0] == '"' && tok[l - 1] == '"') {
		b = 1;
		e = l - 1;
	}
	while (b < e) {
		if (tok[b] == '\\' && b + 1 < e) {
			char nx = tok[b + 1];
			if (nx == 'n')
				out[p++] = '\n';
			else if (nx == 't')
				out[p++] = '\t';
			else if (nx == '\\' || nx == '"')
				out[p++] = nx;
			else {
				out[p++] = '\\';
				out[p++] = nx;
			}
			b += 2;
			continue;
		}
		out[p++] = tok[b++];
	}
	out[p] = '\0';
	return out;
}

const char *pp_canon_attr(BlccCtx *c, const char *name)
{
	size_t l = strlen(name);
	while (l > 2 && name[0] == '_' && name[l - 1] == '_') {
		name += 1;
		l -= 2;
	}
	return blcc_arena_strdup(&c->arena, name, l);
}
