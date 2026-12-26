/*
 * c/src/test_pp.c — the harness's PREPROC face: the `pp`/`ppdeps`
 * modes, the dev-host clock furniture and the T4 in-process legs (HY3
 * split of c/src/test_main.c, MC 13792 phase 2 / card 13843).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/preprocessor.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/harness_int.h"

/* ---- T4 PREPROC faces (port laws: preprocessor.c/pp_*.c headers) ------- */

/* The dev-host clock furniture: the C engine has NO clock on either
 * build (disclosed port law), the harness pins __DATE__/__TIME__ via
 * -D on BOTH sides; these never answer in the differential gate. */
const char *pp_now_date(void) { return "Mon Nov  3 2025"; }
const char *pp_now_time(void) { return "11:22:33"; }

int mode_pp(int argc, char **argv, int deps_mode)
{
	static char slab[128 << 20];
	static BlccCtx c;
	static BlccPpOpts o;
	static const char *incv[64], *isyv[64], *pv[64];
	static const char *dop[256], *darg[256];
	char **lines = 0; int n_lines = 0, i, rc;
	BlccPpDep *deps = 0; int n_deps = 0;
	blcc_ctx_init(&c, slab, sizeof(slab));
	o.emit_pragmas = 1; /* the -E face (driver.py law) */
	for (i = 3; i + 1 < argc; i += 2) {
		if (strcmp(argv[i], "-I") == 0 && o.n_inc < 64)
			incv[o.n_inc++] = argv[i + 1];
		else if (strcmp(argv[i], "-isystem") == 0 && o.n_isystem < 64)
			isyv[o.n_isystem++] = argv[i + 1];
		else if (strcmp(argv[i], "-include") == 0 && o.n_preincl < 64)
			pv[o.n_preincl++] = argv[i + 1];
		else if ((strcmp(argv[i], "-D") == 0
		    || strcmp(argv[i], "-U") == 0) && o.n_du < 256) {
			dop[o.n_du] = strcmp(argv[i], "-D") == 0
			    ? "D" : "U";
			darg[o.n_du] = argv[i + 1];
			o.n_du++;
		} else if (strcmp(argv[i], "-std") == 0)
			o.std = argv[i + 1];
		else
			return 2;
	}
	o.inc = incv;
	o.isystem = isyv;
	o.preincl = pv;
	o.du_op = dop;
	o.du_arg = darg;
	rc = blcc_pp_run(&c, &o, argv[2], &lines, &n_lines, &deps,
	    &n_deps);
	if (rc != 0)
		return 2; /* the stream is LOST at rc 2 (§8 tier law) */
	if (deps_mode) {
		for (i = 0; i < n_deps; i++) {
			size_t k;
			printf("D ");
			for (k = 0; deps[i].path[k] != '\0'; k++)
				printf("%02x",
				    (unsigned char)deps[i].path[k]);
			printf(" %d\n", deps[i].is_system ? 1 : 0);
		}
	} else {
		for (i = 0; i < n_lines; i++)
			printf("%s\n", lines[i]);
	}
	return 0;
}

/* ---- in-process T4 legs: the pinned macro-expansion face ---------------- */

