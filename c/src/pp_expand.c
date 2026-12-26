/*
 * c/src/pp_expand.c — the macro table + THE expansion engine (the
 * blcc/pp_expand/expander.py + pp_args.py + _wrap.py + _stringify.py
 * laws; M8 T4, MC 13792).
 * reason: like the era Expander class (its own LINES reason: the
 * expansion recursion, prescan, substitution and paste pass tokens
 * through ONE cursor chain), the §3 PREPROC row names no further split
 * file; T5 schedules the cursor-threading split.
 *
 * Laws ported, one home: stream items carry their per-token hidden set
 * (the blue paint, F-3/MC 12436); an expansion SPLICES its replacement
 * list into the stream and rescans from the head; the prescan boundary
 * keeps items (MC 12438); `_wrap` is the ONLY painter (paste-joined
 * tokens go out PLAIN and ride the use-site paint); the budget is the
 * runaway (doubling) guard reset per public expand(); `defined` is
 * protected only when protect=1 and no macro named "defined" exists.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

#define PP_MAX_EXPANSIONS 4000000L

static int expand_items(Pp *pp, PpItVec *in, const char **hidden, long nh,
                        const char *path, long line, PpMoreFn more,
                        void *more_arg, int protect, PpPeekFn peek,
                        void *peek_arg, PpItVec *out);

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

static int set_has(const char **v, long n, const char *t)
{
	long i;
	for (i = 0; i < n; i++)
		if (strcmp(v[i], t) == 0)
			return 1;
	return 0;
}

static const char **set_union(BlccCtx *c, const char **a, long na,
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
		if (!set_has(r, k, b[i]))
			r[k++] = b[i];
	*out = k;
	return r;
}

/* ---- item + group vec helpers ---- */

static void iv_extend(BlccCtx *c, PpItVec *dst, PpItVec *src)
{
	long i;
	for (i = 0; i < src->n; i++)
		pp_iv_push(c, dst, src->v[i].tok, src->v[i].ex,
		    src->v[i].nex);
}

static void iv_copy(PpItVec *dst, PpItVec *src) /* member-wise (no =) */
{
	dst->v = src->v;
	dst->n = src->n;
	dst->cap = src->cap;
}

static void iv_trim_ends(PpItVec *a)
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

typedef struct PpGrpVec { PpItVec *v; long n, cap; } PpGrpVec;

static void grp_new(PpGrpVec *g)
{
	g->v = 0;
	g->n = 0;
	g->cap = 0;
}

static void grp_open(BlccCtx *c, PpGrpVec *g) /* groups.append([]) */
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

/* ---- param law: named_start / param_at / usage / mapping ---- */

static long named_start(PpMacro *m)
{
	if (!m->params)
		return 0;
	if (m->variadic && set_has((const char **)m->params, m->n_params,
	    m->var_name))
		return m->n_params - 1;
	return m->n_params;
}

