/* link_layout.c — merged-by-flag-class layout + §4.7 symbol resolution
 * (DESIGN-v2 §4.7, §5.3). Blob first, then argv order; within a class,
 * (input order, in-object section order); merged addralign = max.
 * Output pages: text 0x401000, rodata next page, data next page. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "blcc/linker.h"

#define PAGE 0x1000ULL
#define LOAD_BASE 0x400000ULL

static unsigned long long align_up(unsigned long long v, unsigned long long a) {
	return a > 1 ? (v + a - 1) & ~(a - 1) : v;
}

static int bind_of(const BlccLinkSym *s) { return s->info >> 4; }   /* 0 local,1 global,2 weak */
static int type_of(const BlccLinkSym *s) { return s->info & 0xf; }  /* 0 notype,1 obj,2 func,3 sect,4 file */

/* A definition: shndx != 0 (UNDEF) and not COMMON (0xfff1). */
static int is_def(const BlccLinkSym *s) { return s->shndx != 0; } /* incl. COMMON */

unsigned long long blcc_sym_addr(BlccObj *o, const BlccLinkSym *s) {
if (s->shndx == 0xfff1) return s->placed; /* COMMON: allocated in data */
	if (s->shndx < o->n_secs) {
		BlccLinkSec *sec = &o->secs[s->shndx];
		if (sec->is_class >= 0)
			return sec->placed + s->value;
	}
	return s->value; /* SHN_ABS etc. */
}

/* Best definition of a non-local name, §4.7 laws 2-4. Returns 1 and
 * fills *out_o/*out_s, or 0 when undefined. Loud rc 3 on strong dup. */
static int find_def(BlccCtx *c, BlccObj *const *objs, int n,
		    const char *name, BlccObj **out_o, BlccLinkSym **out_s) {
	BlccObj *best_o = NULL;
	BlccLinkSym *best_s = NULL;
	int i, j;
	for (i = 0; i < n; i++) {
		BlccObj *o = objs[i];
		for (j = 0; j < o->n_syms; j++) {
			BlccLinkSym *s = &o->syms[j];
			if (!s->name || strcmp(s->name, name) != 0 ||
			    bind_of(s) == 0 || !is_def(s) || type_of(s) == 4)
				continue;
			if (best_s == NULL) {
				best_o = o; best_s = s; continue;
			}
			/* Strong beats weak; strong+strong is loud. */
			if (bind_of(s) == 1 && bind_of(best_s) == 1) {
				fprintf(stderr,
					"ld: %s: multiple definition of `%s'; "
					"first defined in %s\n",
					o->path, name, best_o->path);
				c->rc = 3;
				return -1;
			}
			if (bind_of(s) == 1 && bind_of(best_s) != 1) {
				best_o = o; best_s = s;
			}
			/* weak+weak: first wins (keep best). */
		}
	}
	if (!best_s) return 0;
	*out_o = best_o; *out_s = best_s;
	return 1;
}

static int name_referenced(BlccObj *const *objs, int n, const char *name) {
	int i, j;
	for (i = 0; i < n; i++) {
		BlccObj *o = objs[i];
		for (j = 0; j < o->n_rels; j++) {
			int si = o->rels[j].sym;
			if (si >= 0 && si < o->n_syms && o->syms[si].name &&
			    strcmp(o->syms[si].name, name) == 0)
				return 1;
		}
	}
	return 0;
}

