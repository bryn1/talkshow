/*
 * reason: registry + cycle guard + the layout walk are ONE concern (the
 * walk carries the guard on the registry); >400 because every law line
 * keeps its era citation comment (coding-discipline LADDER). SPLIT
 * SCHEDULED with the wave that lands the DEFERRED §1 row 9 attr rails
 * onto this walk (packed/aligned raise arms; the DEFERRED list is in
 * .tmp/T5a-evidence.md, MC 13792 T5 follow-up card): the registry +
 * guard leave to their own file then (a reason line schedules, never
 * absolves).
 * c/src/type_layout.c — the struct/union layout walk and the layout
 * table (DESIGN-v2 §4.4; M8 T5a, MC 13792). Ported surface:
 * type_map.py:1344-1534 (_struct_layout + impl: the P2-2 natural law,
 * the §2.8 union arm, the §1 row 13 FAM arm with its promoted anon
 * names, the T+7 anon promotion), :1222-1229 _malign (packed and the
 * aligned-raise arms are the DEFERRED §1 row 9 machinery — the
 * natural arm is exactly `blcc_ty_align(m.ty)`), :1271-1303 the
 * alignof struct arm, :1536-1555 _bf_unit (§1 row 12), and the §2.13
 * cycle guard :1135-1158 (the natural-pass arm needs the attr rails,
 * unreachable without them; a re-entry LOUDs exactly as the era
 * guard does for every attr-free walk). Row INSERTION ORDER is law:
 * offs/bits/slots are vectors appended in the era dict/slot order —
 * the differential pins the sequence, not just the set.
 * §4.9: the §4.9(b) pair only (below); storage is the caller's arena;
 * no libc copy calls — the byte-copy walk `cp` is the ported helper.
 */
#include "blcc/types.h"

extern int strcmp(const char *a, const char *b);
extern size_t strlen(const char *s);
extern void sh_exit(long code); /* §4.8 halt seam (arena.c idiom) */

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

static BlccTyDef *find_def(BlccTyMap *tm, const char *tag)
{
	BlccTyDef *d;

	for (d = tm->defs; d != 0; d = d->next) {
		if (strcmp(d->tag, tag) == 0) {
			return d;
		}
	}
	return 0;
}

static char *cp(char *d, const char *s, size_t k)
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
	cp(s, tag, n);
	return s;
}

int blcc_tm_fwd(BlccTyMap *tm, const char *tag)
{
	BlccTyDef *d = find_def(tm, tag);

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
	d->next = tm->defs;
	tm->defs = d;
	return 0;
}

int blcc_tm_def(BlccTyMap *tm, const char *tag, int is_union,
                const BlccTyMember *ms, int n)
{
	BlccTyDef *d = find_def(tm, tag);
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
	d->is_union = is_union; /* law-posture: the registry keys on the
	    * TAG alone (the codegen self.structs shape); union-ness rides
	    * the VIEW node — the entry merely remembers its last def. */
	copy = blcc_arena_alloc(&tm->c->arena, sizeof(BlccTyMember) * (size_t)(n > 0 ? n : 1));
	if (copy == 0) {
		return -1;
	}
	cp((char *)copy, (const char *)ms, sizeof(BlccTyMember) * (size_t)n);
	d->ms = copy;
	d->n = n; /* n == 0 with ms != 0 is the defined-EMPTY W-S shape */
	return 0;
}

/* ---- the §2.13 cycle guard (era _guard_layout/_release_layout) ---------- */

static int guard_enter(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at)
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

static void guard_exit(BlccTyMap *tm)
{
	tm->guard = tm->guard->next; /* the era finally-discard: BOTH exits */
}

/* ---- the ordered result vectors (arena copy-doubling, argv.c law) ------- */

static int push(BlccCtx *c, char **v, int *n, int *cap, const void *item,
                size_t esz)
{
	if (*n == *cap) {
		int nc = (*cap != 0) ? *cap * 2 : 8;
		char *nv = blcc_arena_alloc(&c->arena, esz * (size_t)nc);

		if (nv == 0) {
			return -1; /* §4.1 ICE already halted */
		}
		if (*cap != 0) {
			cp(nv, *v, esz * (size_t)*n);
		}
		*v = nv;
		*cap = nc;
	}
	cp(*v + esz * (size_t)(*n), (const char *)item, esz);
	(*n)++;
	return 0;
}

typedef struct BlccOut {
	BlccTyOff *offs; int n_offs, c_offs;
	BlccTyBit *bits; int n_bits, c_bits;
	BlccTySlot *slots; int n_slots, c_slots;
} BlccOut;

/* offs/bits are the era DICTS: a name hit OVERWRITES the value in
 * place — the insertion position is law (the differential pins the row
 * order; an anon-nested name shadowed by a later member keeps its
 * FIRST slot with the LAST value). slots is a list: append always. */
