/*
 * c/src/pp_text.c — pass-0/pass-1 source-text mechanics for the PREPROC
 * row (the blcc/pp_text.py + pp_tok/ + pp_expand/tokenize.py,
 * escape_string, decode_string(_raw), canon_attr laws; M8 T4, MC 13792).
 * reason: the §3 PREPROC row names exactly six .c files and one header
 * ("files not named never exist"), so this row's full text-concern (the
 * four era leaf modules) is ~450 lines here — over the 400 cap; T5 (the
 * PREPROC wave) schedules the tokenizer/serializer split.
 *
 * Byte model (disclosed non-port, evidence law): the era decodes bytes
 * utf-8-else-latin-1 and its str charclasses are codepoint-based; the C
 * port scans BYTES. ASCII and latin-1-embedded corpora answer
 * identically; a UTF-8 multi-byte run whose continuation bytes fall in
 * 0x80..0xA9 answers differently in the name/UCN classes — no corpus
 * input (M1 matrix + samples) uses one. §4.9 C-subset laws hold (no
 * libc include; strlen/strcmp are the usable library; arena-only).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s); /* §4.9(b) usable library */
extern int strcmp(const char *a, const char *b);

/* ---- byte predicates (the era charclasses, byte model) ---- */

static int in_set(const char *set, int b)
{
	while (*set) {
		if ((unsigned char)*set++ == (unsigned char)b)
			return 1;
	}
	return 0;
}

/* Python str.strip()/\s whitespace (ASCII half; unicode half = the
 * disclosed byte-model non-port above). */
static const char WS_SET[] = " \t\n\v\f\r\034\035\036\037";

int pp_is_ws(const char *t)
{
	while (*t) {
		if (!in_set(WS_SET, (unsigned char)*t++))
			return 0;
	}
	return 1;
}

