/*
 * c/src/preprocessor.c — the per-file state machine, the directive
 * law and the §8 channels (blcc/preproc.py; M8 T4, MC 13792).
 * reason: like the era Preprocessor class (the directive dispatch, the
 * continuation closures and the conds/cond_open pair all share the one
 * per-file cursor `st` — splitting it would thread the cursor through
 * two files; §3 PREPROC row, T5 schedules the split).
 *
 * Laws: a directive starts at the first '#' TOKEN; conditional
 * directives run EVEN in inactive regions, everything else is silent
 * there; `#elif` evaluates its expression only while the parent is
 * live and no branch has been taken (python `and` laziness kept); the
 * per-file cond floor answers "unterminated #if at end of file"; the
 * code-line more() EXECUTES the directives it crosses and contributes
 * only ACTIVE lines; peek() consumes nothing and a directive line ends
 * its search; -D/-U operands ride the SAME directive readers as their
 * in-source spellings (libcpp synthetic-line law, MC 12456/12458/
 * 12465 — the surrogate tier is argv-bytes unreachable in C, a
 * disclosed non-port); the stream is BUFFERED: an rc-2 run loses
 * stdout, warnings already streamed stay (§8 tier law).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern long sh_write(long fd, const void *buf, long n);
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

/* ---- §8 channels ---- */

void pp_warn(Pp *pp, const char *path, long ln, const char *msg)
{
	const char *line = pp_scat(pp->c,
	    pp_scat(pp->c, pp_scat(pp->c, path, ":"),
	        pp_scat(pp->c, pp_ltoa(pp->c, ln),
	            ":1: pp: warning: ")),
	    pp_scat(pp->c, msg, "\n"));
	sh_write(2, line, (long)strlen(line));
}

int pp_err(Pp *pp, const char *path, long ln, const char *found,
           const char *msg)
{
	blcc_diag(pp->c, "pp", path, (int)ln, 1, found, "%s", msg);
	pp->rc = 2;
	return 2;
}

/* ---- per-file label/forced state (era `st`) ---- */

typedef struct Code {
	const char *label;
	long forced;               /* -1 = unset (era None) */
} Code;

/* ---- vec helpers (arena grow, member-wise) ---- */

static void cond_push(Pp *pp, long parent, long taken, long any)
{
	if (pp->n_cond == pp->cap_cond) {
		long nc = pp->cap_cond ? pp->cap_cond * 2 : 16;
		PpCond *v = blcc_arena_alloc(&pp->c->arena,
		    (size_t)nc * sizeof(PpCond));
		long i;
		for (i = 0; i < pp->n_cond; i++) {
			v[i].parent = pp->cond_v[i].parent;
			v[i].taken = pp->cond_v[i].taken;
			v[i].any = pp->cond_v[i].any;
		}
		pp->cond_v = v;
		pp->cap_cond = nc;
	}
	pp->cond_v[pp->n_cond].parent = parent;
	pp->cond_v[pp->n_cond].taken = taken;
	pp->cond_v[pp->n_cond].any = any;
	pp->n_cond++;
}

static PpCond cond_pop(Pp *pp)
{
	PpCond e = pp->cond_v[pp->n_cond - 1];
	pp->n_cond--;
	return e;
}

static void co_push(Pp *pp, const char *label, long line)
{
	if (pp->n_co == pp->cap_co) {
		long nc = pp->cap_co ? pp->cap_co * 2 : 16;
		PpCondOpen *v = blcc_arena_alloc(&pp->c->arena,
		    (size_t)nc * sizeof(PpCondOpen));
		long i;
		for (i = 0; i < pp->n_co; i++) {
			v[i].label = pp->co_v[i].label;
			v[i].line = pp->co_v[i].line;
		}
		pp->co_v = v;
		pp->cap_co = nc;
	}
	pp->co_v[pp->n_co].label = label;
	pp->co_v[pp->n_co].line = line;
	pp->n_co++;
}

static int all_active(Pp *pp)
{
	long i;
	for (i = 0; i < pp->n_cond; i++)
		if (!pp->cond_v[i].taken)
			return 0;
	return 1;
}

long pp_cond_base(Pp *pp)
{
	return pp->base_v[pp->n_base - 1];
}

