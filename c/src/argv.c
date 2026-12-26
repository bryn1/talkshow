/*
 * c/src/argv.c — operand classification of ONE blcc invocation
 * (DESIGN-v2 §4.1, M8 T2, MC 13792). The grammar is ported from
 * blcc/driver.py _parse_args with its era if-chain ORDER preserved (the
 * chain order IS the law: exact -o before exact -I before the joined
 * -I-prefix etc.); the era problem lines are verbatim ("blcc: unknown
 * flag '<a>'", "blcc: -o needs an output path", "blcc: need an input
 * file", "blcc: -c needs -o <output>", "blcc: more than one input file
 * '<tok>'", "blcc: <flag> needs an argument" — and for a bare -D/-U the
 * era names the BARE LETTER: "blcc: D needs an argument", ported as
 * observed). The --link-static lines are the NEW C-engine-only face
 * (§4.1 arity law; pinning precedent: the T1 --version face).
 *
 * Era laws ported:
 *  - -o is SEPARATE only; its operand must exist and not start with '-'.
 *  - -D/-U consume the NEXT token as the operand even when it starts
 *    with '-' (gcc Joined-Separate posture, F-c5-B: the operand rides
 *    the preproc readers; no argv-layer name check here).
 *  - pp operands (-I/-isystem/-include/-std) answer in BOTH spellings
 *    (joined "-Ipath" / separate "-I path"), validated for PRESENCE;
 *    their values are §4.3's BlccPpOpts surface, wired by the T8
 *    driver. -std value validation is the T4 predefines table's single
 *    source (STDC_VERSIONS), not an argv concern; -Wp, tokens are the
 *    depfile parse_wp grammar (T8). A bare "-stdz" stays an unknown
 *    flag exactly as the era chain leaves it.
 *  - inputs collect into the ORDERED ins[] (F2.1); per-mode arity runs
 *    after the loop (§4.1), -E precedence over -c unchanged (era
 *    checked "compile_only and not pp_only").
 * Usage channel (era): "blcc: <problem>\n" + usage on stderr, rc 2.
 * rc law 0/2/3: this module answers 0 or 2 only.
 */
#include "blcc/argv.h"

extern long sh_write(long fd, const void *buf, long n);
extern size_t strlen(const char *s); /* §4.9(b) usable library */
extern int strcmp(const char *a, const char *b);

static const char usage_text[] =
	"usage: blcc <input.c> [-o <output>] [--emit-asm] [-v]\n"
	"       blcc -E <input.c> [-D name[=tokens]] [-U name] [-I dir]\n"
	"       [-isystem dir] [-nostdinc] [-include file] [-std=X]\n"
	"       blcc -c <input.c> -o <object>\n"
	"       blcc --link-static <a.o> [...] -o <output>";

/* prefix test — the §4.9(b) usable library is strlen/strcmp only. */
static int pre(const char *s, const char *p)
{
	while (*p != 0) {
		if (*s != *p) {
			return 0;
		}
		s++;
		p++;
	}
	return 1;
}

static long argv_put(char *dst, const char *s)
{
	long n = 0;

	while (*s != 0) {
		dst[n] = *s;
		n++;
		s++;
	}
	return n;
}

/* era channel: "blcc: " m1 ['\'' tok '\''] m2 "\n" + usage "\n"; rc 2. */
static int usage_err(BlccCtx *c, const char *m1, const char *tok,
                     const char *m2)
{
	long l1 = (long)strlen(m1), l2 = (m2 != 0) ? (long)strlen(m2) : 0;
	long lt = (tok != 0) ? (long)strlen(tok) + 2 : 0;
	long total = 6 + l1 + lt + l2 + 1 + ((long)sizeof(usage_text) - 1) + 1;
	char *buf = blcc_arena_alloc(&c->arena, (size_t)(total + 1));
	char *p = buf;

	p += argv_put(p, "blcc: ");
	p += argv_put(p, m1);
	if (tok != 0) {
		*p++ = '\'';
		p += argv_put(p, tok);
		*p++ = '\'';
	}
	if (m2 != 0) {
		p += argv_put(p, m2);
	}
	*p++ = '\n';
	p += argv_put(p, usage_text);
	*p++ = '\n';
	sh_write(2, buf, (long)(p - buf));
	c->rc = 2;
	return 2;
}

