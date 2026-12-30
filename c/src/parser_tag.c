/*
 * c/src/parser_tag.c — the tag-identity namespaces (M4 W-Q) + the packed-enum registry (M6h LEVER-2) + tag layout attrs (M42) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
const char *pm_mint_blk(BlccParser *p, const char *name, const Tok *t);
void blcc_tag_attr_add(BlccParser *p, const char *ident, const BlccAttr *a,
                       int n);

extern int strcmp(const char *a, const char *b);

const char *pm_tag_file_find(BlccParser *p, const char *name)
{
	int i;

	for (i = 0; i < p->n_file_tags; i++) {
		if (strcmp(p->file_tags[i].name, name) == 0) {
			return name;
		}
	}
	return 0;
}

void pm_tag_file_add(BlccParser *p, const char *name)
{
	if (pm_tag_file_find(p, name) != 0) {
		return;
	}
	p->file_tags = blcc_grow(p, p->file_tags, &p->cap_file_tags,
	    p->n_file_tags + 1, sizeof(p->file_tags[0]));
	if (p->file_tags == 0) {
		return;
	}
	p->file_tags[p->n_file_tags].name = name;
	p->n_file_tags++;
}

/* identity -> member wrappers (m_n -1 = registered INCOMPLETE, -2 = the
 * era dict-miss None). */
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n)
{
	int i;

	for (i = 0; i < p->n_tags; i++) {
		if (strcmp(p->tags[i].ident, ident) == 0) {
			*n = p->tags[i].m_n;
			return p->tags[i].m;
		}
	}
	*n = -2;
	return 0;
}

void blcc_tag_store(BlccParser *p, const char *ident, BlccNode **m, int m_n)
{
	p->lt_epoch++; /* T11-pre37: tag table is a light-type input */
	int i;

	for (i = 0; i < p->n_tags; i++) {
		if (strcmp(p->tags[i].ident, ident) == 0) {
			p->tags[i].m = m;
			p->tags[i].m_n = m_n;
			return;
		}
	}
	p->tags = blcc_grow(p, p->tags, &p->cap_tags, p->n_tags + 1,
	    sizeof(p->tags[0]));
	if (p->tags == 0) {
		return;
	}
	p->tags[p->n_tags].ident = ident;
	p->tags[p->n_tags].m = m;
	p->tags[p->n_tags].m_n = m_n;
	p->n_tags++;
}

static const char *tscope_get(BlccParser *p, const char *name)
{
	int i, j;

	for (i = p->n_tag_scopes - 1; i >= 1; i--) {
		BlccScope *sc = &p->tag_scopes[i];

		for (j = 0; j < sc->n; j++) {
			if (strcmp(sc->syms[j].name, name) == 0) {
				return (const char *)sc->syms[j].ty;
			}
		}
	}
	return 0;
}

static void tscope_put(BlccParser *p, const char *name, const char *ident)
{
	BlccScope *sc = &p->tag_scopes[p->n_tag_scopes - 1];
	int j;

	sc->syms = blcc_grow(p, sc->syms, &sc->cap, sc->n + 1,
	    sizeof(BlccSym));
	if (sc->syms == 0) {
		return;
	}
	for (j = 0; j < sc->n; j++) {
		if (strcmp(sc->syms[j].name, name) == 0) {
			sc->syms[j].ty = (BlccNode *)ident;
			return;
		}
	}
	sc->syms[sc->n].name = name;
	sc->syms[sc->n].ty = (BlccNode *)ident;
	sc->syms[sc->n].kind = 0;
	sc->n++;
}

/* era _tag_ref: resolve a tag NAME to its layout identity here. */
const char *blcc_tag_ref(BlccParser *p, const char *name, const Tok *t)
{
	int n;
	const char *ident = tscope_get(p, name);

	if (ident != 0) {
		return ident;
	}
	if (pm_tag_file_find(p, name) != 0 || blcc_tag_members(p, name, &n) != 0) {
		return name;      /* the visible file-scope tag */
	}
	if (p->n_tag_scopes == 1) {   /* file scope: identity == name */
		pm_tag_file_add(p, name);
		return name;
	}
	/* First mention in a block: a NEW block-scope tag (q09). */
	ident = pm_mint_blk(p, name, t);
	tscope_put(p, name, ident);
	blcc_tag_store(p, ident, 0, -1);
	return ident;
}

/* era _tag_define: complete the scope's forward / LOUD on same-scope
 * redefinition / mint a shadow. */
const char *blcc_tag_define(BlccParser *p, const char *name, const Tok *t)
{
	int n;
	const char *ident;

	if (p->n_tag_scopes == 1) {
		if (blcc_tag_members(p, name, &n) != 0 && n != -1) {
			blcc_sema_tok_m(p, t, "struct/union '", name,
			    "' is already defined");
			return 0;
		}
		pm_tag_file_add(p, name);
		return name;
	}
	ident = tscope_get(p, name);
	if (ident != 0) {
		if (blcc_tag_members(p, ident, &n) != 0 && n != -1) {
			blcc_sema_tok_m(p, t, "struct/union '", name,
			    "' is already defined");
			return 0;
		}
		return ident;
	}
	ident = pm_mint_blk(p, name, t);
	tscope_put(p, name, ident);
	return ident;
}

/* ---- packed-enum registry (M6h LEVER-2) --------------------------------- */

const char *blcc_packed_lookup(BlccParser *p, const char *tag)
{
	int i;

	for (i = 0; i < p->n_packed; i++) {
		if (strcmp(p->packed[i].tag, tag) == 0) {
			return p->packed[i].tyname;
		}
	}
	return 0;
}

void blcc_packed_store(BlccParser *p, const char *tag, const char *tyname)
{
	p->packed = blcc_grow(p, p->packed, &p->cap_packed, p->n_packed + 1,
	    sizeof(p->packed[0]));
	if (p->packed == 0) {
		return;
	}
	p->packed[p->n_packed].tag = tag;
	p->packed[p->n_packed].tyname = tyname;
	p->n_packed++;
}

/* ---- tag layout attrs (M42): entries carry the identity in .str -------- */

int blcc_tag_packed(BlccParser *p, const char *ident)
{
	int j;

	if (ident == 0) {
		return 0;
	}
	for (j = 0; j < p->tag_attrs.n; j++) {
		if (p->tag_attrs.a[j].str != 0
		    && strcmp(p->tag_attrs.a[j].str, ident) == 0
		    && strcmp(p->tag_attrs.a[j].nm, "packed") == 0) {
			return 1;
		}
	}
	return 0;
}

void blcc_tag_attr_add(BlccParser *p, const char *ident, const BlccAttr *a,
                       int n)
{
	int i;

	for (i = 0; i < n; i++) {
		BlccAttr *slot;

		if (strcmp(a[i].nm, "aligned") != 0
		    && strcmp(a[i].nm, "packed") != 0) {
			continue;
		}
		p->tag_attrs.a = blcc_grow(p, p->tag_attrs.a, &p->tag_attrs.cap,
		    p->tag_attrs.n + 1, sizeof(BlccAttr));
		if (p->tag_attrs.a == 0) {
			return;
		}
		slot = &p->tag_attrs.a[p->tag_attrs.n];
		slot->nm = a[i].nm;
		slot->arg = a[i].arg;
		slot->str = ident;
		p->tag_attrs.n++;
	}
}