/* ---- forward: the directive runner (shared with more()) ---- */

static int directive(Pp *pp, Code *st, const char *base_dir, long ln,
                     PpTokVec *toks, long i0);

/* ---- the continuation closures (era more/peek, MC 12436 + M6i) ---- */

typedef struct MoreCtx {
	Pp *pp;
	PpLine *lines;
	long n;
	long buf_i;                /* shared cursor: more CONSUMES */
	Code *st;
	const char *base_dir;
} MoreCtx;

static const char *head_of(Pp *pp, const char *text, long *idx)
{
	PpTokVec *tk = blcc_arena_alloc(&pp->c->arena,
	    sizeof(PpTokVec));
	long k;
	tk->v = 0;
	tk->n = 0;
	tk->cap = 0;
	pp_tokenize(pp->c, text, tk);
	for (k = 0; k < tk->n; k++)
		if (!pp_is_ws(tk->v[k])) {
			*idx = k;
			return tk->v[k];
		}
	*idx = -1;
	return 0;
}

static int more_fn(void *arg, PpItVec *dst)
{
	MoreCtx *m = (MoreCtx *)arg;
	while (1) {
		long hi = -1;
		const char *head;
		PpTokVec tk;
		long k;
		if (m->buf_i + 1 >= m->n)
			return 0;
		m->buf_i++;
		tk.v = 0;
		tk.n = 0;
		tk.cap = 0;
		pp_tokenize(m->pp->c, m->lines[m->buf_i].text, &tk);
		for (k = 0; k < tk.n; k++)
			if (!pp_is_ws(tk.v[k])) {
				hi = k;
				head = tk.v[k];
				break;
			}
		if (hi >= 0 && strcmp(head, "#") == 0) {
			/* a directive there is EXECUTED, contributes
			 * nothing, and its #if/#else decide which lines
			 * are in the argument at all (page_alloc.c) */
			if (directive(m->pp, m->st, m->base_dir,
			    m->lines[m->buf_i].origin, &tk, hi))
				return -1;
			continue;
		}
		if (all_active(m->pp)) {
			for (k = 0; k < tk.n; k++)
				pp_iv_push(m->pp->c, dst, tk.v[k], 0,
				    0);
			return 1;
		}
	}
}

static const char *peek_fn(void *arg)
{
	MoreCtx *m = (MoreCtx *)arg;
	long j = m->buf_i + 1;
	while (j < m->n) {
		long hi = -1;
		const char *head = head_of(m->pp, m->lines[j].text,
		    &hi);
		(void)hi;
		if (head != 0 && strcmp(head, "#") == 0)
			return 0;              /* p_ppdir measured */
		if (head != 0)
			return head;
		j++;                           /* blanks do not stop it */
	}
	return 0;
}

/* ---- the defined pass (both spellings, defs snapshot per pass) ---- */

static int defined_pass(Pp *pp, const char *path, long ln,
                        const char **toks, long i0, long n,
                        PpTokVec *out)
{
	long i = i0;
	while (i < n) {
		if (strcmp(toks[i], "defined") == 0) {
			long j = pp_skip_ws(toks, n, i + 1);
			if (j < n && strcmp(toks[j], "(") == 0) {
				long k = pp_skip_ws(toks, n, j + 1);
				if (k < n && pp_is_id(toks[k])) {
					long c = pp_skip_ws(toks, n,
					    k + 1);
					if (c < n
					    && strcmp(toks[c], ")")
					    == 0) {
						pp_tv_push(pp->c, out,
						    pp_def_get(
						        &pp->defs,
						        toks[k])
						    ? "1" : "0");
						i = c + 1;
						continue;
					}
				}
				i++;
				continue;
			}
			if (j < n && pp_is_id(toks[j])) {
				pp_tv_push(pp->c, out,
				    pp_def_get(&pp->defs, toks[j])
				    ? "1" : "0");
				i = j + 1;
				continue;
			}
			return pp_err(pp, path, ln, "defined",
			    "'defined' with no macro name after it");
		}
		pp_tv_push(pp->c, out, toks[i]);
		i++;
	}
	return 0;
}

/* ---- _eval: defined pass, expand(protect=1), pass, eval ---- */