static const char *param_at(PpMacro *m, long idx)
{
	long start = named_start(m);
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

static int param_is_raw(PpMacro *m, const char *name) /* _param_usage */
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

static long map_index(PpMacro *m, const char *t)
{
	long i;
	if (!m->params)
		return 0;
	for (i = 0; i < m->n_params; i++)
		if (strcmp(m->params[i], t) == 0)
			return i + 1;      /* 0 = not a param */
	return 0;
}

/* era mapping: named[idx] for idx < start AND idx < len(args), PLUS
 * var_name = the flattened variadic tail. 0 = not in mapping. */
static PpItVec *map_lookup(PpMacro *m, PpItVec *args, long n_args,
                           PpItVec *rest, const char *t)
{
	long start = named_start(m), mi;
	if (m->variadic && strcmp(t, m->var_name) == 0)
		return rest;
	mi = map_index(m, t);
	if (mi > 0 && mi - 1 < start && mi - 1 < n_args)
		return &args[mi - 1];
	return 0;
}

/* ---- stringify (era _stringify: ws collapses between parts, string
 * operands keep their bytes escaped, the whole thing is quoted) ---- */

static const char *stringify(BlccCtx *c, PpItVec *arg)
{
	size_t cap = 3;
	long k;
	char *tmp;
	size_t p = 0;
	int ws = 0, any = 0;
	for (k = 0; k < arg->n; k++)
		cap += strlen(arg->v[k].tok) * 2 + 1;
	tmp = blcc_arena_alloc(&c->arena, cap);
	for (k = 0; k < arg->n; k++) {
		const char *t = arg->v[k].tok;
		if (pp_is_ws(t)) {
			ws = any;
			continue;
		}
		if (any && ws)
			tmp[p++] = ' ';
		if (t[0] == '"') {
			const char *d = pp_decode_string_raw(c, t);
			size_t l = strlen(d), j;
			for (j = 0; j < l; j++)
				tmp[p++] = d[j];
		} else {
			size_t l = strlen(t), j;
			for (j = 0; j < l; j++)
				tmp[p++] = t[j];
		}
		any = 1;
		ws = 0;
	}
	tmp[p] = '\0';
	return pp_scat(c, "\"", pp_scat(c, tmp, "\""));
}

/* ---- paste (era _paste: empty-left law, '## ##' collapse, GNU
 * comma-swallow, the join/no-yield law) ---- */

static int paste_one(const char *j) /* _PASTE_ONE fullmatch */
{
	size_t l = strlen(j), k;
	if (l == 0)
		return 0;
	if (j[0] >= '0' && j[0] <= '9') {
		for (k = 1; k < l; k++) {
			char ch = j[k];
			if (!((ch >= '0' && ch <= '9')
			    || (ch >= 'a' && ch <= 'z')
			    || (ch >= 'A' && ch <= 'Z') || ch == '_'
			    || ch == '.'))
				return 0;
		}
		return 1;
	}
	return pp_is_id(j);
}

static int paste_join(const char *j) /* _PASTE_JOIN fullmatch */
{
	static const char *OPS[] = { "<<=", ">>=", "...", "->", "++",
		"--", "<<", ">>", "&&", "||", "==", "!=", "<=", ">=",
		"+=", "-=", "*=", "/=", 0 };
	const char **op;
	if (j[0] == '.' && j[1] >= '0' && j[1] <= '9') {
		size_t k;
		for (k = 2; j[k]; k++) {
			char ch = j[k];
			if (!((ch >= '0' && ch <= '9')
			    || (ch >= 'a' && ch <= 'z')
			    || (ch >= 'A' && ch <= 'Z') || ch == '_'
			    || ch == '.'))
				return 0;
		}
		return 1;
	}
	for (op = OPS; *op; op++)
		if (strcmp(*op, j) == 0)
			return 1;
	return 0;
}

static long paste(Pp *pp, PpItVec *out, PpMacro *m, PpItVec *args,
                  long n_args, PpItVec *rest, long i, const char *path,
                  long line)
{
	BlccCtx *c = pp->c;
	const char **body = m->body;
	long nb = m->n_body, k, j, li;
	int has_left = 0, empty_left = 0;
	PpItem left;
	left.tok = 0;
	left.ex = 0;
	left.nex = 0;
	k = i - 1;
	while (k >= 0 && pp_is_ws(body[k]))
		k--;
	if (k >= 0) {
		PpItVec *mv = map_lookup(m, args, n_args, rest, body[k]);
		if (mv != 0) {
			long q;
			int nonempty = 0;
			for (q = 0; q < mv->n; q++)
				if (!pp_is_ws(mv->v[q].tok))
					nonempty = 1;
			if (!nonempty)
				empty_left = 1;  /* NEVER reach back into
			          * emitted context (card 12974) */
		}
	}
	if (!empty_left) {
		while (out->n > 0 && pp_is_ws(out->v[out->n - 1].tok))
			out->n--;
		if (out->n > 0) {
			left.tok = out->v[out->n - 1].tok;
			left.ex = out->v[out->n - 1].ex;
			left.nex = out->v[out->n - 1].nex;
			has_left = 1;
			out->n--;
		}
	}
	j = i + 1;
	while (j < nb && pp_is_ws(body[j]))
		j++;
	if (j < nb && strcmp(body[j], "##") == 0) { /* collapsed '## ##' */
		if (has_left)
			pp_iv_push(c, out, left.tok, left.ex, left.nex);
		return paste(pp, out, m, args, n_args, rest, j, path,
		    line);
	}
	{
		const char *right = 0;
		PpItVec *mv = 0;
		int variadic_operand = 0;
		if (j < nb) {
			mv = map_lookup(m, args, n_args, rest, body[j]);
			if (mv != 0 && mv->n > 0
			    && !pp_is_ws(mv->v[0].tok)) {
				right = mv->v[0].tok; /* NO mapping shrink
					* (MC 12436 F-2): the full argument
					* survives; the REMAINDER rides raw
					* below */
				variadic_operand = m->variadic
				    && strcmp(body[j], m->var_name) == 0;
				j++;
			} else if (mv != 0) {
				j++;               /* empty operand here */
				mv = 0;
			} else {
				right = body[j];
				j++;
			}
		}
		if (has_left && strcmp(left.tok, ",") == 0 && right == 0)
			return j;                /* GNU comma-swallow (R8) */
		if (has_left && right != 0) {
			const char *joined = pp_scat(c, left.tok, right);
			if (paste_one(joined) || paste_join(joined)) {
				pp_iv_push(c, out, joined, 0, 0);
			} else if (strcmp(left.tok, ",") == 0
			    && variadic_operand) {
				pp_iv_push(c, out, left.tok, left.ex,
				    left.nex);
				pp_iv_push(c, out, right, 0, 0);
			} else {
				const char *m1 = pp_scat(c, "pasting '",
				    left.tok);
				const char *m2 = pp_scat(c, m1, "' and '");
				const char *m3 = pp_scat(c, m2, right);
				const char *msg = pp_scat(c, m3, "' does "
				    "not give a valid preprocessing token");
				pp_err(pp, path, line, "macro paste", msg);
				return j;
			}
		} else if (right != 0) {
			pp_iv_push(c, out, right, 0, 0);
		} else if (has_left) {
			pp_iv_push(c, out, left.tok, left.ex, left.nex);
		}
		if (mv != 0) {           /* raw argument remainder */
			for (li = 1; li < mv->n; li++)
				pp_iv_push(c, out, mv->v[li].tok,
				    mv->v[li].ex, mv->v[li].nex);
		}
		return j;
	}
}

/* ---- substitute (era _substitute: mapping from named args, the
 * variadic tail rejoin, raw #/## operands, the ""-filter) ---- */

static int substitute(Pp *pp, PpMacro *m, PpItVec *args, long n_args,
                     const char *path, long line, PpItVec *subst)
{
	BlccCtx *c = pp->c;
	long start = named_start(m), i, k, w;
	PpItVec rest;
	rest.v = 0;
	rest.n = 0;
	rest.cap = 0;
	if (m->variadic) {
		if (start < n_args)
			iv_extend(c, &rest, &args[start]);
		for (k = start + 1; k < n_args; k++) {
			pp_iv_push(c, &rest, ",", 0, 0);
			iv_extend(c, &rest, &args[k]);
		}
		iv_trim_ends(&rest);
	}
	for (i = 0; i < m->n_body;) {   /* era while: every branch owns its
		                            * own increment (MC 13792) */
		const char *t = m->body[i];
		if (strcmp(t, "#") == 0 && i + 1 < m->n_body) {
			long q = i + 1;
			PpItVec *mv;
			while (q < m->n_body && pp_is_ws(m->body[q]))
				q++;
			mv = q < m->n_body
			    ? map_lookup(m, args, n_args, &rest, m->body[q])
			    : 0;
			if (mv != 0 && param_is_raw(m, m->body[q])) {
				pp_iv_push(c, subst, stringify(c, mv),
				    0, 0);
				i = q + 1;           /* era: i = j + 1, no ++ on
				                      * continue */
				continue;
			}
		}
		if (strcmp(t, "##") == 0) {
			i = paste(pp, subst, m, args, n_args, &rest, i,
			    path, line);
			if (pp->rc)
				return 2;
			continue;              /* era: paste owns i, NO ++ */
		}
		{
			PpItVec *mv = map_lookup(m, args, n_args, &rest,
			    t);
			if (mv != 0) {
				long q;
				for (q = 0; q < mv->n; q++)
					pp_iv_push(c, subst,
					    mv->v[q].tok, mv->v[q].ex,
					    mv->v[q].nex);
				i++;
				continue;
			}
		}
		pp_iv_push(c, subst, t, 0, 0);
		i++;
	}
	w = 0;                           /* era filter: drop "" items */
	for (k = 0; k < subst->n; k++) {
		if (strcmp(subst->v[k].tok, "") == 0)
			continue;
		subst->v[w].tok = subst->v[k].tok;
		subst->v[w].ex = subst->v[k].ex;
		subst->v[w].nex = subst->v[k].nex;
		w++;
	}
	subst->n = w;
	return pp->rc ? 2 : 0;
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

static int in_one(const char *set, const char *t)
{
	size_t l = strlen(t);
	if (l == 0)
		return 1;                /* "" IS a substring: the era
		                  * `t in "([{"` quirk */
	if (l != 1)
		return 0;
	return byte_in(set, *t);
}

static int collect_args(Pp *pp, PpItVec *cur, long open_i, PpMacro *m,
                        PpMoreFn more, void *more_arg, const char *path,
                        long line, PpGrpVec *gs, long *close)
{
	BlccCtx *c = pp->c;
	long k = open_i, depth = 0;
	grp_new(gs);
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
		if (in_one("([{", t)) {
			depth++;
			if (depth == 1) {
				k++;
				continue;
			}
		} else if (in_one(")]}", t)) {
			depth--;
			if (depth == 0) {
				*close = k;
				return 0;
			}
		} else if (strcmp(t, ",") == 0 && depth == 1) {
			grp_open(c, gs);
			k++;
			continue;
		}
		if (depth >= 1) {
			if (gs->n == 0)
				grp_open(c, gs); /* first arg token */
			pp_iv_push(c, &gs->v[gs->n - 1], t,
			    cur->v[k].ex, cur->v[k].nex);
		}
		k++;
	}
}

/* _check_args: the GNU min-args law (F2), the per-argument trim, the
 * zero-argument invocation() form; the tail groups stay RAW (P2a). */
static int check_args(Pp *pp, PpGrpVec *gs, PpMacro *m, const char *path,
                      long line)
{
	BlccCtx *c = pp->c;
	long required = named_start(m), idx;
	long n = gs->n;
	for (idx = 0; idx < n; idx++) {
		int tail = m->variadic && idx >= required;
		if (!tail)
			iv_trim_ends(&gs->v[idx]);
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
static int prescan_args(Pp *pp, PpGrpVec *gs, PpMacro *m,
                        const char *path, long line, PpMoreFn more,
                        void *more_arg, int protect)
{
	long idx;
	for (idx = 0; idx < gs->n; idx++) {
		const char *name = param_at(m, idx);
		if (name != 0 && !param_is_raw(m, name)) {
			PpItVec out2;
			out2.v = 0;
			out2.n = 0;
			out2.cap = 0;
			if (expand_items(pp, &gs->v[idx], 0, 0, path,
			    line, more, more_arg, protect, 0, 0, &out2))
				return 2;
			iv_copy(&gs->v[idx], &out2);
		}
	}
	return 0;
}

/* _need_one_arg: the single-argument reader for __has_attribute and
 * _Pragma; 1 = got it, 0 = not invoked here. */
static int need_one_arg(Pp *pp, PpMacro *m, PpItVec *cur, long i,
                        const char *path, long line, PpMoreFn more,
                        void *more_arg, long *close, PpItVec *arg,
                        int *got)
{
	long k = i + 1;
	PpGrpVec gs;
	*got = 0;
	while (k < cur->n && pp_is_ws(cur->v[k].tok))
		k++;
	if (!(k < cur->n && strcmp(cur->v[k].tok, "(") == 0))
		return 0;
	if (collect_args(pp, cur, k, m, more, more_arg, path, line,
	    &gs, close))
		return 2;
	if (gs.n != 1) {
		const char *msg = pp_scat(pp->c,
		    pp_scat(pp->c, "macro '", m->name),
		    "' takes 1 argument");
		pp_err(pp, path, line, m->name, msg);
		return 2;
	}
	*arg = gs.v[0];
	*got = 1;
	return 0;
}

/* ---- builtin hooks (fire at the USE SITE, once per occurrence; the
 * replacement goes out PLAIN — era out.extend(repl)) ---- */

static int builtin(Pp *pp, PpMacro *m, PpItVec *cur, long i,
                   const char *path, long line, PpMoreFn more,
                   void *more_arg, PpItVec *repl, long *consumed)
{
	BlccCtx *c = pp->c;
	if (m->kind == PP_LINE) {
		*consumed = i + 1;
		pp_iv_push(c, repl, pp_ltoa(c, line), 0, 0);
		return 1;
	}
	if (m->kind == PP_FILE) {
		*consumed = i + 1;
		pp_iv_push(c, repl, pp_escape_string(c, path), 0, 0);
		return 1;
	}
	if (m->kind == PP_BASE) {
		*consumed = i + 1;
		pp_iv_push(c, repl, pp_escape_string(c, pp->main_file),
		    0, 0);
		return 1;
	}
	if (m->kind == PP_COUNTER) {
		*consumed = i + 1;
		pp_iv_push(c, repl, pp_ltoa(c, pp->counter), 0, 0);
		pp->counter++;
		return 1;
	}
	if (m->kind == PP_DATE) {
		*consumed = i + 1;
		pp_iv_push(c, repl, pp_escape_string(c, pp_now_date()),
		    0, 0);
		return 1;
	}
	if (m->kind == PP_TIME) {
		*consumed = i + 1;
		pp_iv_push(c, repl, pp_escape_string(c, pp_now_time()),
		    0, 0);
		return 1;
	}
	if (m->kind == PP_HASATTR) {
		PpItVec arg;
		long close, q;
		const char *name = 0;
		int got;
		arg.v = 0;
		arg.n = 0;
		arg.cap = 0;
		if (need_one_arg(pp, m, cur, i, path, line, more,
		    more_arg, &close, &arg, &got))
			return -1;
		if (!got)
			return 0;
		for (q = 0; q < arg.n; q++) {
			if (!pp_is_ws(arg.v[q].tok)) {
				name = arg.v[q].tok;
				break;
			}
		}
		if (name == 0 || !pp_is_id(name)) {
			*consumed = i + 1; /* the '(' stays in the stream */
			pp_iv_push(c, repl, "0", 0, 0);
			return 1;
		}
		*consumed = close + 1;
		pp_iv_push(c, repl,
		    pp_has_attribute(pp_canon_attr(c, name)) == 1 ? "1"
		        : "0", 0, 0);
		return 1;
	}
	if (m->kind == PP_PRAGMA) {
		PpItVec arg, out_it;
		long close, q;
		int got;
		PpTokVec plainv;
		arg.v = 0;
		arg.n = 0;
		arg.cap = 0;
		if (need_one_arg(pp, m, cur, i, path, line, more,
		    more_arg, &close, &arg, &got))
			return -1;
		if (!got)
			return 0;
		out_it.v = 0;
		out_it.n = 0;
		out_it.cap = 0;
		if (expand_items(pp, &arg, 0, 0, path, line, more,
		    more_arg, 0, 0, 0, &out_it))
			return -1;       /* R14: the arg FULLY expands */
		plainv.v = 0;
		plainv.n = 0;
		plainv.cap = 0;
		for (q = 0; q < out_it.n; q++)
			if (!pp_is_ws(out_it.v[q].tok))
				pp_tv_push(c, &plainv, out_it.v[q].tok);
		*consumed = close + 1;
		if (plainv.n != 1 || plainv.v[0][0] != '"') {
			pp_warn(pp, pp->cur_file, line,
			    "_Pragma requires a single string literal");
			pp_iv_push(c, repl, "", 0, 0);
			return 1;
		}
		if (!pp->opts->emit_pragmas) {
			pp_iv_push(c, repl, "", 0, 0);
			return 1;
		}
		{
			PpTokVec tv;
			const char *text = pp_decode_string(c,
			    plainv.v[0]);
			tv.v = 0;
			tv.n = 0;
			tv.cap = 0;
			pp_tokenize(c, pp_scat(c, "#pragma ", text),
			    &tv);
			for (q = 0; q < tv.n; q++)
				pp_iv_push(c, repl, tv.v[q], 0, 0);
		}
		return 1;
	}
	return 0;
}

/* ---- _wrap: the ONLY painter ---- */

static void wrap_into(BlccCtx *c, PpItVec *dst, PpItVec *src,
                      const char **hid, long nhi, const char *name)
{
	const char *nm1[1];
	const char **hp;
	long hn, i;
	nm1[0] = name;
	hp = set_union(c, hid, nhi, nm1, 1, &hn);
	for (i = 0; i < src->n; i++) {
		if (src->v[i].nex > 0) {
			long en;
			const char *enx = (const char *)set_union(c,
			    src->v[i].ex, src->v[i].nex, hp, hn, &en);
			pp_iv_push(c, dst, src->v[i].tok,
			    (const char **)enx, en);
		} else {
			pp_iv_push(c, dst, src->v[i].tok, hp, hn);
		}
	}
}

/* ---- the core cursor: era Expander._expand_items, law for law ---- */

static int expand_items(Pp *pp, PpItVec *in, const char **hidden,
                        long nh, const char *path, long line,
                        PpMoreFn more, void *more_arg, int protect,
                        PpPeekFn peek, void *peek_arg, PpItVec *out)
{
	BlccCtx *c = pp->c;
	PpItVec cur;
	long i = 0;
	cur.v = 0;
	cur.n = 0;
	cur.cap = 0;
	iv_extend(c, &cur, in);
	while (i < cur.n) {
		const char *t = cur.v[i].tok;
		const char **hid = hidden;
		long nhi = nh;
		PpMacro *m;
		if (cur.v[i].nex > 0)
			hid = set_union(c, hidden, nh, cur.v[i].ex,
			    cur.v[i].nex, &nhi);
		if (protect && strcmp(t, "defined") == 0
		    && pp_def_get(&pp->defs, "defined") == 0) {
			long j;
			pp_iv_push(c, out, t, cur.v[i].ex, cur.v[i].nex);
			i++;
			j = i;
			while (j < cur.n && pp_is_ws(cur.v[j].tok)) {
				pp_iv_push(c, out, cur.v[j].tok,
				    cur.v[j].ex, cur.v[j].nex);
				j++;
			}
			if (j < cur.n && strcmp(cur.v[j].tok, "(") == 0) {
				long depth = 0;
				while (j < cur.n) {
					const char *pt = cur.v[j].tok;
					pp_iv_push(c, out, pt,
					    cur.v[j].ex, cur.v[j].nex);
					if (in_one("([{", pt))
						depth++;
					if (in_one(")]}", pt))
						depth--;
					j++;
					if (depth == 0)
						break;
				}
			} else if (j < cur.n) {
				pp_iv_push(c, out, cur.v[j].tok,
				    cur.v[j].ex, cur.v[j].nex);
				j++;
			}
			i = j;
			continue;
		}
		m = pp_is_id(t) ? pp_def_get(&pp->defs, t) : 0;
		if (m == 0 || set_has(hid, nhi, t)) {
			pp_iv_push(c, out, t, cur.v[i].ex, cur.v[i].nex);
			i++;
			continue;
		}
		pp->budget--;
		if (pp->budget <= 0) {
			pp_err(pp, path, line, "macro expansion",
			    "macro expansion limit exceeded (runaway "
			    "'#define')");
			return 2;
		}
		if (m->kind != PP_STD) {
			PpItVec repl;
			long consumed = 0;
			int ans;
			repl.v = 0;
			repl.n = 0;
			repl.cap = 0;
			ans = builtin(pp, m, &cur, i, path, line, more,
			    more_arg, &repl, &consumed);
			if (ans < 0)
				return 2;
			if (ans == 0) {  /* not expandable right here */
				pp_iv_push(c, out, t, cur.v[i].ex,
				    cur.v[i].nex);
				i++;
				continue;
			}
			iv_extend(c, out, &repl);
			i = consumed;
			continue;
		}
		if (m->params == 0) {    /* object-like: substitute +
		 * splice + rescan (C11 6.10.3.4, MC 12454) */
			PpItVec subst, nxt;
			long q;
			subst.v = 0;
			subst.n = 0;
			subst.cap = 0;
			nxt.v = 0;
			nxt.n = 0;
			nxt.cap = 0;
			if (substitute(pp, m, 0, 0, path, line, &subst))
				return 2;
			wrap_into(c, &nxt, &subst, hid, nhi, t);
			for (q = i + 1; q < cur.n; q++)
				pp_iv_push(c, &nxt, cur.v[q].tok,
				    cur.v[q].ex, cur.v[q].nex);
			iv_copy(&cur, &nxt);
			i = 0;
			continue;
		}
		{                      /* function-like: the gate, then
		 * collect/check/prescan/substitute/splice */
			long k = i + 1;
			PpGrpVec gs;
			long close = 0;
			PpItVec subst, nxt;
			long q;
			while (k < cur.n && pp_is_ws(cur.v[k].tok))
				k++;
			if (k >= cur.n && more != 0 && peek != 0
			    && strcmp(peek(peek_arg), "(") == 0) {
				while (k >= cur.n) {
					int r = more(more_arg, &cur);
					if (r < 0)
						return 2;
					if (r != 1)
						break;
				}
				while (k < cur.n && pp_is_ws(cur.v[k].tok)) {
					k++;
					while (k >= cur.n) {
						int r = more(more_arg,
						    &cur);
						if (r < 0)
							return 2;
						if (r != 1)
							break;
					}
				}
			}
			if (!(k < cur.n
			    && strcmp(cur.v[k].tok, "(") == 0)) {
				pp_iv_push(c, out, t, cur.v[i].ex,
				    cur.v[i].nex);
				i++;        /* the name, not invoked */
				continue;
			}
			if (collect_args(pp, &cur, k, m, more, more_arg,
			    path, line, &gs, &close))
				return 2;
			if (check_args(pp, &gs, m, path, line))
				return 2;
			if (prescan_args(pp, &gs, m, path, line, more,
			    more_arg, protect))
				return 2;
			subst.v = 0;
			subst.n = 0;
			subst.cap = 0;
			nxt.v = 0;
			nxt.n = 0;
			nxt.cap = 0;
			if (substitute(pp, m, gs.v, gs.n, path, line,
			    &subst))
				return 2;
			wrap_into(c, &nxt, &subst, hid, nhi, t);
			for (q = close + 1; q < cur.n; q++)
				pp_iv_push(c, &nxt, cur.v[q].tok,
				    cur.v[q].ex, cur.v[q].nex);
			iv_copy(&cur, &nxt);
			i = 0;
		}
	}
	return 0;
}

/* ---- the public boundary: plain tokens in, plain tokens out ---- */

int pp_expand(Pp *pp, PpTokVec *src, long src0, const char *path,
              long line, PpMoreFn more, void *more_arg, PpPeekFn peek,
              void *peek_arg, int protect, PpTokVec *out)
{
	PpItVec in, outit;
	long q, rc;
	in.v = 0;
	in.n = 0;
	in.cap = 0;
	for (q = src0; q < src->n; q++)
		pp_iv_push(pp->c, &in, src->v[q], 0, 0);
	outit.v = 0;
	outit.n = 0;
	outit.cap = 0;
	pp->budget = PP_MAX_EXPANSIONS;  /* reset per public expand() */
	rc = expand_items(pp, &in, 0, 0, path, line, more, more_arg,
	    protect, peek, peek_arg, &outit);
	if (rc)
		return 2;
	for (q = 0; q < outit.n; q++)
		pp_tv_push(pp->c, out, outit.v[q].tok);
	return 0;
}
