/*
 * c/src/pp_directives.c — the PREPROC row\'s directive law: the
 * conditional stack (conds/cond_open), #if/#elif/#else/#endif with
 * defined-pass injection (blcc/preproc.py _directive/_eval/_defined_pass;
 * M8 T4, MC 13792; split byte-faithful from preprocessor.c by the MC
 * 13792 phase-2 hygiene sweep / card 13840, DESIGN-v2 §3). `#elif`
 * evaluates its expression only while the parent is live and no branch
 * has been taken (python `and` laziness kept); `#line`/`#error`/
 * `#warning`/`#pragma` ride here too — the dispatch is ONE concern.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern long sh_write(long fd, const void *buf, long n);
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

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

/* ---- the directive dispatch (era _directive, law for law) ---- */

int pp_directive(Pp *pp, Code *st, const char *base_dir, long ln,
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
		return pp_do_define(pp, label, ln, toks, rest_i,
		    pp_scat(c, "#define ",
		        pp_text_of(c, toks->v, rest_i, toks->n)), 0);
	if (strcmp(word, "undef") == 0)
		return pp_do_undef(pp, label, ln, toks, rest_i,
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