static int offs_put(BlccCtx *c, BlccOut *o, const char *name, long off)
{
	int i;

	for (i = 0; i < o->n_offs; i++) {
		if (strcmp(o->offs[i].name, name) == 0) {
			o->offs[i].off = off;
			return 0;
		}
	}
	{
		BlccTyOff e;

		e.name = name;
		e.off = off;
		return push(c, (char **)&o->offs, &o->n_offs, &o->c_offs, &e,
		            sizeof(BlccTyOff));
	}
}

static int bits_put(BlccCtx *c, BlccOut *o, const BlccTyBit *b)
{
	int i;

	for (i = 0; i < o->n_bits; i++) {
		if (strcmp(o->bits[i].name, b->name) == 0) {
			o->bits[i] = *b; /* §4.9 field-wise: */
			o->bits[i].unit_byte = b->unit_byte;
			o->bits[i].bit = b->bit;
			o->bits[i].width = b->width;
			o->bits[i].unit_name = b->unit_name;
			o->bits[i].name = b->name;
			return 0;
		}
	}
	return push(c, (char **)&o->bits, &o->n_bits, &o->c_bits, b,
	            sizeof(BlccTyBit));
}

static int slots_push(BlccCtx *c, BlccOut *o, const BlccTySlot *s)
{
	return push(c, (char **)&o->slots, &o->n_slots, &o->c_slots, s,
	            sizeof(BlccTySlot));
}

/* ---- the layout laws ------------------------------------------------------ */

static long roundup(long a, long b)
{
	return (a + b - 1) / b * b;
}

/* type_map.py:1536-1555 _bf_unit (§1 row 12, the UNPACKED arm): the
 * DECLARED type IS the allocation unit; *uname answers its spelling. */
static long bf_unit(BlccTyMap *tm, const BlccTyMember *m, const BlccTy *at,
                    const char **uname)
{
	const BlccTy *t = m->ty;

	*uname = 0;
	if (t->kind == BLCC_TY_BUILTIN && t->bid != BLCC_B_VOID &&
	    t->bid != BLCC_B_FLOAT && t->bid != BLCC_B_DOUBLE) {
		*uname = blcc_ty_builtin_name(t->bid);
		return blcc_ty_builtin_size(t->bid);
	}
	blcc_diag(tm->c, "sema", at->file, at->line, at->col, "bitfield",
	          "bitfield unit is not a scalar integer type "
	          "(\u00a71 row 12)");
	return -1;
}

static BlccTyLayout *layout_here(BlccTyMap *tm, const BlccTy *ty,
                                 const BlccTy *at, int *rc);

/* Promote a nested anonymous member's flat names (era offs/bits merge):
 * struct arms shift by `base`, the union arm rides offset 0 (base 0). */
static int promote(BlccCtx *c, BlccOut *o, const BlccTyLayout *in, long base)
{
	int i;

	for (i = 0; i < in->n_offs; i++) {
		if (offs_put(c, o, in->offs[i].name, in->offs[i].off + base) != 0) {
			return -1;
		}
	}
	for (i = 0; i < in->n_bits; i++) {
		BlccTyBit b;

		b.name = in->bits[i].name; /* field-wise (§4.9: no struct
		    * value copies); the promoted unit byte shifts with base */
		b.unit_byte = in->bits[i].unit_byte + base;
		b.bit = in->bits[i].bit;
		b.width = in->bits[i].width;
		b.unit_name = in->bits[i].unit_name;
		if (bits_put(c, o, &b) != 0) {
			return -1;
		}
	}
	return 0;
}

static long struct_align_walk(BlccTyMap *tm, const BlccTy *ty,
                              const BlccTy *at)
{
	BlccCtx *c = tm->c;
	const BlccTyDef *d = find_def(tm, ty->tag);
	long a = 1, i, u, ma;

	if (d == 0 || d->n < 0) {
		/* M4 W-S: the DEFINED/INCOMPLETE law keys on the None arm —
		 * the DEFINED EMPTY row (n == 0) answers align 1, never LOUDs. */
		blcc_diag(c, "sema", at->file, at->line, at->col, ty->tag,
		          "undefined struct '%s' \u2014 only fully defined "
		          "structs are in the subset (\u00a74)", ty->tag);
		return -1;
	}
	for (i = 0; i < d->n; i++) {
		const BlccTyMember *m = &d->ms[i];
		const char *uname;

		if (m->width >= 0) {
			u = bf_unit(tm, m, at, &uname);
			if (u < 0) {
				return -1;
			}
			if (m->width == 0 || m->name == 0) {
				continue; /* padding / anon: contributes nothing */
			}
			a = (u > a) ? u : a; /* _malign natural arm (r=0, unpacked) */
			continue;
		}
		ma = blcc_ty_align(tm, m->ty, at);
		if (ma < 0) {
			return -1;
		}
		a = (ma > a) ? ma : a;
	}
	return a;
}