static int ident_cont(int b) /* the expander is_id continuation class */
{
	return (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z')
		|| (b >= '0' && b <= '9') || b == '_';
}

static int ident_start(int b)
{
	return (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') || b == '_';
}

int pp_is_id(const char *t) /* _NAME_RE / is_id fullmatch */
{
	long i;
	if (!ident_start((unsigned char)t[0]))
		return 0;
	for (i = 1; t[i] != '\0'; i++) {
		if (!ident_cont((unsigned char)t[i]))
			return 0;
	}
	return 1;
}

int pp_is_digits(const char *s) /* str.isdigit() (ASCII, byte model) */
{
	if (s[0] == '\0')
		return 0;
	while (*s) {
		if (*s < '0' || *s > '9')
			return 0;
		s++;
	}
	return 1;
}

/* _IDENTC_RE [A-Za-z0-9_.'] — the emit_join re-lex class (note: '.' and
 * '\'' ARE constituents here, unlike the ident class). */
static int identc_emit(int b)
{
	return ident_cont(b) || ident_start(b) || b == '.' || b == '\'';
}

/* _IDRUN_TOK (CLI-operand charclass, F-X05): [A-Za-z0-9_$] or byte
 * >= 0xAA (era codepoint class restated at byte rank). */
static int idrun_byte(int b)
{
	return ident_cont(b) || ident_start(b) || b == '$' || b >= 0xAA;
}

static int idrun_all(const char *t)
{
	if (t[0] == '\0')
		return 0;
	while (*t) {
		if (!idrun_byte((unsigned char)*t++))
			return 0;
	}
	return 1;
}

static int is_hexc(int b)
{
	return (b >= '0' && b <= '9') || (b >= 'a' && b <= 'f')
		|| (b >= 'A' && b <= 'F');
}

static long hexval(int b)
{
	if (b <= '9')
		return b - '0';
	return (b & 0xF) + 9;
}

/* ---- arena string + vector mechanics (the one allocation law) ---- */

const char *pp_scat(BlccCtx *c, const char *a, const char *b)
{
	size_t la = strlen(a), lb = strlen(b);
	char *r = blcc_arena_alloc(&c->arena, la + lb + 1);
	size_t i;
	for (i = 0; i < la; i++)
		r[i] = a[i];
	for (i = 0; i < lb; i++)
		r[la + i] = b[i];
	r[la + lb] = '\0';
	return r;
}

char *pp_ltoa(BlccCtx *c, long v)
{
	unsigned long u = (unsigned long)v;
	char buf[24];
	long nd = 0;
	int neg = 0;
	size_t n;
	char *out;
	long i;
	if (v < 0) {
		neg = 1;
		u = 0UL - u;
	}
	buf[nd++] = (char)('0' + (u % 10UL));
	while (u >= 10UL) {
		u /= 10UL;
		buf[nd++] = (char)('0' + (u % 10UL));
	}
	n = (size_t)nd + (size_t)neg + 1;
	out = blcc_arena_alloc(&c->arena, n);
	i = 0;
	if (neg)
		out[i++] = '-';
	while (nd > 0)
		out[i++] = buf[--nd];          /* buf holds the digits
		                                * reversed */
	out[i] = '\0';
	return out;
}

static void grow_tv(BlccCtx *c, PpTokVec *a)
{
	long ncap = a->cap ? a->cap * 2 : 8;
	const char **nv = blcc_arena_alloc(&c->arena,
	    (size_t)ncap * sizeof(const char *));
	long i;
	for (i = 0; i < a->n; i++)
		nv[i] = a->v[i];
	a->v = nv;
	a->cap = ncap;
}

void pp_tv_push(BlccCtx *c, PpTokVec *a, const char *s)
{
	if (a->n == a->cap)
		grow_tv(c, a);
	a->v[a->n] = s;
	a->n++;
}

void pp_tv_take(BlccCtx *c, PpTokVec *a, const char **v, long n)
{
	long i;
	while (a->cap < a->n + n)
		grow_tv(c, a);
	for (i = 0; i < n; i++)
		a->v[a->n + i] = v[i];
	a->n += n;
}

void pp_iv_push(BlccCtx *c, PpItVec *a, const char *tok,
                const char **ex, long nex)
{
	if (a->n == a->cap) {
		long ncap = a->cap ? a->cap * 2 : 8;
		PpItem *nv = blcc_arena_alloc(&c->arena,
		    (size_t)ncap * sizeof(PpItem));
		long i;
		for (i = 0; i < a->n; i++) {
			nv[i].tok = a->v[i].tok;
			nv[i].ex = a->v[i].ex;
			nv[i].nex = a->v[i].nex;
		}
		a->v = nv;
		a->cap = ncap;
	}
	a->v[a->n].tok = tok;
	a->v[a->n].ex = ex;
	a->v[a->n].nex = nex;
	a->n++;
}

char *pp_text_of(BlccCtx *c, const char **v, long i, long n) /* "".join */
{
	size_t total = 1, p = 0;
	long k;
	char *out;
	for (k = i; k < n; k++)
		total += strlen(v[k]);
	out = blcc_arena_alloc(&c->arena, total);
	for (k = i; k < n; k++) {
		size_t l = strlen(v[k]), j;
		for (j = 0; j < l; j++)
			out[p++] = v[k][j];
	}
	out[p] = '\0';
	return out;
}

char *pp_sp_of(BlccCtx *c, const char **v, long i, long n) /* " ".join */
{
	size_t total = 1, p = 0;
	long k;
	char *out;
	for (k = i; k < n; k++)
		total += strlen(v[k]) + 1;
	out = blcc_arena_alloc(&c->arena, total);
	for (k = i; k < n; k++) {
		size_t l = strlen(v[k]), j;
		if (k > i)
			out[p++] = ' ';
		for (j = 0; j < l; j++)
			out[p++] = v[k][j];
	}
	out[p] = '\0';
	return out;
}

long pp_skip_ws(const char **v, long n, long i)
{
	while (i < n && pp_is_ws(v[i]))
		i++;
	return i;
}

/* ---- tokenize (pp_expand/tokenize.py _CHUNK_RE, first-match order) ---- */

static const char *OPS[] = {
	"<<=", ">>=", "...", "->", "++", "--", "<<", ">>", "&&", "||",
	"==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", "%=", "&=",
	"^=", "|=", "##", 0
};

void pp_tokenize(BlccCtx *c, const char *text, PpTokVec *out)
{
	long i = 0, n = (long)strlen(text);
	while (i < n) {
		int b = (unsigned char)text[i];
		long j = i;
		if (b == '"' || b == '\'') {
			j++;
			while (j < n && (unsigned char)text[j] != b) {
				if ((unsigned char)text[j] == '\\' && j + 1 < n)
					j += 2;
				else
					j++;
			}
			if (j < n)
				j++;
		} else if (ident_start(b)) {
			j++;
			while (j < n && ident_cont((unsigned char)text[j]))
				j++;
		} else if (b >= '0' && b <= '9') {
			while (j < n && (ident_cont((unsigned char)text[j])
			    || text[j] == '.'))
				j++;
		} else if (in_set(WS_SET, b)) {
			while (j < n && in_set(WS_SET, (unsigned char)text[j]))
				j++;
		} else {
			const char **op;
			for (op = OPS; *op; op++) {
				const char *o = *op;
				long k = 0, l = (long)strlen(o);
				int fits = 1;
				for (k = 0; k < l; k++) {
					if (i + k >= n || text[i + k] != o[k]) {
						fits = 0;
						break;
					}
				}
				if (fits) {
					j = i + l;
					break;
				}
			}
			if (j == i)
				j = i + 1;              /* final "." = any char */
		}
		pp_tv_push(c, out, blcc_arena_strdup(&c->arena, text + i,
		    (size_t)(j - i)));
		i = j;
	}
}

/* ---- pass 0 splice + pass 1 comment strip (pp_text.py _splice/
 * _strip_comments: backslash-newline joins logical lines, EVERY segment
 * that ends in a backslash loses that one char, a block comment becomes
 * ONE space carried across logical lines, strings opaque, "//" drops
 * the rest). ---- */

static int ends_bs(const char *s)
{
	size_t l = strlen(s);
	return l > 0 && s[l - 1] == '\\';
}

static char *join_segs(BlccCtx *c, char **segs, long ns)
{
	size_t total = 1, p = 0;
	long k;
	char *out;
	for (k = 0; k < ns; k++)
		total += strlen(segs[k]);
	out = blcc_arena_alloc(&c->arena, total);
	for (k = 0; k < ns; k++) {
		size_t l = strlen(segs[k]), j;
		for (j = 0; j < l; j++)
			out[p++] = segs[k][j];
	}
	out[p] = '\0';
	return out;
}

int pp_lines(BlccCtx *c, const char *text, PpLine **out, long *n_out)
{
	BlccArena *a = &c->arena;
	char **raw;
	long np = 1, i, nl = 0;
	PpLine *lines;
	int in_block = 0;
	const char *p;

	for (p = text; *p != '\0'; p++)
		if (*p == '\n')
			np++;
	raw = blcc_arena_alloc(a, (size_t)np * sizeof(char *));
	p = text;
	for (i = 0; i < np; i++) {
		const char *q = p;
		while (*q != '\0' && *q != '\n')
			q++;
		raw[i] = blcc_arena_strdup(a, p, (size_t)(q - p));
		p = *q != '\0' ? q + 1 : q;
	}
	lines = blcc_arena_alloc(a, (size_t)np * sizeof(PpLine));
	i = 0;
	while (i < np) {
		long start = i, k;
		char **segs;
		long ns = 0;
		char *flat, *buf;
		size_t fn, bp = 0, fp = 0;
		while (ends_bs(raw[i]) && i + 1 < np)
			i++;
		segs = blcc_arena_alloc(a, (size_t)(i - start + 1)
		    * sizeof(char *));
		for (k = start; k <= i; k++) {
			size_t l = strlen(raw[k]);
			if (ends_bs(raw[k]))
				l--;
			segs[ns++] = blcc_arena_strdup(a, raw[k], l);
		}
		flat = join_segs(c, segs, ns);
		fn = strlen(flat);
		buf = blcc_arena_alloc(a, fn + 1);
		while (fp < fn) {
			if (in_block) {
				long f = -1;
				size_t q;
				for (q = fp; q + 1 < fn; q++) {
					if (flat[q] == '*' && flat[q + 1] == '/') {
						f = (long)q;
						break;
					}
				}
				if (f < 0)
					fp = fn;
				else {
					in_block = 0;
					fp = (size_t)f + 2;
					buf[bp++] = ' ';
				}
				continue;
			}
			if (flat[fp] == '/' && fp + 1 < fn && flat[fp + 1] == '*') {
				in_block = 1;
				fp += 2;
				buf[bp++] = ' ';
				continue;
			}
			if (flat[fp] == '/' && fp + 1 < fn && flat[fp + 1] == '/')
				break;
			if (flat[fp] == '"' || flat[fp] == '\'') {
				int q = (unsigned char)flat[fp];
				size_t j = fp + 1, e;
				while (j < fn && (unsigned char)flat[j] != q) {
					if (flat[j] == '\\' && j + 1 < fn)
						j += 2;
					else
						j++;
				}
				e = j + 1 <= fn ? j + 1 : fn;
				while (fp < e)
					buf[bp++] = flat[fp++];
				continue;
			}
			buf[bp++] = flat[fp++];
		}
		buf[bp] = '\0';
		lines[nl].text = buf;
		lines[nl].origin = start + 1;
		nl++;
		i++;
	}
	*out = lines;
	*n_out = nl;
	return 0;
}

/* ---- the -E serializer (_emit_join F-X20 + _ucn_spell + _spell) ---- */

static const char *MERGE2[] = {
	"<<=", ">>=", "...", "->", "++", "--", "<<", ">>", "&&", "||",
	"==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", "%=", "&=",
	"^=", "|=", 0
};

static const char *ucn_spell(BlccCtx *c, const char *tok)
{
	size_t l = strlen(tok), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l * 10 + 1);
	size_t i = 0;
	if (l == 0 || tok[0] == '"' || tok[0] == '\'')
		return tok;
	while (i < l) {
		int b = (unsigned char)tok[i];
		if (tok[i] == '\\' && i + 1 < l && tok[i + 1] == 'u'
		    && i + 6 <= l && is_hexc((unsigned char)tok[i + 2])
		    && is_hexc((unsigned char)tok[i + 3])
		    && is_hexc((unsigned char)tok[i + 4])
		    && is_hexc((unsigned char)tok[i + 5])) {
			long k;
			out[p++] = '\\'; out[p++] = 'U';
			out[p++] = '0'; out[p++] = '0';
			out[p++] = '0'; out[p++] = '0';
			for (k = 0; k < 4; k++) {
				char h = tok[i + 2 + k];
				out[p++] = (char)(h >= 'A' ? h + 32 : h);
			}
			i += 6;
			continue;
		}
		if (tok[i] == '\\' && i + 1 < l && tok[i + 1] == 'U'
		    && i + 10 <= l) {
			long k, okh = 1;
			for (k = 0; k < 8; k++)
				if (!is_hexc((unsigned char)tok[i + 2 + k]))
					okh = 0;
			if (okh) {
				out[p++] = '\\'; out[p++] = 'U';
				for (k = 0; k < 8; k++) {
					char h = tok[i + 2 + k];
					out[p++] = (char)(h >= 'A' ? h + 32 : h);
				}
				i += 10;
				continue;
			}
		}
		if (b >= 0xAA) {           /* era: ord(c) >= 0xAA -> \U000000xx */
			static const char HEXD[] = "0123456789abcdef";
			out[p++] = '\\'; out[p++] = 'U';
			out[p++] = '0'; out[p++] = '0';
			out[p++] = '0'; out[p++] = '0';
			out[p++] = '0'; out[p++] = '0';
			out[p++] = HEXD[(b >> 4) & 0xF];
			out[p++] = HEXD[b & 0xF];
			i++;
			continue;
		}
		out[p++] = tok[i++];
	}
	out[p] = '\0';
	return out;
}

char *pp_emit_join(BlccCtx *c, const char **toks, long n)
{
	size_t cap = 1;
	char *out;
	size_t p = 0;
	long k;
	const char *prev = 0;
	for (k = 0; k < n; k++)
		cap += strlen(toks[k]) * 10 + 2;
	out = blcc_arena_alloc(&c->arena, cap);
	for (k = 0; k < n; k++) {
		const char *b = toks[k];
		if (prev != 0) {
			size_t la = strlen(prev), lb = strlen(b);
			int a = (unsigned char)prev[la - 1];
			int f = (unsigned char)b[0];
			if (la > 0 && lb > 0 && !in_set(WS_SET, a)
			    && !in_set(WS_SET, f)) {
				int need = 0;
				const char **op;
				if (identc_emit(a) && identc_emit(f))
					need = 1;
				for (op = MERGE2; *op && !need; op++) {
					if ((unsigned char)(*op)[0] == a
					    && (unsigned char)(*op)[1] == f)
						need = 1;
				}
				if (!need && ((a == '/' && f == '*')
				    || (a == '*' && f == '/')
				    || (a == '/' && f == '/')))
					need = 1;
				if (need)
					out[p++] = ' ';
			}
		}
		{
			const char *s = ucn_spell(c, b);
			size_t l = strlen(s), j;
			for (j = 0; j < l; j++)
				out[p++] = s[j];
		}
		prev = b;
	}
	out[p] = '\0';
	return out;
}

const char *pp_spell(BlccCtx *c, const char *path) /* _spell: leading ./
 * dropped, the dot eats its whole slash run; everything else raw */
{
	while (path[0] == '.' && path[1] == '/') {
		path += 2;
		while (path[0] == '/')
			path++;
	}
	(void)c;
	return path;
}

/* ---- CLI-operand identifier-run merger (_merge_id_runs, F-X05) ---- */

static long ucn_cp(const char *tok) /* code point, or -1 not a UCN */
{
	long want, n = 0;
	if (tok[0] != 'u' && tok[0] != 'U')
		return -1;
	while (is_hexc((unsigned char)tok[1 + n]))
		n++;
	want = tok[0] == 'U' ? 8 : 4;
	if (n < want)
		return -1;
	{
		long cp = 0, k;
		for (k = 0; k < want; k++)
			cp = cp * 16 + hexval((unsigned char)tok[1 + k]);
		return cp;
	}
}

/* glued_ucn LOUD law: a syntactically complete UCN below U+00A0 is not
 * a valid identifier UCN — loud both sides (F-X05). */
static int loud_ucn(Pp *pp, const char *path, long ln, const char *nxt,
                    long cp)
{
	static const char HEXD[] = "0123456789abcdef";
	char msgbuf[48];
	size_t mp = 0;
	long k;
	msgbuf[mp++] = '\\'; msgbuf[mp++] = 'U';
	for (k = 28; k >= 0; k -= 4)
		msgbuf[mp++] = HEXD[(cp >> k) & 0xF];
	msgbuf[mp] = '\0';
	return pp_err(pp, path, ln, pp_scat(pp->c, "\\", nxt),
	    pp_scat(pp->c, blcc_arena_strdup(&pp->c->arena, msgbuf, mp),
	        " is not a valid universal character"));
}

int pp_merge_id_runs(Pp *pp, const char **toks, long n,
                     const char *path, long ln, PpTokVec *out)
{
	BlccCtx *c = pp->c;
	long i = 0;
	while (i < n) {
		const char *t = toks[i];
		const char *run;
		if (pp_is_ws(t) || (strcmp(t, "\\") != 0 && !idrun_all(t))) {
			pp_tv_push(c, out, t);
			i++;
			continue;
		}
		if (strcmp(t, "\\") == 0) {
			long cp = i + 1 < n ? ucn_cp(toks[i + 1]) : -1;
			if (cp < 0) {
				pp_tv_push(c, out, t);
				i++;
				continue;
			}
			if (cp < 0xA0)
				return loud_ucn(pp, path, ln, toks[i + 1], cp);
			run = pp_scat(c, "\\", toks[i + 1]);
			i += 2;
		} else {
			run = t;
			i++;
		}
		while (i < n && !pp_is_ws(toks[i])) {
			if (strcmp(toks[i], "\\") == 0) {
				long cp = i + 1 < n ? ucn_cp(toks[i + 1]) : -1;
				if (cp < 0)
					break;
				if (cp < 0xA0)
					return loud_ucn(pp, path, ln,
					    toks[i + 1], cp);
				run = pp_scat(c, run,
				    pp_scat(c, "\\", toks[i + 1]));
				i += 2;
				continue;
			}
			if (idrun_all(toks[i])) {
				run = pp_scat(c, run, toks[i]);
				i++;
				continue;
			}
			break;
		}
		pp_tv_push(c, out, run);
	}
	return 0;
}

/* ---- string helpers (escape/decode laws) ---- */

char *pp_escape_string(BlccCtx *c, const char *s)
{
	size_t l = strlen(s), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l * 2 + 3);
	size_t i;
	out[p++] = '"';
	for (i = 0; i < l; i++) {
		if (s[i] == '\\' || s[i] == '"')
			out[p++] = '\\';
		out[p++] = s[i];
	}
	out[p++] = '"';
	out[p] = '\0';
	return out;
}

