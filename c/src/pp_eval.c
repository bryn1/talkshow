/*
 * c/src/pp_eval.c — the `#if` constant-expression evaluator (the
 * blcc/pp_eval.py law; M8 T4, MC 13792). Concern unchanged: an ALREADY
 * EXPANDED token list -> truth value. Pure: no file IO, no macro table.
 * reason: one concern (the era pp_eval port); the precedence/climb
 * tables and the literal-number model are inseparable from the walk;
 * the MC 13792 sweep schedules the split into pp_eval_parse/pp_eval_num
 * as T5 follow-up work.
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

typedef struct EV { long v; int u; } EV;

typedef struct EVP {
	BlccCtx *c;
	const char **toks;
	long n, i;
	const char *path;
	long line;
	int rc;
} EVP;

static EV expr(EVP *p, long min_prec);
static EV unary(EVP *p);
static EV primary(EVP *p);

static void perr(EVP *p, const char *msg, const char *found)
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

static int is_hexe(int b)
{
	return (b >= '0' && b <= '9') || (b >= 'a' && b <= 'f')
		|| (b >= 'A' && b <= 'F');
}

static long hexe(int b)
{
	if (b <= '9')
		return b - '0';
	return (b & 0xF) + 9;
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

static EV zero(void)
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
			perr(p, "division by zero in #if",
			    pp_sp_of(p->c, p->toks, 0, p->n));
			return zero();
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
	perr(p, "unknown operator", op);
	return zero();
}

/* era _number: suffix walk, base by prefix, 64-bit wrap with the
 * decimal too-loud row (hex/oct/bin wrap silently — gcc cpp probe). */
static EV number(EVP *p, const char *raw)
{
	EV r = zero();
	long j = (long)strlen(raw);
	long lcount = 0, k, base = 10;
	int u = 0, bad = 0, overflow = 0;
	unsigned long v = 0;
	const char *body;
	while (j > 0) {
		char c = raw[j - 1];
		if (c != 'u' && c != 'U' && c != 'l' && c != 'L')
			break;
		if (c == 'u' || c == 'U') {
			if (u) {
				perr(p, "bad integer suffix", raw);
				return r;
			}
			u = 1;
		} else {
			lcount++;
			if (lcount > 2) {
				perr(p, "bad integer suffix", raw);
				return r;
			}
		}
		j--;
	}
	body = blcc_arena_strdup(&p->c->arena, raw, (size_t)j);
	if (j == 0)
		bad = 1;
	else if (j >= 2 && body[0] == '0' && (body[1] == 'x' || body[1] == 'X'))
		base = 16;
	else if (j >= 2 && body[0] == '0' && (body[1] == 'b' || body[1] == 'B'))
		base = 2;
	else if (j > 1 && body[0] == '0')
		base = 8;
	else
		base = 10;
	{
		long start = base == 10 ? 0 : (base == 8 ? 1 : 2);
		if (base != 10 && j <= 2)
			bad = 1;                 /* "0x"/"0b": no payload */
		for (k = start; !bad && k < j; k++) {
			char c = body[k];
			int d;
			if (c >= '0' && c <= '9')
				d = c - '0';
			else if (c >= 'a' && c <= 'f')
				d = c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				d = c - 'A' + 10;
			else
				d = 99;
			if (d >= base)
				bad = 1;
			else if (base != 10)
				v = v * (unsigned long)base
				    + (unsigned long)d;
			else {
				if (v > (~0UL - (unsigned long)d) / 10UL)
					overflow = 1;
				v = v * 10UL + (unsigned long)d;
			}
		}
	}
	if (bad) {
		perr(p, "invalid pp-number", raw);
		return r;
	}
	if (overflow) {
		perr(p, "integer constant is too large for its type", raw);
		return r;
	}
	if (!u && v > 0x7FFFFFFFFFFFFFFFUL)
		u = 1;                         /* too big for signed 64 */
	r.v = (long)v;
	r.u = u;
	return r;
}

/* era _char: bytes_ law; a single byte >= 0x80 signs (gcc '\xff'==-1);
 * multi packs v = v<<8|b (pack streaming — era's exact loop reduced to
 * its low-64 effect). */
