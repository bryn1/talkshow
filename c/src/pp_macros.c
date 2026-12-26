/*
 * c/src/pp_macros.c — the PREPROC row's macro state: the arena hash
 * map (era dict replace/delete order semantics) + macro construction
 * + the hidden-name-set (blue-paint) membership + union laws (era
 * frozenset helpers; M8 T4, MC 13792; split byte-faithful from
 * pp_expand.c by the MC 13792 phase-2 hygiene sweep / card 13840,
 * DESIGN-v2 §3). Pure state: no cursor, no IO.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

extern size_t strlen(const char *s);
/* ---- the defs map ---- */

static unsigned long hash_name(const char *s)
{
	unsigned long h = 1469598103934665603UL;  /* FNV-1a, LP64 */
	while (*s) {
		h ^= (unsigned char)*s++;
		h *= 1099511628211UL;
	}
	return h;
}

void pp_defs_init(BlccCtx *c, PpDefs *d)
{
	long i;
	d->nb = 1024;
	d->bucket = blcc_arena_alloc(&c->arena,
	    (size_t)d->nb * sizeof(PpMacro *));
	for (i = 0; i < d->nb; i++)
		d->bucket[i] = 0;
}

PpMacro *pp_def_get(PpDefs *d, const char *name)
{
	PpMacro *m = d->bucket[hash_name(name) % (unsigned long)d->nb];
	while (m) {
		if (strcmp(m->name, name) == 0)
			return m;
		m = m->next;
	}
	return 0;
}

void pp_def_put(BlccCtx *c, PpDefs *d, PpMacro *m)
{
	unsigned long bi = hash_name(m->name) % (unsigned long)d->nb;
	PpMacro *head = d->bucket[bi], *prev = 0;
	while (head) {
		if (strcmp(head->name, m->name) == 0) { /* dict replace */
			m->next = head->next;
			if (prev)
				prev->next = m;
			else
				d->bucket[bi] = m;
			return;
		}
		prev = head;
		head = head->next;
	}
	m->next = d->bucket[bi];
	d->bucket[bi] = m;
	(void)c;
}

PpMacro *pp_def_del(BlccCtx *c, PpDefs *d, const char *name)
{
	unsigned long bi = hash_name(name) % (unsigned long)d->nb;
	PpMacro *head = d->bucket[bi], *prev = 0;
	while (head) {
		if (strcmp(head->name, name) == 0) {
			if (prev)
				prev->next = head->next;
			else
				d->bucket[bi] = head->next;
			head->next = 0;
			return head;
		}
		prev = head;
		head = head->next;
	}
	(void)c;
	return 0;
}

PpMacro *pp_macro_new(BlccCtx *c, const char *name,
                     const char **body, long n_body,
                     const char **params, long n_params,
                     int variadic, const char *var_name,
                     int kind, int builtin)
{
	PpMacro *m = blcc_arena_alloc(&c->arena, sizeof(PpMacro));
	long i;
	m->name = name;
	m->body = blcc_arena_alloc(&c->arena,
	    (size_t)(n_body > 0 ? n_body : 1) * sizeof(const char *));
	for (i = 0; i < n_body; i++)
		m->body[i] = body[i];
	m->n_body = n_body;
	m->params = params;
	m->n_params = n_params;
	m->variadic = variadic;
	m->var_name = var_name;
	m->kind = kind;
	m->builtin = builtin;
	m->next = 0;
	return m;
}

/* ---- hidden sets (linear arena arrays; chain-depth small) ---- */

int pp_set_has(const char **v, long n, const char *t)
{
	long i;
	for (i = 0; i < n; i++)
		if (strcmp(v[i], t) == 0)
			return 1;
	return 0;
}

const char **pp_set_union(BlccCtx *c, const char **a, long na,
                              const char **b, long nb, long *out)
{
	const char **r;
	long i, k = 0;
	if (na + nb == 0) {
		*out = 0;
		return 0;
	}
	r = blcc_arena_alloc(&c->arena,
	    (size_t)(na + nb) * sizeof(const char *));
	for (i = 0; i < na; i++)
		r[k++] = a[i];
	for (i = 0; i < nb; i++)
		if (!pp_set_has(r, k, b[i]))
			r[k++] = b[i];
	*out = k;
	return r;
}