int pp_eval_directive(Pp *pp, const char *path, long ln,
                      PpTokVec *v, long i0, long *taken_out)
{
	PpTokVec a, b, d;
	long taken = 0;
	a.v = 0;
	a.n = 0;
	a.cap = 0;
	b.v = 0;
	b.n = 0;
	b.cap = 0;
	d.v = 0;
	d.n = 0;
	d.cap = 0;
	if (defined_pass(pp, path, ln, v->v, i0, v->n, &a))
		return 2;
	if (pp_expand(pp, &a, 0, path, ln, 0, 0, 0, 0, 1, &b))
		return 2;
	if (defined_pass(pp, path, ln, b.v, 0, b.n, &d))
		return 2;
	if (pp_eval_tokens(pp->c, d.v, d.n, path, ln, &taken))
		return 2;
	*taken_out = taken;
	return 0;
}

/* ---- str.strip() clone (era text tiers of #error/#warning/#pragma) ---- */

static const char *lsw(const char *s)
{
	char cs[2];
	cs[1] = '\0';
	for (; *s; s++) {
		cs[0] = *s;
		if (!pp_is_ws(cs))
			break;
	}
	return s;
}

static const char *strip_of(BlccCtx *c, const char *s)
{
	size_t l;
	const char *a = lsw(s);
	char *r;
	l = strlen(a);
	while (l > 0) {
		char cs[2];
		cs[0] = a[l - 1];
		cs[1] = '\0';
		if (!pp_is_ws(cs))
			break;
		l--;
	}
	r = blcc_arena_alloc(&c->arena, l + 1);
	{
		size_t i;
		for (i = 0; i < l; i++)
			r[i] = a[i];
		r[l] = '\0';
	}
	return r;
}

/* ---- #line ---- */

static int is_digits(const char *s)
{
	if (*s == '\0')
		return 0;
	for (; *s; s++)
		if (*s < '0' || *s > '9')
			return 0;
	return 1;
}

static long ltonum(const char *s)
{
	long v = 0;
	for (; *s; s++)
		v = v * 10 + (*s - '0');
	return v;
}

static int do_line(Pp *pp, Code *st, long ln, PpTokVec *toks, long i0)
{
	const char *t[2];
	long have = 0, i;
	for (i = i0; i < toks->n && have < 2; i++)
		if (!pp_is_ws(toks->v[i]))
			t[have++] = toks->v[i];
	if (have == 0 || !is_digits(t[0]))
		return pp_err(pp, st->label, ln,
		    pp_text_of(pp->c, toks->v, i0, toks->n),
		    "#line needs a line number");
	st->forced = ltonum(t[0]);
	if (have > 1) {
		size_t l = strlen(t[1]);
		if (!(t[1][0] == '"' && t[1][l - 1] == '"'))
			return pp_err(pp, st->label, ln, t[1],
			    "#line file name must be a string literal");
		st->label = blcc_arena_strdup(&pp->c->arena, t[1] + 1,
		    l - 2);              /* RAW face (R10) */
	}
	return 0;
}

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

