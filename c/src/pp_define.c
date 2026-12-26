/*
 * c/src/pp_define.c — the #define/#undef readers + the redefinition
 * law + macro construction (blcc/preproc.py _define/_undef/_same_macro;
 * M8 T4, MC 13792; split byte-faithful from preprocessor.c by the MC
 * 13792 phase-2 hygiene sweep / card 13840, DESIGN-v2 §3). THE two
 * consumers: the directive dispatch (pp_directives.c) and the -D/-U
 * application order (preprocessor.c apply_cli) — the libcpp
 * synthetic-line law that both ride the SAME readers.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern long sh_write(long fd, const void *buf, long n);
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

/* ---- the redefinition law (era _same_macro) ---- */

static int params_eq(PpMacro *a, PpMacro *b)
{
	long i;
	if ((a->params == 0) != (b->params == 0))
		return 0;                  /* None vs [] is FALSE in era */
	if (a->n_params != b->n_params)
		return 0;
	for (i = 0; i < a->n_params; i++)
		if (strcmp(a->params[i], b->params[i]) != 0)
			return 0;
	return 1;
}

static int bodies_eq(PpMacro *a, PpMacro *b)
{
	long ai = 0, bi = 0;
	for (;;) {
		while (ai < a->n_body && pp_is_ws(a->body[ai]))
			ai++;
		while (bi < b->n_body && pp_is_ws(b->body[bi]))
			bi++;
		if (ai >= a->n_body || bi >= b->n_body)
			return ai >= a->n_body && bi >= b->n_body;
		if (strcmp(a->body[ai], b->body[bi]) != 0)
			return 0;
		ai++;
		bi++;
	}
}

static int same_macro(PpMacro *a, PpMacro *b)
{
	if (a->kind != PP_STD || b->kind != PP_STD)
		return 0;
	return params_eq(a, b) && a->variadic == b->variadic
	    && bodies_eq(a, b);
}

/* ---- #define / -D: THE shared directive reader (libcpp synthetic
 * line: the operand rides the SAME parse, MC 12456/12458/12465) ---- */