void pp_checks(void)
{
	static char slab[4 << 20];
	static BlccPpOpts o;
	BlccCtx c;
	Pp pp;
	PpTokVec src, out;
	const char *got;
	long ev = 0;
	static const char *fb[] = { "x", "+", "1" };
	static const char *fp[] = { "x" };
	static const char *pb[] = { "a", "##", "b" };
	static const char *pp2[] = { "a", "b" };
	static const char *sb[] = { "#", "x" };
	static const char *s1[] = { "F", "(", "2", ")", "*", "F", "(",
		"3", ")" };
	static const char *s2[] = { "P", "(", "1", ",", "2", ")" };
	static const char *s3[] = { "S", "(", "hi", ")" };
	static const char *s4[] = { "V", "(", "f", ",", "x", ")" };
	static const char *s5[] = { "__COUNTER__", "__COUNTER__" };
	static const char *s6[] = { "1", "|", "2", "<<", "2" };
	static const char *vb[] = { "printf", "(", "f", ",",
		"__VA_ARGS__", ")" };
	static const char *vp[] = { "f" };

	blcc_ctx_init(&c, slab, sizeof(slab));
	pp.c = &c;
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
	pp.main_file = "t.c";
	pp.cur_file = "t.c";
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
	pp_defs_init(&c, &pp.defs);
	pp_def_put(&c, &pp.defs, pp_macro_new(&c, "F", fb, 3, fp, 1, 0,
	    "__VA_ARGS__", PP_STD, 0));
	pp_def_put(&c, &pp.defs, pp_macro_new(&c, "P", pb, 3, pp2, 2, 0,
	    "__VA_ARGS__", PP_STD, 0));
	pp_def_put(&c, &pp.defs, pp_macro_new(&c, "S", sb, 2, fp, 1, 0,
	    "__VA_ARGS__", PP_STD, 0));
	pp_def_put(&c, &pp.defs, pp_macro_new(&c, "V", vb, 6, vp, 1, 1,
	    "__VA_ARGS__", PP_STD, 0));
	pp_def_put(&c, &pp.defs, pp_macro_new(&c, "__COUNTER__", 0, 0,
	    0, 0, 0, "__VA_ARGS__", PP_COUNTER, 1));
#define PPS(a) do { src.v = a; src.n = (long)(sizeof(a) / \
	    sizeof(a[0])); out.v = 0; out.n = 0; out.cap = 0; } while (0)
	PPS(s1);
	CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
	    &out) == 0);
	got = pp_text_of(&c, out.v, 0, out.n);
	CHECK(strcmp(got, "2+1*3+1") == 0); /* rescan + substitute */
	PPS(s2);
	CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
	    &out) == 0);
	got = pp_text_of(&c, out.v, 0, out.n);
	CHECK(strcmp(got, "12") == 0);     /* paste yields ONE token */
	PPS(s3);
	CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
	    &out) == 0);
	got = pp_text_of(&c, out.v, 0, out.n);
	CHECK(strcmp(got, "\"hi\"") == 0); /* stringify escapes */
	PPS(s4);
	CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
	    &out) == 0);
	got = pp_text_of(&c, out.v, 0, out.n);
	CHECK(strcmp(got, "printf(f,x)") == 0); /* variadic tail */
	PPS(s5);
	CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
	    &out) == 0);
	got = pp_text_of(&c, out.v, 0, out.n);
	CHECK(strcmp(got, "01") == 0);    /* __COUNTER__ post-increment */
	{
		const char **e = s6;
		CHECK(pp_eval_tokens(&c, e, 5, "t.c", 1, &ev) == 0
		    && ev == 1); /* | looser than <<; truth -> ONE */
	}
	/* the generated table + hooks (loads c/data/predefines.inc from
	 * the REPO cwd — the same file the differential gate pins) */
	pp_builtins(&pp, "gnu17");
	CHECK(pp.rc == 0);
	{
		static const char *h1[] = { "__has_attribute", "(",
			"aligned", ")" };
		static const char *h2[] = { "__has_attribute", "(",
			"printf", ")" };
		static const char *h3[] = { "__has_attribute", "(",
			"definitely_not_an_attribute", ")" };
		PPS(h1);
		CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
		    &out) == 0);
		CHECK(strcmp(pp_text_of(&c, out.v, 0, out.n),
		    "1") == 0);
		PPS(h2);
		CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
		    &out) == 0);
		CHECK(strcmp(pp_text_of(&c, out.v, 0, out.n),
		    "0") == 0); /* pinned value 0 */
		PPS(h3);
		CHECK(pp_expand(&pp, &src, 0, "t.c", 1, 0, 0, 0, 0, 0,
		    &out) == 0);
		CHECK(strcmp(pp_text_of(&c, out.v, 0, out.n),
		    "0") == 0); /* unknown spells 0 */
	}
#undef PPS
}

