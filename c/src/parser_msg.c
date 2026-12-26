/*
 * c/src/parser_msg.c — the §8 raise faces + arena/text helpers + the anon/blk mint faces (era _sema/_parse_err + the identity-string mints; blcc_msg is the ONE sentence composer) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post);
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post);

extern size_t strlen(const char *s);
extern char *strncpy(char *d, const char *s, size_t n);

/* ---- §8 raise faces (era _sema / _parse_err: emit + propagate 0) -------- */

/* One sentence built from up to three parts (arena). */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c)
{
	size_t la = a ? strlen(a) : 0, lb = b ? strlen(b) : 0;
	size_t lc = c ? strlen(c) : 0;
	char *d = blcc_arena_alloc(&p->c->arena, la + lb + lc + 1);

	if (d == 0) {
		return 0;
	}
	if (la) {
		strncpy(d, a, la);
	}
	if (lb) {
		strncpy(d + la, b, lb);
	}
	if (lc) {
		strncpy(d + la + lb, c, lc);
	}
	d[la + lb + lc] = '\0';
	return d;
}

void blcc_perr(BlccParser *p, const Tok *t, const char *msg)
{
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text, "%s",
	    msg);
}

void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post)
{
	blcc_perr(p, t, blcc_msg(p, pre, nm, post));
}

/* era _sema: found defaults to the token text. */
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg)
{
	blcc_diag(p->c, "sema", p->path, t->line, t->col, t->text, "%s", msg);
}

void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post)
{
	blcc_sema_tok(p, t, blcc_msg(p, pre, nm, post));
}

/* The explicit-found arms (era _sema(pos, msg, found)): the found face
 * rides the member/param name or a fixed word. */
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg)
{
	blcc_diag(p->c, "sema", p->path, t->line, t->col, found, "%s", msg);
}

void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post)
{
	blcc_sema_f(p, t, found, blcc_msg(p, pre, nm, post));
}

/* ---- arena helpers ------------------------------------------------------ */

const char *blcc_astr(BlccParser *p, const char *s)
{
	size_t l = strlen(s);

	return blcc_arena_strdup(&p->c->arena, s, l);
}

const char *blcc_tokname(BlccParser *p, const Tok *t)
{
	char *d = blcc_arena_alloc(&p->c->arena, t->len + 1);

	if (d == 0) {
		return 0;
	}
	strncpy(d, t->text, t->len);
	d[t->len] = '\0';
	return d;
}

/* __attribute__ names match after underscore-strip (text.strip("_")). */
const char *blcc_strip_us(BlccParser *p, const char *text)
{
	size_t l = strlen(text), a = 0, b = l, i;
	char *d;

	while (a < l && text[a] == '_') {
		a++;
	}
	while (b > a && text[b - 1] == '_') {
		b--;
	}
	d = blcc_arena_alloc(&p->c->arena, b - a + 1);
	if (d == 0) {
		return 0;
	}
	for (i = a; i < b; i++) {
		d[i - a] = text[i];
	}
	d[b - a] = '\0';
	return d;
}

void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz)
{
	int newcap = *cap ? *cap : 8;
	char *np;
	const char *old = (const char *)ptr;
	size_t bytes, i;

	while (newcap < need) {
		newcap *= 2;
	}
	if (newcap == *cap) {
		return ptr;
	}
	np = blcc_arena_alloc(&p->c->arena, (size_t)newcap * esz);
	if (np == 0) {
		return 0;
	}
	if (ptr != 0 && *cap > 0) {
		/* raw byte copy: the arrays hold STRUCTS (pointer words
		 * contain NUL bytes — a strncpy would truncate; §4.9
		 * stays memcpy-free, the loop is the idiom). */
		bytes = (size_t)(*cap) * esz;
		for (i = 0; i < bytes; i++) {
			np[i] = old[i];
		}
	}
	*cap = newcap;
	return np;
}

/* ---- tag namespaces (M4 W-Q) -------------------------------------------- */

/* "%s#blk@%s:%d#%d" minted identity (block-scope shadow). */
const char *pm_mint_blk(BlccParser *p, const char *name, const Tok *t)
{
	const char *mid = "#blk@";
	char ln[24], cnt[24], *s;
	const char *tail;
	size_t k = 0;
	int i, j;

	/* long -> decimal by hand (no libc). */
	{
		long v = t->line;
		char tmp[20];
		int m = 0;

		i = 0;
		if (v < 0) {
			ln[i++] = '-';
			v = -v;
		}
		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		while (m > 0) {
			ln[i++] = tmp[--m];
		}
		ln[i] = '\0';
	}
	p->blk_tag_n++;
	{
		long v = p->blk_tag_n;
		char tmp[20];
		int m = 0;

		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		j = 0;
		while (m > 0) {
			cnt[j++] = tmp[--m];
		}
		cnt[j] = '\0';
	}
	s = blcc_msg(p, blcc_msg(p, blcc_msg(p, name, mid, p->path), ":",
	    ln), 0, 0);
	tail = blcc_msg(p, "#", cnt, 0);
	return blcc_msg(p, s, tail, 0);
}

/* Anon tag: "<anon@%s:%d#%d>" (T+7 uniqueness law). */
const char *blcc_mint_anon(BlccParser *p, const Tok *t)
{
	char ln[24];
	int i = 0, m = 0;
	char tmp[20];
	long v = t->line;
	const char *pre;

	if (v < 0) {
		ln[i++] = '-';
		v = -v;
	}
	while (1) {
		tmp[m++] = (char)('0' + v % 10);
		v /= 10;
		if (v == 0) {
			break;
		}
	}
	while (m > 0) {
		ln[i++] = tmp[--m];
	}
	ln[i] = '\0';
	p->anon_n++;
	{
		char cnt[24];
		long w = p->anon_n;
		int c = 0, q = 0;

		while (1) {
			tmp[q++] = (char)('0' + w % 10);
			w /= 10;
			if (w == 0) {
				break;
			}
		}
		while (q > 0) {
			cnt[c++] = tmp[--q];
		}
		cnt[c] = '\0';
		pre = blcc_msg(p, "<anon@", p->path, 0);
		pre = blcc_msg(p, pre, ":", 0);
		pre = blcc_msg(p, pre, ln, 0);
		pre = blcc_msg(p, pre, "#", 0);
		return blcc_msg(p, pre, cnt, ">");
	}
}
