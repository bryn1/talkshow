/*
 * c/src/pp_subst.c — the substitution + paste + stringify laws (the
 * era _substitute/_paste/_stringify: parameter substitution into the
 * replacement list, stringify-before-paste markers, paste across
 * stringify boundaries; M8 T4, MC 13792; split byte-faithful from
 * pp_expand.c by the MC 13792 phase-2 hygiene sweep / card 13840,
 * DESIGN-v2 §3). `_wrap` (pp_expand.c) is the ONLY painter: paste-
 * joined tokens go out PLAIN and ride the use-site paint (F-3 law).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

extern size_t strlen(const char *s);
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
	long start = pp_named_start(m), mi;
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

int pp_substitute(Pp *pp, PpMacro *m, PpItVec *args, long n_args,
                     const char *path, long line, PpItVec *subst)
{
	BlccCtx *c = pp->c;
	long start = pp_named_start(m), i, k, w;
	PpItVec rest;
	rest.v = 0;
	rest.n = 0;
	rest.cap = 0;
	if (m->variadic) {
		if (start < n_args)
			pp_iv_extend(c, &rest, &args[start]);
		for (k = start + 1; k < n_args; k++) {
			pp_iv_push(c, &rest, ",", 0, 0);
			pp_iv_extend(c, &rest, &args[k]);
		}
		pp_iv_trim_ends(&rest);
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
			if (mv != 0 && pp_param_is_raw(m, m->body[q])) {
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