long blcc_ty_struct_align(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at)
{
	long a;

	if (guard_enter(tm, ty, at ? at : ty) != 0) {
		return -1;
	}
	a = struct_align_walk(tm, ty, at ? at : ty);
	guard_exit(tm);
	return a;
}

/* The era _struct_layout_impl, unpacked + attr-free arms only (the
 * DEFERRED §1 row 9 rails would enter at the `_mem_raise`/packed reads;
 * every one answers its natural value here: packed=False, raise=None). */
static int layout_walk(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at,
                       BlccOut *o, long *total)
{
	BlccCtx *c = tm->c;
	const BlccTyDef *d = find_def(tm, ty->tag);
	long bit = 0, align = 1, i, msz, mal, off;

	if (d == 0 || d->n < 0) {
		blcc_diag(c, "sema", at->file, at->line, at->col, ty->tag,
		          "undefined struct '%s' \u2014 only fully defined "
		          "structs are in the subset (\u00a74)", ty->tag);
		return -1;
	}
	if (ty->is_union) {
		long tot = 0;

		for (i = 0; i < d->n; i++) {
			const BlccTyMember *m = &d->ms[i];
			BlccTySlot sl;
			const char *uname;

			sl.name = m->name;
			sl.off = 0;
			sl.bytes = 0;
			sl.is_fam = 0;
			if (m->width >= 0) {
				long u = bf_unit(tm, m, at, &uname);
				long w8;

				if (u < 0) {
					return -1;
				}
				if (m->width == 0) {
					continue; /* era: union padding contributes NOTHING */
				}
				sl.is_bit = 1;
				sl.bit.name = m->name;
				sl.bit.unit_byte = 0;
				sl.bit.bit = 0;
				sl.bit.width = (int)m->width;
				sl.bit.unit_name = uname;
				if (m->name != 0) {
					BlccTyBit b;

					b.name = sl.bit.name;
					b.unit_byte = sl.bit.unit_byte;
					b.bit = sl.bit.bit;
					b.width = sl.bit.width;
					b.unit_name = sl.bit.unit_name;
					align = (u > align) ? u : align;
					if (bits_put(c, o, &b) != 0) {
						return -1;
					}
				}
				if (slots_push(c, o, &sl) != 0) {
					return -1;
				}
				w8 = (m->width + 7) / 8;
				tot = (w8 > tot) ? w8 : tot;
				continue;
			}
			msz = blcc_ty_size(tm, m->ty, at); /* the §1 row 13 FAM arm
			                                   * LOUDs through here */
			if (msz < 0) {
				return -1;
			}
			mal = blcc_ty_align(tm, m->ty, at);
			if (mal < 0) {
				return -1;
			}
			if (m->name == 0) {
				int rc = 0;
				BlccTyLayout *in = layout_here(tm, m->ty, at, &rc);

				if (in == 0) {
					return -1;
				}
				if (promote(c, o, in, 0) != 0) {
					return -1;
				}
			} else if (offs_put(c, o, m->name, 0) != 0) {
				return -1;
			}
			sl.bytes = msz;
			sl.is_bit = 0;
			if (slots_push(c, o, &sl) != 0) {
				return -1;
			}
			tot = (msz > tot) ? msz : tot;
			align = (mal > align) ? mal : align;
		}
		*total = roundup(tot, align);
		return 0;
	}
	for (i = 0; i < d->n; i++) {
		const BlccTyMember *m = &d->ms[i];
		BlccTySlot sl;
		const char *uname;

		sl.name = m->name;
		sl.bytes = 0;
		sl.is_fam = 0;
		if (m->width >= 0) {
			long u = bf_unit(tm, m, at, &uname);
			long ub, base, w = m->width;

			if (u < 0) {
				return -1;
			}
			ub = u * 8;
			if (w == 0) { /* named-zero padding: pad to the next unit */
				if (bit % ub) {
					bit = (bit / ub + 1) * ub;
				}
				continue;
			}
			base = (bit / ub) * ub;
			if (bit + w > base + ub) {
				bit = base + ub; /* FIX-G1: the field RIDES the next
				                  * unit — the descriptor re-bases too */
				base = bit;
			}
			sl.is_bit = 1;
			sl.off = base / 8;
			sl.bit.name = m->name;
			sl.bit.unit_byte = base / 8;
			sl.bit.bit = (int)(bit - base);
			sl.bit.width = (int)w;
			sl.bit.unit_name = uname;
			if (m->name != 0) {
				BlccTyBit b;

				b.name = sl.bit.name;
				b.unit_byte = sl.bit.unit_byte;
				b.bit = sl.bit.bit;
				b.width = sl.bit.width;
				b.unit_name = sl.bit.unit_name;
				align = (u > align) ? u : align; /* _malign natural arm */
				if (bits_put(c, o, &b) != 0) {
					return -1;
				}
			}
			if (slots_push(c, o, &sl) != 0) {
				return -1;
			}
			bit += w;
			continue;
		}
		if (m->ty->kind == BLCC_TY_ARRAY && m->ty->arrkind == BLCC_ARR_FAM) {
			/* §1 row 13 (M46): the header ends HERE — the member
			 * contributes 0 bytes but its element alignment joins. */
			mal = blcc_ty_align(tm, m->ty, at);
			if (mal < 0) {
				return -1;
			}
			align = (mal > align) ? mal : align;
			off = roundup((bit + 7) / 8, mal);
			if (m->name == 0) {
				blcc_diag(c, "sema", at->file, at->line, at->col,
				          "flexible array",
				          "flexible array member needs a name "
				          "(\u00a71 row 13)");
				return -1;
			}
			if (offs_put(c, o, m->name, off) != 0) {
				return -1;
			}
			sl.off = off;
			sl.is_bit = 0;
			sl.is_fam = 1;
			if (slots_push(c, o, &sl) != 0) {
				return -1;
			}
			continue;
		}
		msz = blcc_ty_size(tm, m->ty, at);
		if (msz < 0) {
			return -1;
		}
		mal = blcc_ty_align(tm, m->ty, at); /* _malign natural arm */
		if (mal < 0) {
			return -1;
		}
		align = (mal > align) ? mal : align;
		off = roundup((bit + 7) / 8, mal);
		if (m->name == 0) {
			int rc = 0;
			BlccTyLayout *in = layout_here(tm, m->ty, at, &rc);

			if (in == 0) {
				return -1;
			}
			if (promote(c, o, in, off) != 0) {
				return -1;
			}
		} else if (offs_put(c, o, m->name, off) != 0) {
			return -1;
		}
		sl.bytes = msz;
		sl.off = off;
		sl.is_bit = 0;
		if (slots_push(c, o, &sl) != 0) {
			return -1;
		}
		bit = (off + msz) * 8;
	}
	*total = roundup((bit + 7) / 8, align);
	return 0;
}