static EV charc(EVP *p, const char *raw)
{
	EV r = zero();
	BlccCtx *c = p->c;
	size_t l = strlen(raw);
	const char *body;
	size_t bl, i = 0;
	long nb = 0;
	unsigned long pack = 0, first = 0;
	body = blcc_arena_strdup(&c->arena, raw + 1,
	    (l >= 2 && raw[l - 1] == '\'') ? l - 2 : l - 1);
	bl = strlen(body);
	if (bl == 0) {
		perr(p, "empty character constant", raw);
		return r;
	}
	while (i < bl) {
		unsigned long byte;
		if (body[i] != '\\') {
			byte = (unsigned char)body[i];
			i++;
			if (nb == 0)
				first = byte;
			pack = (pack << 8) | (byte & 0xFFUL);
			nb++;
			continue;
		}
		i++;
		if (i >= bl) {
			perr(p, "unterminated escape in character constant",
			    raw);
			return r;
		}
		{
			char e = body[i];
			int esc = -1;
			if (e == 'n') esc = 10;
			else if (e == 't') esc = 9;
			else if (e == 'r') esc = 13;
			else if (e == 'a') esc = 7;
			else if (e == 'b') esc = 8;
			else if (e == 'f') esc = 12;
			else if (e == 'v') esc = 11;
			else if (e == '\\') esc = 92;
			else if (e == '\'') esc = 39;
			else if (e == '"') esc = 34;
			else if (e == '?') esc = 63;
			if (esc >= 0) {
				i++;
				byte = (unsigned long)esc;
			} else if (e == 'x') {
				size_t q = i + 1;
				unsigned long val = 0;
				while (q < bl && is_hexe((unsigned char)body[q])) {
					val = val * 16UL
					    + (unsigned long)hexe(body[q]);
					q++;
				}
				if (q == i + 1) {
					perr(p, "\\x needs a hex digit", raw);
					return r;
				}
				i = q;
				byte = val & 0xFFUL;
			} else if (e >= '0' && e <= '7') {
				size_t q = i;
				unsigned long val = 0;
				while (q < bl && q - i < 3 && body[q] >= '0'
				    && body[q] <= '7') {
					val = val * 8UL
					    + (unsigned long)(body[q] - '0');
					q++;
				}
				i = q;
				byte = val & 0xFFUL;
			} else {
				char fnd[3];
				fnd[0] = '\\';
				fnd[1] = e;
				fnd[2] = '\0';
				perr(p, "unknown escape",
				    blcc_arena_strdup(&c->arena, fnd, 2));
				return r;
			}
			if (nb == 0)
				first = byte;
			pack = (pack << 8) | (byte & 0xFFUL);
			nb++;
		}
	}
	if (nb == 1) {
		r.v = first < 0x80UL ? (long)first : (long)first - 0x100;
		return r;
	}
	r.v = (long)pack;
	return r;
}

static EV primary(EVP *p)
{
	EV r = zero();
	const char *t = peek(p);
	if (t == 0) {
		perr(p, "the #if expression ends after a binary operator",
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
			perr(p, "unbalanced parentheses", "(");
		return v;
	}
	p->i++;
	if (t[0] >= '0' && t[0] <= '9')
		return number(p, t);
	if (t[0] == '\'')
		return charc(p, t);
	if (t[0] == '"') {
		perr(p, "string literal is not valid in a #if expression",
		    t);
		return r;
	}
	if ((t[0] >= 'a' && t[0] <= 'z') || (t[0] >= 'A' && t[0] <= 'Z')
	    || t[0] == '_')
		return zero();                 /* undefined identifier -> 0 */
	perr(p, "missing binary operator before token", t);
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
				perr(p,
				    "missing ':' after conditional operator",
				    peek(p) ? peek(p) : "None");
				return zero(); /* era str(None) found face */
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
		perr(&p, "the #if expression has no tokens", "");
		return 2;
	}
	v = expr(&p, 0);
	if (p.rc)
		return 2;
	if (p.i != p.n) {
		perr(&p, "missing binary operator before token",
		    p.toks[p.i]);
		return 2;
	}
	*out = truth(v);
	return 0;
}
