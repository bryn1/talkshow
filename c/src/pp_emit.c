/*
 * c/src/pp_emit.c — the -E serializer + the CLI-operand identifier-run
 * merger (the era _emit_join F-X20 + _ucn_spell + _spell byte law and
 * the F-X05 _merge_id_runs operand law; M8 T4, MC 13792; split
 * byte-faithful from pp_text.c by the MC 13792 phase-2 hygiene sweep /
 * card 13840, DESIGN-v2 §3). ONE emission law: adjacent MERGE2 puncts
 * re-lex as one token; UCNs re-spell at 4/8 digits.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s); /* §4.9(b) usable library */
extern int strcmp(const char *a, const char *b);
/* _IDENTC_RE [A-Za-z0-9_.'] — the emit_join re-lex class (note: '.' and
 * '\'' ARE constituents here, unlike the ident class). */
static int identc_emit(int b)
{
	return pp_ident_cont(b) || pp_ident_start(b) || b == '.' || b == '\'';
}

/* _IDRUN_TOK (CLI-operand charclass, F-X05): [A-Za-z0-9_$] or byte
 * >= 0xAA (era codepoint class restated at byte rank). */
static int idrun_byte(int b)
{
	return pp_ident_cont(b) || pp_ident_start(b) || b == '$' || b >= 0xAA;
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
			if (la > 0 && lb > 0 && !pp_in_set(WS_SET, a)
			    && !pp_in_set(WS_SET, f)) {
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