char *pp_decode_string_raw(BlccCtx *c, const char *tok)
{
	size_t l = strlen(tok), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l * 2 + 1);
	size_t i;
	for (i = 0; i < l; i++) {
		if (tok[i] == '"' || tok[i] == '\\')
			out[p++] = '\\';
		out[p++] = tok[i];
	}
	out[p] = '\0';
	return out;
}

char *pp_decode_string(BlccCtx *c, const char *tok) /* only \" \\ \n \t
 * decode (era pragma re-emission law); \\x stays */
{
	size_t l = strlen(tok), p = 0;
	char *out = blcc_arena_alloc(&c->arena, l + 1);
	size_t b = 0, e = l;
	if (l >= 2 && tok[0] == '"' && tok[l - 1] == '"') {
		b = 1;
		e = l - 1;
	}
	while (b < e) {
		if (tok[b] == '\\' && b + 1 < e) {
			char nx = tok[b + 1];
			if (nx == 'n')
				out[p++] = '\n';
			else if (nx == 't')
				out[p++] = '\t';
			else if (nx == '\\' || nx == '"')
				out[p++] = nx;
			else {
				out[p++] = '\\';
				out[p++] = nx;
			}
			b += 2;
			continue;
		}
		out[p++] = tok[b++];
	}
	out[p] = '\0';
	return out;
}

const char *pp_canon_attr(BlccCtx *c, const char *name)
{
	size_t l = strlen(name);
	while (l > 2 && name[0] == '_' && name[l - 1] == '_') {
		name += 1;
		l -= 2;
	}
	return blcc_arena_strdup(&c->arena, name, l);
}