/* The era _struct_layout entry: guard-wrapped (re-entry through a
 * BY-VALUE self member LOUDs naming the tag — the m03 class; the walk's
 * error exits release the guard exactly as the era finally does). */
static BlccTyLayout *layout_here(BlccTyMap *tm, const BlccTy *ty,
                                 const BlccTy *at, int *rc)
{
	BlccCtx *c = tm->c;
	BlccTyLayout *out = blcc_arena_alloc(&c->arena, sizeof(BlccTyLayout));
	BlccOut o;

	*rc = -1;
	if (out == 0) {
		return 0; /* §4.1 ICE already halted */
	}
	if (ty->kind != BLCC_TY_STRUCT) {
		/* Invalid harness input: the era walk AttributeError-icecrashes
		 * here (a non-struct anonymous byte member — no parser ever
		 * builds one). The port's ICE sentinel: §8 ICE line + halt,
		 * never a silent answer (§4.1 posture). */
		blcc_diag(c, "layout", ty->file, ty->line, ty->col, "type",
		          "internal compiler error, non-struct layout query");
		sh_exit(2);
		return 0;
	}
	if (guard_enter(tm, ty, at) != 0) {
		return 0;
	}
	o.offs = 0; o.n_offs = 0; o.c_offs = 0;
	o.bits = 0; o.n_bits = 0; o.c_bits = 0;
	o.slots = 0; o.n_slots = 0; o.c_slots = 0;
	if (layout_walk(tm, ty, at, &o, &out->total) != 0) {
		guard_exit(tm);
		return 0;
	}
	guard_exit(tm);
	out->offs = o.offs; out->n_offs = o.n_offs;
	out->bits = o.bits; out->n_bits = o.n_bits;
	out->slots = o.slots; out->n_slots = o.n_slots;
	*rc = 0;
	return out;
}

int blcc_ty_layout(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at,
                   BlccTyLayout *out)
{
	int rc = -1;
	BlccTyLayout *r = layout_here(tm, ty, at ? at : ty, &rc);

	if (r == 0) {
		return -1;
	}
	out->total = r->total; /* field-wise copy (§4.9: no struct value
	    * assignment anywhere in c/) */
	out->slots = r->slots;
	out->n_slots = r->n_slots;
	out->offs = r->offs;
	out->n_offs = r->n_offs;
	out->bits = r->bits;
	out->n_bits = r->n_bits;
	return 0;
}
