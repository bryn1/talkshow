/*
 * c/src/pp_args.c — the parameter laws + argument collection
 * (the era pp_args.py: paren matcher with nesting + raw-string awareness,
 * named-parameter map lookup, the C-vs-GNU separator law, prescan with
 * the empty-arg guard re-run; M8 T4, MC 13792; split byte-faithful
 * from pp_expand.c by the MC 13792 phase-2 hygiene sweep / card 13840,
 * DESIGN-v2 §3).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

extern size_t strlen(const char *s);
/* ---- param law: named_start / param_at / usage / mapping ---- */

long pp_named_start(PpMacro *m)
{
	if (!m->params)
		return 0;
	if (m->variadic && pp_set_has((const char **)m->params, m->n_params,
	    m->var_name))
		return m->n_params - 1;
	return m->n_params;
}

static const char *param_at(PpMacro *m, long idx)
{
	long start = pp_named_start(m);
	if (!m->params)
		return 0;
	if (idx < start)
		return m->params[idx];
	if (m->variadic && idx >= start)
		return m->var_name;
	return 0;
}

static long body_nb(PpMacro *m, long from, int back)
{
	long i = back ? from - 1 : from + 1;
	for (; back ? i >= 0 : i < m->n_body; back ? i-- : i++)
		if (!pp_is_ws(m->body[i]))
			return i;
	return -1;
}

int pp_param_is_raw(PpMacro *m, const char *name) /* _param_usage */
{
	long j;
	for (j = 0; j < m->n_body; j++) {
		if (strcmp(m->body[j], "#") == 0) {
			long k = body_nb(m, j, 0);
			if (k >= 0 && strcmp(m->body[k], name) == 0)
				return 1;
		} else if (strcmp(m->body[j], "##") == 0) {
			long l = body_nb(m, j, 1);
			long r = body_nb(m, j, 0);
			if ((l >= 0 && strcmp(m->body[l], name) == 0)
			    || (r >= 0 && strcmp(m->body[r], name) == 0))
				return 1;
		}
	}
	return 0;
}

void pp_grp_new(PpGrpVec *g)
{
	g->v = 0;
	g->n = 0;
	g->cap = 0;
}

void pp_grp_open(BlccCtx *c, PpGrpVec *g) /* groups.append([]) */
{
	if (g->n == g->cap) {
		long ncap = g->cap ? g->cap * 2 : 8;
		PpItVec *nv = blcc_arena_alloc(&c->arena,
		    (size_t)ncap * sizeof(PpItVec));
		long i;
		for (i = 0; i < g->n; i++) {
			nv[i].v = g->v[i].v;
			nv[i].n = g->v[i].n;
			nv[i].cap = g->v[i].cap;
		}
		g->v = nv;
		g->cap = ncap;
	}
	g->v[g->n].v = 0;
	g->v[g->n].n = 0;
	g->v[g->n].cap = 0;
	g->n++;
}

/* ---- argument collection (era _collect_args; items keep their paint;
 * more() appends to THIS stream so a re-spliced cursor keeps working) ---- */

static int byte_in(const char *set, char c)
{
	while (*set)
		if (*set++ == c)
			return 1;
	return 0;
}

int pp_in_one(const char *set, const char *t)
{
	size_t l = strlen(t);
	if (l == 0)
		return 1;                /* "" IS a substring: the era
		                  * `t in "([{"` quirk */
	if (l != 1)
		return 0;
	return byte_in(set, *t);
}

int pp_collect_args(Pp *pp, PpItVec *cur, long open_i, PpMacro *m,
                        PpMoreFn more, void *more_arg, const char *path,
                        long line, PpGrpVec *gs, long *close)
{
	BlccCtx *c = pp->c;
	long k = open_i, depth = 0;
	pp_grp_new(gs);
	while (1) {
		const char *t;
		if (k >= cur->n) {
			int r = more ? more(more_arg, cur) : 0;
			if (r < 0)
				return 2;
			if (r == 1)
				continue;
			{
				const char *msg = pp_scat(c,
				    pp_scat(c,
				        "unterminated argument list for "
				        "macro '", m->name), "'");
				pp_err(pp, path, line, m->name, msg);
				return 2;
			}
		}
		t = cur->v[k].tok;
		if (pp_in_one("([{", t)) {
			depth++;
			if (depth == 1) {
				k++;
				continue;
			}
		} else if (pp_in_one(")]}", t)) {
			depth--;
			if (depth == 0) {
				*close = k;
				return 0;
			}
		} else if (strcmp(t, ",") == 0 && depth == 1) {
			pp_grp_open(c, gs);
			k++;
			continue;
		}
		if (depth >= 1) {
			if (gs->n == 0)
				pp_grp_open(c, gs); /* first arg token */
			pp_iv_push(c, &gs->v[gs->n - 1], t,
			    cur->v[k].ex, cur->v[k].nex);
		}
		k++;
	}
}

/* _check_args: the GNU min-args law (F2), the per-argument trim, the
 * zero-argument invocation() form; the tail groups stay RAW (P2a). */
int pp_check_args(Pp *pp, PpGrpVec *gs, PpMacro *m, const char *path,
                      long line)
{
	BlccCtx *c = pp->c;
	long required = pp_named_start(m), idx;
	long n = gs->n;
	for (idx = 0; idx < n; idx++) {
		int tail = m->variadic && idx >= required;
		if (!tail)
			pp_iv_trim_ends(&gs->v[idx]);
	}
	if (m->n_params == 0 && n == 1 && gs->v[0].n == 0) {
		gs->n = 0;               /* invocation() form */
		return 0;
	}
	if (n < required || (!m->variadic && n > required)) {
		const char *req_txt;
		if (m->variadic) {
			req_txt = pp_scat(c, "at least ",
			    pp_ltoa(c, required));
		} else {
			req_txt = pp_ltoa(c, required);
		}
		{
			const char *m1 = pp_scat(c, "macro '", m->name);
			const char *m2 = pp_scat(c, m1, "' takes ");
			const char *m3 = pp_scat(c, m2, req_txt);
			const char *msg = pp_scat(c, m3, " argument(s)");
			pp_err(pp, path, line, m->name, msg);
			return 2;
		}
	}
	return 0;
}

/* _prescan_args: plain parameters only, fresh hidden set — items
 * survive the boundary (MC 12438). */
int pp_prescan_args(Pp *pp, PpGrpVec *gs, PpMacro *m,
                        const char *path, long line, PpMoreFn more,
                        void *more_arg, int protect)
{
	long idx;
	for (idx = 0; idx < gs->n; idx++) {
		const char *name = param_at(m, idx);
		if (name != 0 && !pp_param_is_raw(m, name)) {
			PpItVec out2;
			out2.v = 0;
			out2.n = 0;
			out2.cap = 0;
			if (pp_expand_items(pp, &gs->v[idx], 0, 0, path,
			    line, more, more_arg, protect, 0, 0, &out2))
				return 2;
			pp_iv_copy(&gs->v[idx], &out2);
		}
	}
	return 0;
}
