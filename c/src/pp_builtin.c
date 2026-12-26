/*
 * c/src/pp_builtin.c — the builtin use-site hooks (the era hooks/
 * package R18/R19: __LINE__/__FILE__/__BASE_FILE__/__COUNTER__/
 * __DATE__/__TIME__/__has_attribute/_Pragma answer at the USE SITE,
 * never from a body; M8 T4, MC 13792; split byte-faithful from
 * pp_expand.c by the MC 13792 phase-2 hygiene sweep / card 13840,
 * DESIGN-v2 §3). The _Pragma arm re-enters pp_expand_items (the era
 * self->expand recursion — the ONE cursor, law restated).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

extern size_t strlen(const char *s);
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
	if (pp_collect_args(pp, cur, k, m, more, more_arg, path, line,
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

int pp_builtin_hook(Pp *pp, PpMacro *m, PpItVec *cur, long i,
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
		if (pp_expand_items(pp, &arg, 0, 0, path, line, more,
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
