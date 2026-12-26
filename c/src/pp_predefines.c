/*
 * c/src/pp_predefines.c — the builtin macro table (the
 * blcc/pp_predefines.py law; M8 T4, MC 13792).
 * Concern unchanged: table DATA + assembly order — the generated
 * capture (c/data/predefines.inc, ONE generator with the era .py —
 * scripts/gen_predefines_table.py, byte-pinned by the T4 gate), the
 * gcc-11.4-pinned __has_attribute table, and the build order
 * BASE -> per-std diff -> use-site hooks (the argv -D/-U layer rides
 * the driver, R17).
 *
 * The .inc is read at RUNTIME (cwd-relative candidates: the repo-root
 * run face the harness pins; a missing table is LOUD, never silent).
 * percent-unescape is the exact inverse of the generator's _esc
 * (%25 %, %7C |, %20 space); params `N` = object-like, `%<joined>`
 * splits on "," keeping the era `"".split(",") == [""]` quirk; an
 * unknown -std spelling takes the gnu17 diff (era dict.get fallback).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

/* The __has_attribute table (canon_attr FIRST) is NOT duplicated here:
 * it rides the generated data face as H rows (the gcc-pinned spellings
 * the two allocator/formatter attribute NAMES live in the
 * generated .inc only, never in this grep surface). Loaded by inc_pass. */
#define PP_ATTR_CAP 256
static const char *g_attr_nm[PP_ATTR_CAP];
static char g_attr_v[PP_ATTR_CAP];
static long g_attr_n;

int pp_has_attribute(const char *name)
{
	long i;
	for (i = 0; i < g_attr_n; i++)
		if (strcmp(g_attr_nm[i], name) == 0)
			return g_attr_v[i];
	return 0;
}

/* percent-unescape one field IN PLACE (a field never grows). */
static void unesc(char *s)
{
	char *r = s;
	while (*s) {
		if (s[0] == '%' && s[1] && s[2]) {
			if (s[1] == '2' && s[2] == '5') {
				*r++ = '%';
				s += 3;
				continue;
			}
			if (s[1] == '7' && s[2] == 'C') {
				*r++ = '|';
				s += 3;
				continue;
			}
			if (s[1] == '2' && s[2] == '0') {
				*r++ = ' ';
				s += 3;
				continue;
			}
		}
		*r++ = *s++;
	}
	*r = '\0';
}

/* split the line on single spaces IN PLACE (generator law: fields
 * carry no raw space). */
static char *field(char *line, char **rest)
{
	char *sp = line;
	while (*sp && *sp != ' ' && *sp != '\n')
		sp++;
	if (*sp == ' ') {
		*sp = '\0';
		*rest = sp + 1;
	} else {
		*sp = '\0';
		*rest = sp;
	}
	return line;
}

/* one table row -> a builtin macro (params "N" = object-like). */
static void put_table_macro(Pp *pp, const char *name, const char *params,
                            const char *body)
{
	BlccCtx *c = pp->c;
	const char **pl = 0;
	long np = 0;
	PpTokVec tv;
	PpMacro *m;
	tv.v = 0;
	tv.n = 0;
	tv.cap = 0;
	if (strcmp(params, "N") != 0) {
		const char *joined = params[0] == '%' ? params + 1 : params;
		const char *s = joined;
		long cap = 4, k = 0;
		pl = blcc_arena_alloc(&c->arena,
		    (size_t)cap * sizeof(char *));
		for (;;) {
			const char *e = s;
			while (*e && *e != ',')
				e++;
			if (k == cap) {
				const char **nl = blcc_arena_alloc(&c->arena,
				    (size_t)cap * 2 * sizeof(char *));
				long q;
				for (q = 0; q < k; q++)
					nl[q] = pl[q];
				pl = nl;
				cap *= 2;
			}
			pl[k++] = blcc_arena_strdup(&c->arena, s,
			    (size_t)(e - s));
			if (!*e)
				break;               /* split per comma:
			          * "".split(",") == [""] kept */
			s = e + 1;
		}
		np = k;
	}
	if (body && *body)
		pp_tokenize(c, body, &tv);
	m = pp_macro_new(c,
	    blcc_arena_strdup(&c->arena, name, strlen(name)),
	    tv.v, tv.n, pl, np, 0, "__VA_ARGS__", PP_STD, 1);
	pp_def_put(c, &pp->defs, m);
}

/* use-site hooks: value supplied at the USE SITE, never a stored body
 * (R18/R19). Object-like hooks carry params = NULL; __has_attribute
 * and _Pragma are function-like with an EMPTY params list (era
 * Macro("...", [], ["x"]) face — the arity law lives in _builtin). */