int blcc_layout(BlccCtx *c, BlccObj *const *objs, int n, BlccObj *blob) {
	(void)blob;
	unsigned long long vbase[4], fbase[4], align[4] = {1, 1, 1, 1};
	int ci, i, j;
	BlccObj *bo, *bs;
	/* Reject alloc sections outside the four classes (e.g. .note). */
	for (i = 0; i < n; i++) {
		for (j = 0; j < objs[i]->n_secs; j++) {
			BlccLinkSec *s = &objs[i]->secs[j];
			if ((s->flags & 0x2) && s->is_class < 0) {
				fprintf(stderr,
					"ld: %s: unsupported alloc section '%s'\n",
					objs[i]->path, s->name ? s->name : "?");
				c->rc = 3;
				return 3;
			}
		}
	}
	/* Class bases: text page, then rodata/data one page apart. */
	vbase[0] = LOAD_BASE + PAGE;
	vbase[1] = LOAD_BASE + 2 * PAGE;
	vbase[2] = LOAD_BASE + 3 * PAGE;
	vbase[3] = LOAD_BASE + 3 * PAGE;
	fbase[0] = PAGE;
	fbase[1] = 2 * PAGE;
	fbase[2] = 3 * PAGE;
	fbase[3] = 3 * PAGE;
	for (ci = 0; ci < 3; ci++) {
		unsigned long long cur = vbase[ci];
		for (i = 0; i < n; i++) {
			for (j = 0; j < objs[i]->n_secs; j++) {
				BlccLinkSec *s = &objs[i]->secs[j];
				if (s->is_class != ci) continue;
				if (s->addralign > align[ci]) align[ci] = s->addralign;
				cur = align_up(cur, s->addralign > 1 ? s->addralign : 1);
				s->placed = cur;
				s->foff = cur - vbase[ci] + fbase[ci];
				cur += s->size;
			}
		}
	}
	/* BSS shares the data page, placed after all data sections. */
	{
		unsigned long long cur = vbase[2];
		for (i = 0; i < n; i++)
			for (j = 0; j < objs[i]->n_secs; j++) {
				BlccLinkSec *s = &objs[i]->secs[j];
				if (s->is_class != 3) continue;
				if (s->addralign > align[3]) align[3] = s->addralign;
				cur = align_up(cur, s->addralign > 1 ? s->addralign : 1);
				s->placed = cur;
				s->foff = cur - vbase[3] + fbase[3];
				cur += s->size;
			}
	}
	/* Allocate COMMON symbols into the data class, in input order. */
	{
		unsigned long long cur = 0;
		for (i = 0; i < n; i++)
			for (j = 0; j < objs[i]->n_syms; j++) {
				BlccLinkSym *s = &objs[i]->syms[j];
				if (s->shndx != 0xfff1) continue;
				cur = align_up(cur, s->value > 1 ? s->value : 1);
				s->placed = vbase[2] + cur;
				cur += s->size;
			}
	}
	/* Law 2: duplicate strong definitions, any input pair. */
	{
		int seen_i, seen_j;
		for (i = 0; i < n; i++)
			for (j = 0; j < objs[i]->n_syms; j++) {
				BlccLinkSym *s = &objs[i]->syms[j];
				if (!s->name || bind_of(s) != 1 || !is_def(s))
					continue;
				for (seen_i = 0; seen_i <= i; seen_i++)
					for (seen_j = 0; seen_j < objs[seen_i]->n_syms; seen_j++) {
						BlccLinkSym *t2 = &objs[seen_i]->syms[seen_j];
						if (!t2->name || strcmp(t2->name, s->name) != 0 ||
						    bind_of(t2) != 1 || !is_def(t2))
							continue;
						if (seen_i == i && seen_j >= j) continue;
						fprintf(stderr,
							"ld: %s: multiple definition of `%s'; "
							"first defined in %s\n",
							objs[i]->path, s->name,
							objs[seen_i]->path);
						c->rc = 3;
						return 3;
					}
			}
	}
	/* Strong-duplicate + undefined validation (laws 1-2). */
	for (i = 0; i < n; i++) {
		BlccObj *o = objs[i];
		for (j = 0; j < o->n_syms; j++) {
			BlccLinkSym *s = &o->syms[j];
			if (!s->name || bind_of(s) == 0 || type_of(s) == 4 ||
			    is_def(s))
				continue;
			/* undefined non-local: must resolve somewhere. */
			bo = NULL; bs = NULL;
			if (find_def(c, objs, n, s->name, &bo, &bs) < 0)
				return 3;
			if (bo == NULL && bind_of(s) == 1 &&
			    name_referenced(objs, n, s->name)) {
				fprintf(stderr,
					"ld: %s: undefined reference to `%s'\n",
					o->path, s->name);
				c->rc = 3;
				return 3;
			}
		}
	}
	/* Entry must be _start. */
	if (find_def(c, objs, n, "_start", &bo, &bs) != 1) {
		fprintf(stderr, "ld: undefined reference to `_start'\n");
		c->rc = 3;
		return 3;
	}
	(void)align;
	return 0;
}

unsigned long long blcc_resolve_global(BlccCtx *c, BlccObj *const *objs,
				       int n, BlccObj *o, int sym_idx,
				       int *err) {
	BlccLinkSym *s;
	BlccObj *bo, *bs;
	if (err) *err = 0;
	if (sym_idx < 0 || sym_idx >= o->n_syms) {
		if (err) *err = 1;
		return 0;
	}
	s = &o->syms[sym_idx];
	if (bind_of(s) == 0) return blcc_sym_addr(o, s);
	if (is_def(s)) {
		/* Resolve to the §4.7 winner (strong over weak, first weak). */
		if (find_def(c, objs, n, s->name, &bo, &bs) == 1)
			return blcc_sym_addr(bo, bs);
		return blcc_sym_addr(o, s);
	}
	/* Undefined: defined elsewhere, else weak-undef -> 0. */
	if (find_def(c, objs, n, s->name, &bo, &bs) == 1)
		return blcc_sym_addr(bo, bs);
	return 0;
}

int blcc_link(BlccCtx *c, BlccObj *const *objs, int n_objs,
	      BlccObj *blob_obj, const char *out_path) {
	/* objs[0] must be blob_obj when blob_obj is non-NULL; layout,
	 * reloc application and writing run in that order. */
	(void)blob_obj;
	if (n_objs < 1) {
		fprintf(stderr, "ld: no input files\n");
		c->rc = 3;
		return 3;
	}
	if (blcc_layout(c, objs, n_objs, blob_obj) != 0)
		return 3;
	if (blcc_apply_relocs(c, objs, n_objs) != 0)
		return 3;
	return blcc_write_exe(c, objs, n_objs, out_path);
}
