/*
 * c/src/pp_expand.c — THE expansion engine core (the era
 * expander.py cursor chain: prescan → macro lookup → substitute →
 * paste-rules rescan, splice + head rescan, blue-paint guards; M8 T4,
 * MC 13792). Post-sweep face (MC 13792 phase-2 hygiene sweep / card
 * 13840 — the cursor-threading split this file's header SCHEDULED,
 * now executed, DESIGN-v2 §3 PREPROC row names all files): the macro
 * table + hidden-set helpers in pp_macros.c, the parameter laws +
 * argument collection in pp_args.c, the substitution + paste +
 * stringify laws in pp_subst.c, the builtin use-site hooks in
 * pp_builtin.c. The cursor chain itself stays ONE function here
 * (expand_items, the era Expander.expand: tokens through ONE chain);
 * the budget is the runaway (doubling) guard reset per public expand().
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
#define PP_MAX_EXPANSIONS 4000000L
/* ---- _wrap: the ONLY painter ---- */

static void wrap_into(BlccCtx *c, PpItVec *dst, PpItVec *src,
                      const char **hid, long nhi, const char *name)
{
	const char *nm1[1];
	const char **hp;
	long hn, i;
	nm1[0] = name;
	hp = pp_set_union(c, hid, nhi, nm1, 1, &hn);
	for (i = 0; i < src->n; i++) {
		if (src->v[i].nex > 0) {
			long en;
			const char *enx = (const char *)pp_set_union(c,
			    src->v[i].ex, src->v[i].nex, hp, hn, &en);
			pp_iv_push(c, dst, src->v[i].tok,
			    (const char **)enx, en);
		} else {
			pp_iv_push(c, dst, src->v[i].tok, hp, hn);
		}
	}
}

/* ---- the core cursor: era Expander._expand_items, law for law ---- */

int pp_expand_items(Pp *pp, PpItVec *in, const char **hidden,
                        long nh, const char *path, long line,
                        PpMoreFn more, void *more_arg, int protect,
                        PpPeekFn peek, void *peek_arg, PpItVec *out)
{
	BlccCtx *c = pp->c;
	PpItVec cur;
	long i = 0;
	/* Share the caller's array (pp_iv_copy law): cur is this
	 * function's private cursor — pp_iv_push grows it by
	 * copy-doubling when full, and the caller's `in` is not
	 * consulted after this call. The item-by-item extend here
	 * was a full second copy of every line (T11-pre37). */
	pp_iv_copy(&cur, in);
	while (i < cur.n) {
		const char *t = cur.v[i].tok;
		const char **hid = hidden;
		long nhi = nh;
		PpMacro *m;
		if (cur.v[i].nex > 0)
			hid = pp_set_union(c, hidden, nh, cur.v[i].ex,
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
					if (pp_in_one("([{", pt))
						depth++;
					if (pp_in_one(")]}", pt))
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
		if (m == 0 || pp_set_has(hid, nhi, t)) {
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
			ans = pp_builtin_hook(pp, m, &cur, i, path, line, more,
			    more_arg, &repl, &consumed);
			if (ans < 0)
				return 2;
			if (ans == 0) {  /* not expandable right here */
				pp_iv_push(c, out, t, cur.v[i].ex,
				    cur.v[i].nex);
				i++;
				continue;
			}
			pp_iv_extend(c, out, &repl);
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
			if (pp_substitute(pp, m, 0, 0, path, line, &subst))
				return 2;
			wrap_into(c, &nxt, &subst, hid, nhi, t);
			for (q = i + 1; q < cur.n; q++)
				pp_iv_push(c, &nxt, cur.v[q].tok,
				    cur.v[q].ex, cur.v[q].nex);
			pp_iv_copy(&cur, &nxt);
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
			if (pp_collect_args(pp, &cur, k, m, more, more_arg,
			    path, line, &gs, &close))
				return 2;
			if (pp_check_args(pp, &gs, m, path, line))
				return 2;
			if (pp_prescan_args(pp, &gs, m, path, line, more,
			    more_arg, protect))
				return 2;
			subst.v = 0;
			subst.n = 0;
			subst.cap = 0;
			nxt.v = 0;
			nxt.n = 0;
			nxt.cap = 0;
			if (pp_substitute(pp, m, gs.v, gs.n, path, line,
			    &subst))
				return 2;
			wrap_into(c, &nxt, &subst, hid, nhi, t);
			for (q = close + 1; q < cur.n; q++)
				pp_iv_push(c, &nxt, cur.v[q].tok,
				    cur.v[q].ex, cur.v[q].nex);
			pp_iv_copy(&cur, &nxt);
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
	rc = pp_expand_items(pp, &in, 0, 0, path, line, more, more_arg,
	    protect, peek, peek_arg, &outit);
	if (rc)
		return 2;
	for (q = 0; q < outit.n; q++)
		pp_tv_push(pp->c, out, outit.v[q].tok);
	return 0;
}