int pp_do_define(Pp *pp, const char *path, long ln, PpTokVec *toks,
                     long i0, const char *warn_ctx,
                     const char *name_msg)
{
	BlccCtx *c = pp->c;
	long i = pp_skip_ws(toks->v, toks->n, i0);
	const char *name;
	long bj;
	const char **body = 0;
	long n_body = 0, j;
	const char **params = 0;
	long n_params = 0, pcap = 0;
	int variadic = 0, has_params = 0;
	const char *var_name = "__VA_ARGS__";
	PpMacro *m, *old;
	if (i >= toks->n || !pp_is_id(toks->v[i]))
		return pp_err(pp, path, ln, warn_ctx,
		    name_msg != 0 ? name_msg : "#define needs a macro "
		    "name");
	name = toks->v[i];
	bj = i + 1;
	if (bj < toks->n && strcmp(toks->v[bj], "(") == 0) {
		/* param groups: era splits body[1:] on "," to the first
		 * ")"; the single-blank-group spelling is `f()` */
		{
			long close = -1, gs, simple = 1, groups = 0;
			for (j = bj + 1; j < toks->n; j++)
				if (strcmp(toks->v[j], ")") == 0) {
					close = j;
					break;
				}
			if (close < 0)
				return pp_err(pp, path, ln, warn_ctx,
				    "unterminated parameter list in "
				    "#define");
			for (j = bj + 1; j < close; j++) {
				if (strcmp(toks->v[j], ",") == 0) {
					simple = 0;
					break;
				}
				if (!pp_is_ws(toks->v[j]))
					simple = 0;
			}
			if (simple) {
				params = blcc_arena_alloc(&c->arena,
				    sizeof(char *));
				n_params = 0;    /* params == [] */
			} else {
				gs = bj + 1;
				for (;;) {
					long ge = gs, q;
					size_t capn = 1;
					char *buf;
					const char *gtxt, *gtext_raw;
					while (ge < close && strcmp(
					    toks->v[ge], ",") != 0)
						ge++;
					for (q = gs; q < ge; q++)
						capn += strlen(
						    toks->v[q]);
					buf = blcc_arena_alloc(
					    &c->arena, capn);
					{
						size_t p2 = 0;
						for (q = gs; q < ge; q++) {
							const char *tk
							    = toks->v[q];
							size_t z;
							if (pp_is_ws(tk))
								continue;
							for (z = 0;
							    tk[z]; z++)
								buf[p2++]
								    = tk[z];
						}
						buf[p2] = '\0';
					}
					gtxt = (const char *)buf;
					gtext_raw = pp_text_of(c,
					    toks->v, gs, ge);
					{
						size_t tl = strlen(gtxt);
						if (strcmp(gtxt,
						    "...") == 0) {
							variadic = 1;
						} else if (tl > 3
						    && gtxt[tl - 3]
						        == '.'
						    && gtxt[tl - 2]
						        == '.'
						    && gtxt[tl - 1]
						        == '.'
						    && pp_is_id(
						    blcc_arena_strdup(
						        &c->arena,
						        gtxt, tl - 3))) {
							char *nm
							    = blcc_arena_strdup(&c->arena, gtxt, tl - 3);
							if (n_params
							    == pcap) {
								const char **np2;
								long z2;
								np2 = blcc_arena_alloc(&c->arena, (size_t)(pcap ? pcap * 2 : 4) * sizeof(char *));
								for (z2 = 0; z2 < n_params; z2++)
									np2[z2] = params[z2];
								params = np2;
								pcap = pcap ? pcap * 2 : 4;
							}
							params[n_params++]
							    = nm;
							variadic = 1;
							var_name = nm;
						} else if (!pp_is_id(gtxt))
							return pp_err(
							    pp, path,
							    ln,
							    gtext_raw,
							    "bad macro parameter");
						else {
							long z3;
							int dup = 0;
							for (z3 = 0;
							    z3 < n_params;
							    z3++)
								if (strcmp(
								    params[z3],
								    gtxt) == 0)
									dup = 1;
							if (dup)
								return pp_err(
								    pp,
								    path,
								    ln,
								    gtxt,
								    "duplicate macro parameter");
							if (n_params
							    == pcap) {
								const char **np2;
								long z2;
								np2 = blcc_arena_alloc(&c->arena, (size_t)(pcap ? pcap * 2 : 4) * sizeof(char *));
								for (z2 = 0; z2 < n_params; z2++)
									np2[z2] = params[z2];
								params = np2;
								pcap = pcap ? pcap * 2 : 4;
							}
							params[n_params++]
							    = gtxt;
						}
					}
					groups++;
					if (ge >= close)
						break;
					gs = ge + 1;
				}
			}
		}
		has_params = 1;
		body = toks->v + bj;   /* close is out of scope here;
		          * recomputed: find the first ")" after bj */
		{
			long cl = -1;
			for (j = bj + 1; j < toks->n; j++)
				if (strcmp(toks->v[j], ")") == 0) {
					cl = j;
					break;
				}
			body = toks->v + cl + 1;
			n_body = toks->n - cl - 1;
		}
	} else {
		body = toks->v + bj;
		n_body = toks->n - bj;
	}
	{ /* era edge law: NO edge whitespace stored in a body */
		while (n_body > 0 && pp_is_ws(body[0])) {
			body++;
			n_body--;
		}
		while (n_body > 0 && pp_is_ws(body[n_body - 1]))
			n_body--;
		if (n_body > 0 && (strcmp(body[0], "##") == 0
		    || strcmp(body[n_body - 1], "##") == 0)) {
			if (!has_params)
				return pp_err(pp, path, ln, warn_ctx,
				    "'##' cannot appear at either end "
				    "of a macro expansion");
			pp_warn(pp, path, ln,
			    "'##' cannot appear at either end of a "
			    "macro expansion");
			return 0;        /* warn + NOT defined (M1
			                  * leniency, MC 12454) */
		}
	}
	m = pp_macro_new(c,
	    blcc_arena_strdup(&c->arena, name, strlen(name)),
	    body, n_body, params, n_params, variadic, var_name, PP_STD,
	    0);
	old = pp_def_get(&pp->defs, name);
	if (old != 0 && (old->builtin || !same_macro(old, m)))
		pp_warn(pp, path, ln, pp_scat(c,
		    pp_scat(c, pp_scat(c, "macro '", name),
		        "' redefined"), ""));
	pp_def_put(c, &pp->defs, m);
	return 0;
}

/* ---- #undef / -U: THE shared macro-name reader (F-c5-A) ---- */

int pp_do_undef(Pp *pp, const char *path, long ln, PpTokVec *toks,
                    long i0, const char *msg, const char *ctx)
{
	long i = pp_skip_ws(toks->v, toks->n, i0);
	PpMacro *old;
	if (i >= toks->n || !pp_is_id(toks->v[i]))
		return pp_err(pp, path, ln, ctx, msg);
	if (pp_skip_ws(toks->v, toks->n, i + 1) < toks->n)
		pp_warn(pp, path, ln,
		    "extra tokens at end of #undef directive");
	old = pp_def_del(pp->c, &pp->defs, toks->v[i]);
	if (old != 0 && old->builtin)
		pp_warn(pp, path, ln, pp_scat(pp->c,
		    pp_scat(pp->c, "undefining '", toks->v[i]), "'"));
	return 0;
}
