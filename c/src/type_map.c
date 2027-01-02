/*
 * c/src/type_map.c — the layout TABLE registry and the §2.13 cycle
 * guard (M8 T5a, MC 13792; DESIGN-v2 §4.4). HY3 sweep (MC 13792 phase 2 / card 13843)
 * executed the split the type_layout.c reason line SCHEDULED: the
 * registry + guard left the walk to their own file (a reason line
 * schedules, never absolves). Ported surface: type_map.py:1135-1158
 * (§2.13 cycle guard, era _guard_layout/_release_layout — the
 * natural-pass arm needs the attr rails, unreachable without them; a
 * re-entry LOUDs exactly as the era guard does for every attr-free
 * walk) + the tag-keyed def registry the walk reads. §4.9: the
 * §4.9(b) pair only; storage is the caller's arena; the byte-copy
 * walk `tm_cp` is the ported helper (renamed with the split: tm_* is
 * the row's cross-TU prefix, the HY2 mechanical-rename idiom).
 */#include "blcc/types.h"

extern int strcmp(const char *a, const char *b);
extern size_t strlen(const char *s);

/* ---- the map: registry + the §2.13 cycle guard --------------------------- */

BlccTyMap *blcc_tm_init(BlccCtx *c)
{
	BlccTyMap *tm = blcc_arena_alloc(&c->arena, sizeof(BlccTyMap));

	if (tm == 0) {
		return 0; /* the §4.1 ICE already emitted + halted */
	}
	tm->c = c;
	tm->defs = 0;
	tm->guard = 0;
	return tm;
}

BlccTyDef *tm_find_def(BlccTyMap *tm, const char *tag)
{
	BlccTyDef *d;

	for (d = tm->defs; d != 0; d = d->next) {
		if (strcmp(d->tag, tag) == 0) {
			return d;
		}
	}
	return 0;
}

char *tm_cp(char *d, const char *s, size_t k)
{
	while (k-- > 0) {
		*d++ = *s++;
	}
	return d;
}

static const char *dup_tag(BlccTyMap *tm, const char *tag)
{
	size_t n = strlen(tag) + 1;
	char *s = blcc_arena_alloc(&tm->c->arena, n);

	if (s == 0) {
		return 0; /* the §4.1 ICE already emitted + halted */
	}
	tm_cp(s, tag, n);
	return s;
}

int blcc_tm_fwd(BlccTyMap *tm, const char *tag)
{
	BlccTyDef *d = tm_find_def(tm, tag);

	if (d != 0) {
		d->ms = 0;
		d->n = -1; /* the era registry None: forward-declaration only */
		return 0;
	}
	d = blcc_arena_alloc(&tm->c->arena, sizeof(BlccTyDef));
	if (d == 0) {
		return -1; /* §4.1 ICE already halted */
	}
	d->tag = dup_tag(tm, tag);
	d->ms = 0;
	d->n = -1;
	d->is_union = 0;
	d->packed = 0;
	d->next = tm->defs;
	tm->defs = d;
	return 0;
}

int blcc_tm_def(BlccTyMap *tm, const char *tag, int is_union,
                const BlccTyMember *ms, int n)
{
	BlccTyDef *d = tm_find_def(tm, tag);
	BlccTyMember *copy;

	if (d == 0) {
		d = blcc_arena_alloc(&tm->c->arena, sizeof(BlccTyDef));
		if (d == 0) {
			return -1;
		}
		d->tag = dup_tag(tm, tag);
		d->next = tm->defs;
		tm->defs = d;
	}
	d->packed = 0; /* set separately by blcc_tm_packed (tag attr) */
	d->is_union = is_union; /* law-posture: the registry keys on the
	    * TAG alone (the codegen self.structs shape); union-ness rides
	    * the VIEW node — the entry merely remembers its last def. */
	copy = blcc_arena_alloc(&tm->c->arena, sizeof(BlccTyMember) * (size_t)(n > 0 ? n : 1));
	if (copy == 0) {
		return -1;
	}
	tm_cp((char *)copy, (const char *)ms, sizeof(BlccTyMember) * (size_t)n);
	d->ms = copy;
	d->n = n; /* n == 0 with ms != 0 is the defined-EMPTY W-S shape */
	return 0;
}

/* T11-pre83: the tag's packed attr is carried on the registry entry so
 * the layout walk (which sees only the map) can apply the §1 row 9 law. */
void blcc_tm_packed(BlccTyMap *tm, const char *tag, int packed)
{
	BlccTyDef *d = tm_find_def(tm, tag);

	if (d != 0) {
		d->packed = packed != 0;
	}
}

/* ---- the §2.13 cycle guard (era _guard_layout/_release_layout) ---------- */

int tm_guard_enter(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at)
{
	BlccGuard *g;

	for (g = tm->guard; g != 0; g = g->next) {
		if (g->is_union == ty->is_union && strcmp(g->tag, ty->tag) == 0) {
			static const char pre_u[] = "union ", pre_s[] = "struct ";
			const char *pre = ty->is_union ? pre_u : pre_s;
			blcc_diag(tm->c, "sema", at->file, at->line, at->col,
			          ty->tag,
			          "circular layout dependency: '%s%s' is being "
			          "sized while its 'aligned' attribute argument "
			          "sizes it (\u00a72.13 cycle guard)", pre, ty->tag);
			return -1;
		}
	}
	g = blcc_arena_alloc(&tm->c->arena, sizeof(BlccGuard));
	if (g == 0) {
		return -1; /* §4.1 ICE already halted */
	}
	g->tag = ty->tag;
	g->is_union = ty->is_union;
	g->next = tm->guard;
	tm->guard = g;
	return 0;
}

void tm_guard_exit(BlccTyMap *tm)
{
	tm->guard = tm->guard->next; /* the era finally-discard: BOTH exits */
}
