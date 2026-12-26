/*
 * c/src/pp_eval.c — the `#if` constant-expression evaluator: the
 * precedence-climb walk (the era pp_eval.py parser core; M8 T4,
 * MC 13792). Post-sweep face (MC 13792 phase-2 hygiene sweep / card
 * 13840 — the split this file's header SCHEDULED as
 * "pp_eval_parse/pp_eval_num", now executed with the WALK file keeping
 * the row name pp_eval.c and the literal-number model split to
 * pp_eval_num.c; DESIGN-v2 §3 PREPROC row names both): an ALREADY
 * EXPANDED token list -> truth value. Pure: no file IO, no macro
 * table.
 *
 * Model (era docstring ported): 64-bit two's complement, EVERY rank
 * 64-wide (gcc cpp computes int at 64 — `0x7fffffff + 1 < 0` is FALSE
 * here, as in cpp), so the era's (v, u, rank) _V collapses to
 * (bits, u): the ladder is (au||bu, max-rank) and every rank is 64, so
 * the rank field carried no information (disclosed reading, evidence
 * law). Comparisons/arithmetic follow the era: the COMMON signedness
 * governs; division truncates toward zero with the magnitude computed
 * in unsigned space (era rem = av - q*bv law); a byte >= 0x80 in a
 * char constant signs to negative; multichar packs bytes; undefined
 * identifiers answer 0 (R6); `&&`/`||` evaluate BOTH sides (cpp does
 * not short-circuit parse errors); `?:` merges both arms' signedness.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
static EV expr(EVP *p, long min_prec);
static EV unary(EVP *p);
static EV primary(EVP *p);

void pp_ev_err(EVP *p, const char *msg, const char *found)
{
	if (p->rc)
		return;
	blcc_diag(p->c, "pp", p->path, (int)p->line, 1, found,
	    "invalid constant-expression in #if: %s", msg);
	p->rc = 1;
}

static const char *peek(EVP *p)
{
	return p->i < p->n ? p->toks[p->i] : 0;
}

static int prec_of(const char *t) /* _PREC; -1 = not a binary op */
{
	static const char *OPS[] = { "?", "||", "&&", "|", "^", "&",
		"==", "!=", "<", ">", "<=", ">=", "<<", ">>", "+", "-",
		"*", "/", "%", 0 };
	static const long PR[] = { 0, 1, 2, 3, 4, 5, 6, 6, 7, 7, 7, 7,
		8, 8, 9, 9, 10, 10, 10 };
	long k;
	for (k = 0; OPS[k]; k++)
		if (strcmp(OPS[k], t) == 0)
			return PR[k];
	return -1;
}

static int truth(EV a)
{
	return a.v != 0;
}

EV pp_ev_zero(void)
{
	EV r;
	r.v = 0;
	r.u = 0;
	return r;
}

/* comparisons AFTER the usual arithmetic conversions (common u) */
static EV bin_cmp(EV a, EV b, const char *op)
{
	EV r;
	int eq, lt;
	int u = a.u || b.u;
	if (u) {
		unsigned long ua = (unsigned long)a.v;
		unsigned long ub = (unsigned long)b.v;
		eq = ua == ub;
		lt = ua < ub;
	} else {
		eq = a.v == b.v;
		lt = a.v < b.v;
	}
	r.u = 0;
	if (strcmp(op, "==") == 0)
		r.v = eq;
	else if (strcmp(op, "!=") == 0)
		r.v = !eq;
	else if (strcmp(op, "<") == 0)
		r.v = lt;
	else if (strcmp(op, "<=") == 0)
		r.v = lt || eq;
	else if (strcmp(op, ">") == 0)
		r.v = !lt && !eq;
	else
		r.v = !lt;                       /* >= */
	return r;
}

static EV binop(EVP *p, const char *op, EV a, EV b)
{
	EV r;
	int u = a.u || b.u;                      /* _ladder (all 64-wide) */
	unsigned long ua = (unsigned long)a.v;
	unsigned long ub = (unsigned long)b.v;
	if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0) {
		long cnt;
		r.u = a.u;                       /* era: shift keeps a's type */
		cnt = b.u ? (long)((unsigned long)b.v % 256UL)
		    : ((b.v % 256) + 256) % 256; /* era % law on negatives */
		if (strcmp(op, "<<") == 0)
			r.v = cnt >= 64 ? 0 : (long)(ua << cnt);
		else if (a.u)
			r.v = cnt >= 64 ? 0 : (long)(ua >> cnt);
		else
			r.v = cnt >= 64 ? (a.v < 0 ? -1 : 0)
			    : (a.v >> cnt);      /* arithmetic (era floor) */
		return r;
	}
	if (strcmp(op, "+") == 0) {
		r.v = (long)(ua + ub); r.u = u; return r;
	}
	if (strcmp(op, "-") == 0) {
		r.v = (long)(ua - ub); r.u = u; return r;
	}
	if (strcmp(op, "*") == 0) {
		r.v = (long)(ua * ub); r.u = u; return r;
	}
	if (strcmp(op, "/") == 0 || strcmp(op, "%") == 0) {
		unsigned long ma, mb, qm, q;
		int sa, sb;
		if (ub == 0) {
			pp_ev_err(p, "division by zero in #if",
			    pp_sp_of(p->c, p->toks, 0, p->n));
			return pp_ev_zero();
		}
		sa = u ? 0 : (a.v < 0);          /* per the CONVERTED pair */
		sb = u ? 0 : (b.v < 0);
		ma = (u || a.v >= 0) ? ua : (0UL - ua);
		mb = (u || b.v >= 0) ? ub : (0UL - ub);
		qm = ma / mb;
		q = (sa != sb) ? (0UL - qm) : qm;
		r.v = strcmp(op, "/") == 0 ? (long)q
		    : (long)(ua - q * ub);       /* era rem law */
		r.u = u;
		return r;
	}
	if (strcmp(op, "&") == 0) {
		r.v = (long)(ua & ub); r.u = u; return r;
	}
	if (strcmp(op, "|") == 0) {
		r.v = (long)(ua | ub); r.u = u; return r;
	}
	if (strcmp(op, "^") == 0) {
		r.v = (long)(ua ^ ub); r.u = u; return r;
	}
	pp_ev_err(p, "unknown operator", op);
	return pp_ev_zero();
}

