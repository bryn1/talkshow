/*
 * c/src/preprocessor.c — the PREPROC row's per-file state machine +
 * the §8 channels (blcc/preproc.py: peek()/more() buffering, the
 * active-stream stack, the cond floor and the run driver; M8 T4,
 * MC 13792). Post-sweep face (MC 13792 phase-2 hygiene sweep / card
 * 13840 — the cursor-threading split THIS file\'s header SCHEDULED,
 * now executed, DESIGN-v2 §3 PREPROC row names all files): directive
 * law in pp_directives.c, the #define/#undef readers in pp_define.c,
 * the predefines dump face in pp_dump.c. The -D/-U operands ride the
 * SAME directive readers as their in-source spellings (libcpp
 * synthetic-line law, MC 12456/12458/12465 — the surrogate tier is
 * argv-bytes unreachable in C, a disclosed non-port); the stream is
 * BUFFERED: an rc-2 run loses stdout, warnings already streamed stay
 * (§8 tier law); conditional directives run EVEN in inactive regions,
 * everything else is silent there.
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
			if (pp_directive(m->pp, m->st, m->base_dir,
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
			if (pp_do_undef(pp, "<command-line>", 1, &mg, 0,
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
			if (pp_do_define(pp, "<command-line>", 1, &mg, 0,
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
			if (pp_directive(pp, &st, base_dir, ln, &tk, hi))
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