static int ends_dot_o(const char *s)
{
	long l = (long)strlen(s);

	if (l < 2) {
		return 0;
	}
	return strcmp(s + l - 2, ".o") == 0;
}

int blcc_argv_parse(BlccCtx *c, int argc, char **argv, BlccArgv *out)
{
	int i = 0;

	/* out is member-initialized before the walk (the §4.9 struct law). */
	out->ins = blcc_arena_alloc(&c->arena,
		    (size_t)((long)sizeof(char *) * argc));
	out->n_ins = 0;
	out->out_path = 0;
	out->emit_asm = 0;
	out->verbose = 0;
	out->pp_only = 0;
	out->compile_only = 0;
	out->link_static = 0;

	while (i < argc) {
		const char *a = argv[i];
		if (strcmp(a, "-o") == 0) {
			i++;
			if (i >= argc || argv[i][0] == '-') {
				return usage_err(c, "-o needs an output path", 0, 0);
			}
			out->out_path = argv[i];
		} else if (strcmp(a, "--emit-asm") == 0) {
			out->emit_asm = 1;
		} else if (strcmp(a, "-v") == 0) {
			out->verbose = 1;
		} else if (strcmp(a, "-E") == 0) {
			out->pp_only = 1;
		} else if (strcmp(a, "-c") == 0) {
			out->compile_only = 1;
		} else if (strcmp(a, "--link-static") == 0) {
			out->link_static = 1; /* §4.1 NEW mode face (T2 grammar) */
		} else if (pre(a, "-Wp,")) {
			/* depfile channel: the parse_wp grammar, T8 (§4.5). */
		} else if (strcmp(a, "-nostdinc") == 0) {
			/* blcc HAS no default system dirs (era: pass). */
		} else if (strcmp(a, "-I") == 0 || strcmp(a, "-isystem") == 0
			|| strcmp(a, "-include") == 0 || strcmp(a, "-std") == 0) {
			i++;
			if (i >= argc) {
				return usage_err(c, a, 0, " needs an argument");
			}
		} else if (pre(a, "-I") || pre(a, "-isystem")
			|| pre(a, "-include") || pre(a, "-std=")) {
			/* Joined spelling: the operand tail rides the pp surface. */
		} else if (a[0] == '-' && (a[1] == 'D' || a[1] == 'U')) {
			if (strlen(a) == 2) {
				i++;
				if (i >= argc) {
					char bare[2]; /* era message names the letter */
					bare[0] = a[1];
					bare[1] = 0;
					return usage_err(c, bare, 0, " needs an argument");
				}
			}
			/* operand consumed; NO argv-layer name check (F-c5-B) */
		} else if (a[0] == '-') {
			return usage_err(c, "unknown flag ", a, 0);
		} else {
			out->ins[out->n_ins] = a;
			out->n_ins++;
		}
		i++;
	}

	if (out->n_ins == 0) {
		return usage_err(c, "need an input file", 0, 0);
	}
	if (out->compile_only && !out->pp_only && out->out_path == 0) {
		return usage_err(c, "-c needs -o <output>", 0, 0);
	}
	if (out->link_static) {
		int k = 0;
		if (out->out_path == 0) {
			return usage_err(c, "--link-static needs -o <output>", 0, 0);
		}
		while (k < out->n_ins) { /* .o-only arity law (§4.1, §7) */
			if (!ends_dot_o(out->ins[k])) {
				return usage_err(c,
					"--link-static accepts .o inputs only, found ",
					out->ins[k], 0);
			}
			k++;
		}
	} else {
		if (out->n_ins > 1) {
			return usage_err(c, "more than one input file ",
			                 out->ins[1], 0);
		}
		if (!out->pp_only && out->out_path == 0) {
			return usage_err(c, "need an input file and -o <output>",
			                 0, 0);
		}
	}
	return 0;
}