static EV primary(EVP *p)
{
	EV r = pp_ev_zero();
	const char *t = peek(p);
	if (t == 0) {
		pp_ev_err(p, "the #if expression ends after a binary operator",
		    "");
		return r;
	}
	if (strcmp(t, "(") == 0) {
		EV v;
		p->i++;
		v = expr(p, 0);
		if (p->rc)
			return v;
		if (peek(p) != 0 && strcmp(peek(p), ")") == 0)
			p->i++;
		else
			pp_ev_err(p, "unbalanced parentheses", "(");
		return v;
	}
	p->i++;
	if (t[0] >= '0' && t[0] <= '9')
		return pp_ev_number(p, t);
	if (t[0] == '\'')
		return pp_ev_charc(p, t);
	if (t[0] == '"') {
		pp_ev_err(p, "string literal is not valid in a #if expression",
		    t);
		return r;
	}
	if ((t[0] >= 'a' && t[0] <= 'z') || (t[0] >= 'A' && t[0] <= 'Z')
	    || t[0] == '_')
		return pp_ev_zero();                 /* undefined identifier -> 0 */
	pp_ev_err(p, "missing binary operator before token", t);
	return r;
}

static EV unary(EVP *p)
{
	const char *t = peek(p);
	EV v;
	if (t == 0 || (strcmp(t, "+") != 0 && strcmp(t, "-") != 0
	    && strcmp(t, "~") != 0 && strcmp(t, "!") != 0))
		return primary(p);
	p->i++;
	v = unary(p);
	if (p->rc)
		return v;
	if (strcmp(t, "+") == 0)
		return v;
	if (strcmp(t, "-") == 0) {
		v.v = (long)(0UL - (unsigned long)v.v);
		return v;
	}
	if (strcmp(t, "~") == 0) {
		v.v = (long)~(unsigned long)v.v;
		return v;
	}
	v.v = v.v == 0 ? 1 : 0;
	v.u = 0;
	return v;
}

static EV expr(EVP *p, long min_prec)
{
	EV left = unary(p);
	if (p->rc)
		return left;
	for (;;) {
		const char *t = peek(p);
		long prec;
		if (t == 0)
			return left;
		prec = prec_of(t);
		if (prec < 0 || prec < min_prec)
			return left;
		p->i++;
		if (strcmp(t, "&&") == 0 || strcmp(t, "||") == 0) {
			EV right = expr(p, prec + 1);
			int ok;
			if (p->rc)
				return right;
			ok = strcmp(t, "&&") == 0
			    ? (truth(left) && truth(right))
			    : (truth(left) || truth(right));
			left.v = ok ? 1 : 0;
			left.u = 0;
			continue;
		}
		if (strcmp(t, "?") == 0) {
			EV mid, last;
			int u;
			mid = expr(p, 0);
			if (p->rc)
				return mid;
			if (peek(p) == 0 || strcmp(peek(p), ":") != 0) {
				pp_ev_err(p,
				    "missing ':' after conditional operator",
				    peek(p) ? peek(p) : "None");
				return pp_ev_zero(); /* era str(None) found face */
			}
			p->i++;
			last = expr(p, 0);
			if (p->rc)
				return last;
			u = mid.u || last.u;   /* BOTH arms merge (F-5) */
			left.v = truth(left) ? mid.v : last.v;
			left.u = u;
			continue;
		}
		{
			EV right = expr(p, prec + 1);
			if (p->rc)
				return right;
			if (prec == 6 || prec == 7)
				left = bin_cmp(left, right, t);
			else {
				left = binop(p, t, left, right);
				if (p->rc)
					return left;
			}
		}
	}
}

int pp_eval_tokens(BlccCtx *c, const char **toks, long n,
                   const char *path, long line, long *out)
{
	EVP p;
	PpTokVec keep;
	long i;
	EV v;
	keep.v = 0;
	keep.n = 0;
	keep.cap = 0;
	for (i = 0; i < n; i++)      /* _Parser: [t for t in toks if t.strip()] */
		if (!pp_is_ws(toks[i]))
			pp_tv_push(c, &keep, toks[i]);
	p.c = c;
	p.toks = keep.v;
	p.n = keep.n;
	p.i = 0;
	p.path = path;
	p.line = line;
	p.rc = 0;
	if (keep.n == 0) {
		pp_ev_err(&p, "the #if expression has no tokens", "");
		return 2;
	}
	v = expr(&p, 0);
	if (p.rc)
		return 2;
	if (p.i != p.n) {
		pp_ev_err(&p, "missing binary operator before token",
		    p.toks[p.i]);
		return 2;
	}
	*out = truth(v);
	return 0;
}