static int do_define(Pp *pp, const char *path, long ln, PpTokVec *toks,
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

static int do_undef(Pp *pp, const char *path, long ln, PpTokVec *toks,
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

/* ---- the directive dispatch (era _directive, law for law) ---- */

static int directive(Pp *pp, Code *st, const char *base_dir, long ln,
                     PpTokVec *toks, long i0)
{
	BlccCtx *c = pp->c;
	const char *label = st->label;
	long wi = -1, i;
	const char *word_raw = 0;
	const char *word;
	long rest_i;
	long parent;
	for (i = i0 + 1; i < toks->n; i++)
		if (!pp_is_ws(toks->v[i])) {
			wi = i;
			word_raw = toks->v[i];
			break;
		}
	if (wi < 0)
		return 0;                          /* null directive */
	while (*word_raw == '#')
		word_raw++;
	word = word_raw;
	rest_i = pp_skip_ws(toks->v, toks->n, wi + 1);
	parent = pp->n_cond ? pp->cond_v[pp->n_cond - 1].taken : 1;
	if (strcmp(word, "ifdef") == 0
	    || strcmp(word, "ifndef") == 0) {
		const char *name = rest_i < toks->n ? toks->v[rest_i]
		    : "";
		int notp = word[2] == 'n';  /* era ifn-prefix: i-f-N */
		int exists;
		long taken;
		if (!pp_is_id(name))
			return pp_err(pp, label, ln,
			    pp_text_of(c, toks->v, rest_i, toks->n),
			    notp ? "#ifndef needs one macro name"
			        : "#ifdef needs one macro name");
		exists = pp_def_get(&pp->defs, name) != 0;
		taken = parent && (notp ? !exists : exists);
		cond_push(pp, parent, taken, taken);
		co_push(pp, label, ln);
		return 0;
	}
	if (strcmp(word, "if") == 0) {
		long taken = 0;
		if (parent
		    && pp_eval_directive(pp, label, ln, toks, rest_i,
		        &taken))
			return 2;
		cond_push(pp, parent, taken, taken);
		co_push(pp, label, ln);
		return 0;
	}
	if (strcmp(word, "elif") == 0) {
		PpCond e;
		long ntaken = 0;
		if (pp->n_cond <= pp_cond_base(pp))
			return pp_err(pp, label, ln, "#elif",
			    "#elif without #if");
		if (pp->cond_v[pp->n_cond - 1].parent
		    && !pp->cond_v[pp->n_cond - 1].any) {
			if (pp_eval_directive(pp, label, ln, toks,
			    rest_i, &ntaken))
				return 2;
		}
		e = pp->cond_v[pp->n_cond - 1];
		e.taken = ntaken;
		e.any = e.any || ntaken;
		pp->cond_v[pp->n_cond - 1] = e;
		return 0;
	}
	if (strcmp(word, "else") == 0) {
		PpCond e;
		long taken;
		if (pp->n_cond <= pp_cond_base(pp))
			return pp_err(pp, label, ln, "#else",
			    "#else without #ifdef/#ifndef/#if");
		e = cond_pop(pp);
		taken = e.parent && !e.any;
		cond_push(pp, e.parent, taken, e.any || taken);
		return 0;
	}
	if (strcmp(word, "endif") == 0) {
		if (pp->n_cond <= pp_cond_base(pp))
			return pp_err(pp, label, ln, "#endif",
			    "#endif without #ifdef/#ifndef/#if");
		pp->n_cond--;
		pp->n_co--;
		return 0;
	}
	if (pp->n_cond > 0 && !pp->cond_v[pp->n_cond - 1].taken)
		return 0;                          /* inactive: silence */
	if (strcmp(word, "include") == 0)
		return pp_include_line(pp, label, ln, toks, rest_i,
		    base_dir);
	if (strcmp(word, "define") == 0)
		return do_define(pp, label, ln, toks, rest_i,
		    pp_scat(c, "#define ",
		        pp_text_of(c, toks->v, rest_i, toks->n)), 0);
	if (strcmp(word, "undef") == 0)
		return do_undef(pp, label, ln, toks, rest_i,
		    "#undef needs one macro name",
		    pp_text_of(c, toks->v, rest_i, toks->n));
	if (strcmp(word, "error") == 0) {
		const char *msg = strip_of(c,
		    pp_text_of(c, toks->v, rest_i, toks->n));
		return pp_err(pp, label, ln, msg,
		    pp_scat(c, "#error ", msg));
	}
	if (strcmp(word, "warning") == 0) {
		pp_warn(pp, label, ln, strip_of(c,
		    pp_text_of(c, toks->v, rest_i, toks->n)));
		return 0;
	}
	if (strcmp(word, "line") == 0)
		return do_line(pp, st, ln, toks, rest_i);
	if (strcmp(word, "pragma") == 0) {
		const char *text = strip_of(c,
		    pp_text_of(c, toks->v, rest_i, toks->n));
		if (pp->opts->emit_pragmas)
			pp_tv_push(c, &pp->out,
			    pp_scat(c, "#pragma ", text));
		return 0;
	}
	return pp_err(pp, label, ln, pp_scat(c, "#", word),
	    "unsupported preprocessor directive (M1 supports #include, "
	    "#define, #undef, #if/#ifdef/#ifndef/#elif/#else/#endif, "
	    "#line, #error, #warning, #pragma; #include_next is "
	    "deferred)");
}

/* ---- the CLI tier: -D/-U operands ride the directive readers ---- */

static int tok_unterminated(const char *t)
{
	size_t l = strlen(t);
	if (l == 0 || (t[0] != '"' && t[0] != '\''))
		return 0;
	return !(l >= 2 && t[l - 1] == t[0]);
}

static int apply_cli(Pp *pp)
{
	BlccCtx *c = pp->c;
	long k;
	for (k = 0; k < pp->opts->n_du; k++) {
		const char *op = pp->opts->du_op[k];
		const char *arg = pp->opts->du_arg[k];
		size_t l = strlen(arg), eol = l, q;
		const char *head;
		PpTokVec tk, mg;
		long j;
		tk.v = 0;
		tk.n = 0;
		tk.cap = 0;
		mg.v = 0;
		mg.n = 0;
		mg.cap = 0;
		/* era surrogate tier: argv BYTES in C — unreachable,
		 * the disclosed non-port (no corpus operand has one) */
		for (q = 0; q < l; q++)
			if (arg[q] == '\n' || arg[q] == '\r') {
				eol = q;
				break;
			}
		head = blcc_arena_strdup(&c->arena, arg, eol);
		if (strcmp(op, "U") == 0) {
			pp_tokenize(c, head, &tk);
			if (pp_merge_id_runs(pp, tk.v, tk.n,
			    "<command-line>", 1, &mg))
				return 2;
			if (do_undef(pp, "<command-line>", 1, &mg, 0,
			    "-U needs an identifier", arg))
				return 2;
			continue;
		}
		{
			const char *text;
			const char *eq = 0;
			for (q = 0; q < eol; q++)
				if (head[q] == '=') {
					eq = head + q;
					break;
				}
			if (eq != 0)
				text = pp_scat(c,
				    pp_scat(c,
				        blcc_arena_strdup(&c->arena,
				            head, (size_t)(eq - head)),
				        " "),
				    eq + 1);
			else if (eol < l)
				text = pp_scat(c, head, " ");
			else
				text = pp_scat(c, head, " 1");
			pp_tokenize(c, text, &tk);
			if (pp_merge_id_runs(pp, tk.v, tk.n,
			    "<command-line>", 1, &mg))
				return 2;
			for (j = 0; j < mg.n; j++)
				if (tok_unterminated(mg.v[j]))
					pp_warn(pp, "<command-line>",
					    1,
					    pp_scat(c,
					        pp_scat(c,
					            "missing terminating ",
					            mg.v[j][0] == '"'
					            ? "\"" : "'"),
					        " character"));
			j = pp_skip_ws(mg.v, mg.n, 0);
			if (j + 1 < mg.n
			    && strcmp(mg.v[j + 1], "\\") == 0)
				return pp_err(pp, "<command-line>", 1,
				    pp_scat(c, "-D ", arg),
				    "-D needs an identifier");
			if (do_define(pp, "<command-line>", 1, &mg, 0,
			    pp_scat(c, "-D ", arg),
			    "-D needs an identifier"))
				return 2;
		}
	}
	return 0;
}

/* ---- the per-file machine (era _process) ---- */

int pp_process_file(Pp *pp, const char *path, const char *content,
                    const char *base_dir)
{
	BlccCtx *c = pp->c;
	Code st;
	PpLine *lines;
	long nl, i = 0;
	if (pp->n_base == pp->cap_base) {
		long nc = pp->cap_base ? pp->cap_base * 2 : 16;
		long *v = blcc_arena_alloc(&c->arena,
		    (size_t)nc * sizeof(long));
		long z;
		for (z = 0; z < pp->n_base; z++)
			v[z] = pp->base_v[z];
		pp->base_v = v;
		pp->cap_base = nc;
	}
	pp->base_v[pp->n_base++] = pp->n_cond;   /* this file's floor */
	pp_tv_push(c, &pp->stack, path);
	st.label = pp_spell(c, path);
	st.forced = -1;
	pp_lines(c, content, &lines, &nl);
	while (i < nl) {
		long ln = st.forced >= 0 ? st.forced
		    : lines[i].origin;
		PpTokVec tk;
		long hi = -1, k;
		if (st.forced >= 0)
			st.forced += 1;
		pp->cur_file = st.label;
		tk.v = 0;
		tk.n = 0;
		tk.cap = 0;
		pp_tokenize(c, lines[i].text, &tk);
		for (k = 0; k < tk.n; k++)
			if (!pp_is_ws(tk.v[k])) {
				hi = k;
				break;
			}
		if (hi >= 0 && strcmp(tk.v[hi], "#") == 0) {
			if (directive(pp, &st, base_dir, ln, &tk, hi))
				return 2;
			i++;
			continue;
		}
		if (!all_active(pp)) {
			i++;
			continue;
		}
		{ /* active code line: expand, consuming further lines
		     * while an argument list is unterminated (R2) */
			MoreCtx mc;
			PpTokVec exp;
			mc.pp = pp;
			mc.lines = lines;
			mc.n = nl;
			mc.buf_i = i;
			mc.st = &st;
			mc.base_dir = base_dir;
			exp.v = 0;
			exp.n = 0;
			exp.cap = 0;
			if (pp_expand(pp, &tk, 0, st.label, ln,
			    more_fn, &mc, peek_fn, &mc, 0, &exp))
				return 2;
			pp_tv_push(c, &pp->out,
			    pp_emit_join(c, exp.v, exp.n));
			i = mc.buf_i + 1;
		}
	}
	if (pp->n_cond > pp_cond_base(pp)) {
		PpCondOpen co = pp->co_v[pp->n_co - 1];
		return pp_err(pp, co.label, co.line, "#if",
		    "unterminated #if at end of file (M1 drops the GA "
		    "lenient-EOF posture)");
	}
	pp->stack.n--;
	pp->n_base--;
	return 0;
}

/* ---- the public run (era preprocess_file/preprocess_text) ---- */

int blcc_pp_run(BlccCtx *c, const BlccPpOpts *opts, const char *path,
                char ***lines_out, int *n_lines, BlccPpDep **deps,
                int *n_deps)
{
	Pp pp;
	long len, i;
	int found;
	const char *content;
	const char *dir = "";
	size_t pl = strlen(path);
	pp.c = c;
	pp.opts = opts;
	pp.out.v = 0;
	pp.out.n = 0;
	pp.out.cap = 0;
	pp.stack.v = 0;
	pp.stack.n = 0;
	pp.stack.cap = 0;
	pp.dep_keys.v = 0;
	pp.dep_keys.n = 0;
	pp.dep_keys.cap = 0;
	pp.deps.v = 0;
	pp.deps.n = 0;
	pp.deps.cap = 0;
	pp.counter = 0;
	pp.budget = 0;
	pp.main_file = path;
	pp.cur_file = "<input>";           /* era _cur_file seed */
	pp.base_v = 0;
	pp.n_base = 0;
	pp.cap_base = 0;
	pp.cond_v = 0;
	pp.n_cond = 0;
	pp.cap_cond = 0;
	pp.co_v = 0;
	pp.n_co = 0;
	pp.cap_co = 0;
	pp.rc = 0;
	pp_defs_init(c, &pp.defs);
	for (i = (long)pl; i > 0; i--)
		if (path[i - 1] == '/') {
			dir = blcc_arena_strdup(&c->arena, path,
			    (size_t)i);
			break;
		}
	content = pp_read_file(c, path, &len, &found);
	if (!found) {
		pp_err(&pp, path, 1, path,
		    "cannot read input file (No such file or "
		    "directory)");
		return 2;
	}
	pp_builtins(&pp, (opts->std && *opts->std) ? opts->std
	    : "gnu17");
	if (pp.rc)
		return 2;
	if (apply_cli(&pp))
		return 2;
	for (i = 0; i < opts->n_preincl; i++) {
		const char *operand = pp_scat(c, "\"",
		    pp_scat(c, opts->preincl[i], "\""));
		if (pp_include(&pp, path, 1, operand, ".", 1))
			return 2;
	}
	if (pp_process_file(&pp, path, content, dir))
		return 2;
	/* gcc's -E stream ENDS at the last content line + one \n
	 * (F-X12): drop the trailing blank run, top level only */
	while (pp.out.n > 0 && strcmp(pp.out.v[pp.out.n - 1], "") == 0)
		pp.out.n--;
	if (pp.rc)
		return 2;
	*lines_out = (char **)pp.out.v;
	*n_lines = (int)pp.out.n;
	*deps = pp.deps.v;
	*n_deps = (int)pp.deps.n;
	return 0;
}

/* ---- the ppdefs dump face (test (b): one-for-one vs builtins) ---- */

static const char *kind_face(int k)
{
	static const char *F[] = { "S", "L", "F", "B", "C", "T", "M",
		"A", "P" };
	return F[k];
}

static void put_hex(char *dst, const char *s, long *p)
{
	static const char *D = "0123456789abcdef";
	size_t i, l = strlen(s);
	for (i = 0; i < l; i++) {
		unsigned char b = (unsigned char)s[i];
		dst[*p] = D[b >> 4];
		dst[*p + 1] = D[b & 15];
		*p += 2;
	}
}

int blcc_pp_dump_defs(BlccCtx *c, const char *std)
{
	static BlccPpOpts o;
	Pp pp;
	PpMacro **arr;
	long count = 0, b, i, j;
	o.std = std;
	pp.c = c;
	pp.opts = &o;
	pp.out.v = 0;
	pp.out.n = 0;
	pp.out.cap = 0;
	pp.stack.v = 0;
	pp.stack.n = 0;
	pp.stack.cap = 0;
	pp.dep_keys.v = 0;
	pp.dep_keys.n = 0;
	pp.dep_keys.cap = 0;
	pp.deps.v = 0;
	pp.deps.n = 0;
	pp.deps.cap = 0;
	pp.counter = 0;
	pp.budget = 0;
	pp.main_file = "(pp)";
	pp.cur_file = "(pp)";
	pp.base_v = 0;
	pp.n_base = 0;
	pp.cap_base = 0;
	pp.cond_v = 0;
	pp.n_cond = 0;
	pp.cap_cond = 0;
	pp.co_v = 0;
	pp.n_co = 0;
	pp.cap_co = 0;
	pp.rc = 0;
	pp_defs_init(c, &pp.defs);
	pp_builtins(&pp, (std && *std) ? std : "gnu17");
	if (pp.rc)
		return 2;
	for (b = 0; b < pp.defs.nb; b++) {
		PpMacro *m = pp.defs.bucket[b];
		while (m != 0) {
			count++;
			m = m->next;
		}
	}
	arr = blcc_arena_alloc(&c->arena, (size_t)count * sizeof(PpMacro *));
	{
		long k = 0;
		for (b = 0; b < pp.defs.nb; b++) {
			PpMacro *m = pp.defs.bucket[b];
			while (m) {
				arr[k++] = m;
				m = m->next;
			}
		}
	}
	for (i = 1; i < count; i++) {       /* insertion sort by name */
		PpMacro *m = arr[i];
		j = i - 1;
		while (j >= 0 && strcmp(arr[j]->name, m->name) > 0) {
			arr[j + 1] = arr[j];
			j--;
		}
		arr[j + 1] = m;
	}
	for (i = 0; i < count; i++) {
		PpMacro *m = arr[i];
		size_t capl = 4;
		long p = 0;
		char *line;
		for (j = 0; j < m->n_params; j++)
			capl += strlen(m->params[j]) * 2;
		for (j = 0; j < m->n_body; j++)
			capl += strlen(m->body[j]) * 2;
		capl += strlen(m->name) * 2 + 64;
		line = blcc_arena_alloc(&c->arena, capl);
		put_hex(line, m->name, &p);
		line[p++] = ' ';
		{
			const char *kf = kind_face(m->kind);
			line[p++] = kf[0];
		}
		line[p++] = ' ';
		if (m->params == 0) {
			line[p++] = 'N';
		} else {
			long q;
			for (q = 0; q < m->n_params; q++) {
				if (q > 0) {
					line[p++] = '0';
					line[p++] = '1';
				}
				put_hex(line, m->params[q], &p);
			}
		}
		line[p++] = ' ';
		for (j = 0; j < m->n_body; j++) {
			if (j > 0) {
				line[p++] = '0';
				line[p++] = '1';
			}
			put_hex(line, m->body[j], &p);
		}
		line[p++] = '\n';
		line[p] = '\0';
		sh_write(1, line, p);
	}
	return 0;
}