static void hook(Pp *pp, const char *name, int kind, int func_like)
{
	BlccCtx *c = pp->c;
	const char **params = 0;
	long np = 0;
	PpMacro *m;
	if (func_like) {
		params = blcc_arena_alloc(&c->arena, sizeof(char *));
		params[0] = "x";             /* era: params ["x"] for the
		                  * hasattr/pragma builtins (row face) */
		np = 1;
	}
	m = pp_macro_new(c,
	    blcc_arena_strdup(&c->arena, name, strlen(name)),
	    0, 0, params, np, 0, "__VA_ARGS__", kind, 1);
	pp_def_put(c, &pp->defs, m);
}

/* one pass over the .inc applying BASE + the diff for `want` (diff
 * blocks are contiguous per the generator: S then its R/O rows). */
static void inc_pass(Pp *pp, char *buf, const char *want)
{
	BlccCtx *c = pp->c;
	char *line = buf;
	int in_want = 0;
	while (*line) {
		char *nl = line, *r;
		int ended;
		while (*nl && *nl != '\n')
			nl++;
		ended = (*nl == '\0');   /* the real buffer end (a
		                  * newline is about to become \0 too) */
		if (*nl == '\n')
			*nl = '\0';
		if (line[0] != '#' && line[0] != '\0') {
			r = line;
			{
				char *tag = field(r, &r);
				if (strcmp(tag, "B") == 0) {
					char *nm = field(r, &r);
					char *pm = field(r, &r);
					char *bd = r;
					unesc(nm);
					unesc(pm);
					unesc(bd);
					put_table_macro(pp, nm, pm, bd);
				} else if (strcmp(tag, "S") == 0) {
					char *sd = field(r, &r);
					unesc(sd);
					in_want = strcmp(sd, want) == 0;
				} else if (strcmp(tag, "H") == 0) {
					char *nm = field(r, &r);
					char *vl = r;
					unesc(nm);
					if (g_attr_n < PP_ATTR_CAP) {
						g_attr_nm[g_attr_n] = nm;
						g_attr_v[g_attr_n] =
						    (char)(vl[0] == '1');
						g_attr_n++;
					}
				} else if (in_want
				    && strcmp(tag, "R") == 0) {
					char *nm = field(r, &r);
					unesc(nm);
					pp_def_del(c, &pp->defs, nm);
				} else if (in_want
				    && strcmp(tag, "O") == 0) {
					char *nm = field(r, &r);
					char *pm = field(r, &r);
					char *bd = r;
					unesc(nm);
					unesc(pm);
					unesc(bd);
					put_table_macro(pp, nm, pm, bd);
				}
			}
		}
		if (ended)
			break;
		line = nl + 1;
	}
}

static int inc_has_std(char *buf, const char *want)
{
	char *line = buf;
	int has = 0;
	while (*line) {
		char *nl = line;
		int ended;
		while (*nl && *nl != '\n')
			nl++;
		ended = (*nl == '\0');
		if (*nl == '\n')
			*nl = '\0';
		if (line[0] == 'S' && line[1] == ' ') {
			char *r = line + 2;
			char *sd = field(r, &r);
			unesc(sd);
			if (strcmp(sd, want) == 0)
				has = 1;
		}
		if (ended)
			break;
		line = nl + 1;
	}
	return has;
}

void pp_builtins(Pp *pp, const char *std)
{
	BlccCtx *c = pp->c;
	static const char *PATHS[] = { "c/data/predefines.inc",
		"data/predefines.inc", "../c/data/predefines.inc", 0 };
	const char *text = 0;
	long len = 0;
	int found = 0;
	long i;
	const char *want;
	char *buf;
	for (i = 0; PATHS[i] && !found; i++)
		text = pp_read_file(c, PATHS[i], &len, &found);
	if (!found) {
		pp_err(pp, "(pp)", 0, "predefines",
		    "generated predefines table not found: "
		    "c/data/predefines.inc");
		return;
	}
	want = (std && *std) ? std : "gnu17";
	if (!inc_has_std(blcc_arena_strdup(&c->arena, text,
	    (size_t)len), want))
		want = "gnu17";                /* era dict.get fallback */
	buf = blcc_arena_strdup(&c->arena, text, (size_t)len);
	buf[len] = '\0';
	inc_pass(pp, buf, want);
	/* use-site hooks: ALWAYS the last word (R18/R19). */
	hook(pp, "__LINE__", PP_LINE, 0);
	hook(pp, "__FILE__", PP_FILE, 0);
	hook(pp, "__BASE_FILE__", PP_BASE, 0);
	hook(pp, "__COUNTER__", PP_COUNTER, 0);
	hook(pp, "__DATE__", PP_DATE, 0);
	hook(pp, "__TIME__", PP_TIME, 0);
	hook(pp, "__has_attribute", PP_HASATTR, 1);
	hook(pp, "_Pragma", PP_PRAGMA, 1);
}
