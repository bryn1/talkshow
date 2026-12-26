/*
 * reason: C unit harness (test-file class, 600-line hygiene cap; ONE C
 * test binary per c/Makefile is the T1 pinned seam — §3 C-SKELETON row).
 * c/src/test_main.c — the C-side unit harness of the blcc C engine
 * (M8 T1 skeleton; EXTENDED at T2 for the FOUNDATION modules — its own
 * header named it "Every later T-wave extends this harness for its own
 * module", so this edit is the pinned seam, not a new mechanism).
 * Linked against main.o rebuilt with -Dmain=blcc_skel_main (see
 * c/Makefile), so the pinned version face and the usage rc law are
 * checked IN-PROCESS. Its exit code IS the verdict: 0 green, 1 with
 * the FAIL lines printed. `diag` mode emits the §8 pair (pinned
 * byte-exact by tests/test_c_rewrite_foundation.py against the era
 * DiagError oracle) and exits 0; `ice` mode allocates past the arena
 * cap and must HALT: rc 2 with the §4.1 ICE line (never reaches the
 * FAIL print below).
 *
 * DEV-HOST TEST FURNITURE (T1 law): this file is the only c/ source
 * carrying the libc face — stdio for the FAIL print, and below it the
 * dev-host definitions of the §4.8 sh_* functions (the T2 link seam
 * until c/selfhost/shim.c lands at T12, §4.8 row). It is never linked
 * into c/build/blcc and never joins the files.lst self-host manifest;
 * the product c/ sources stay inside the §4.9 subset because of it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "blcc/blcc.h"

/* The main.o seam (link law: c/Makefile test_main rule). */
const char *blcc_version(void);
int blcc_skel_main(int argc, char **argv);

static int fails;

#define CHECK(cond)                                                      \
	do {                                                           \
		if (!(cond)) {                                         \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
			       #cond);                               \
			fails++;                                       \
		}                                                      \
	} while (0)

/* ---- §4.8 sh_* dev-host definitions (the T2 link seam) ---------------- */

static int halt_mode;      /* `ice` mode: sh_exit really exits, rc=code  */
static long exit_seen = -1; /* default mode: the halt contract is CHECKd */
static char diagcap[8192]; /* every fd-2 write, for byte-law CHECKs      */
static size_t diagcap_n;

long sh_write(long fd, const void *buf, long n)
{
	if (fd == 2) {
		if (diagcap_n + (size_t)n < sizeof(diagcap)) {
			memcpy(diagcap + diagcap_n, buf, (size_t)n);
			diagcap_n += (size_t)n;
		}
		fwrite(buf, 1, (size_t)n, stderr);
	}
	return n;
}

void sh_exit(long code)
{
	exit_seen = code;
	if (halt_mode) {
		exit((int)code);
	}
}

long sh_open(const char *path, long flags, long mode)
{
	return open(path, (int)flags, (int)(mode & 07777));
}

long sh_read(long fd, void *buf, long n)
{
	return read((int)fd, buf, (size_t)n);
}

long sh_lseek(long fd, long off, long w)
{
	return lseek((int)fd, off, (int)w);
}

long sh_close(long fd)
{
	return close((int)fd);
}

long sh_unlink(const char *path)
{
	return unlink(path);
}

/* ---- the §8 diagnostic pair (`diag` mode = the pinned byte face) ------ */

#define DIAG_LEX  "k.c:12:5: lex: expected ';', found '='"
#define DIAG_SEMA "t.c:1:2: sema: cannot define the builtin 'strlen' in " \
                  "LINK mode (\u00a76), found '<eof>'"

static void emit_diag_pair(BlccCtx *c)
{
	blcc_diag(c, "lex", "k.c", 12, 5, "=", "expected ';'");
	blcc_diag(c, "sema", "t.c", 1, 2, "<eof>",
	          "cannot define the builtin '%s' in LINK mode (\u00a76)",
	          "strlen");
}

/* ---- T2 FOUNDATION CHECKs --------------------------------------------- */

static long slab[32];   /* the arena bases: long arrays are 8-aligned   */
static long eslab[2];   /* 16-byte arena for the exhaustion contract    */
static long slab2[64];
static long slab3[64];
static long slab4[64];

static void foundation_checks(void)
{
	BlccCtx ctx;
	BlccCtx x2;
	char *p1, *p2, *sd;

	/* (a) ctx + arena ownership: no dealloc API exists; two blocks
	 * never share bytes; everything lives inside the caller's slab. */
	blcc_ctx_init(&ctx, slab, sizeof(slab));
	CHECK(ctx.rc == 0 && ctx.diag_seen == 0);
	p1 = blcc_arena_alloc(&ctx.arena, 24);
	p2 = blcc_arena_alloc(&ctx.arena, 40);
	CHECK(p1 != 0 && p2 != 0);
	CHECK(p2 >= p1 + 24); /* second owner of one allocation: impossible */
	memset(p1, 1, 24);
	memset(p2, 2, 40);    /* disjoint and writable */
	sd = blcc_arena_strdup(&ctx.arena, "hi", 2);
	CHECK(sd[0] == 'h' && sd[1] == 'i' && sd[2] == 0);
	CHECK(sd >= (char *)slab && sd < (char *)slab + sizeof(slab));

	/* (a2) §4.1 ICE-diag+halt on exhaustion (recorded by the stub;
	 * the true halt face is `ice` mode below). */
	{
		size_t before = diagcap_n;
		char *cur0;
		void *bad;
		exit_seen = -1;
		blcc_ctx_init(&x2, eslab, sizeof(eslab));
		cur0 = x2.arena.cur;
		bad = blcc_arena_alloc(&x2.arena, 64);
		CHECK(bad == 0);
		CHECK(exit_seen == 2); /* rc 2 tier of the rc law 0/2/3 */
		CHECK(x2.arena.cur == cur0); /* the arena consumed NOTHING */
		CHECK(strncmp(diagcap + before,
			"blcc:0:0: arena: internal compiler error, found "
			"'BlccArena: arena exhausted'\n",
			strlen("blcc:0:0: arena: internal compiler error, found "
			       "'BlccArena: arena exhausted'\n") - 1) == 0);
	}

	/* (b) the §8 emitter, byte-law CHECK (the python leg compares the
	 * same pair against the era DiagError oracle bytes). */
	{
		BlccCtx d;
		size_t before = diagcap_n;
		blcc_ctx_init(&d, slab2, sizeof(slab2));
		emit_diag_pair(&d);
		CHECK(d.diag_seen == 1);
		CHECK(strncmp(diagcap + before, DIAG_LEX "\n" DIAG_SEMA "\n",
			strlen(DIAG_LEX "\n" DIAG_SEMA "\n") - 1) == 0);
	}

	/* (c) blcc_source_read: exact len, NUL at [len], arena-owned text,
	 * arena-copied path; missing file = rc 2 + `source:` diagnostic. */
	{
		BlccCtx s;
		BlccSrc src;
		const char *fp = "/tmp/blcc_t2_fixture.c";
		const char *body = "int main(void) { return 0; }\n";
		size_t before;
		FILE *f = fopen(fp, "w");
		int r;
		CHECK(f != 0);
		if (f != 0) {
			fputs(body, f);
			fclose(f);
		}
		blcc_ctx_init(&s, slab3, sizeof(slab3));
		r = blcc_source_read(&s, fp, &src);
		CHECK(r == 0 && src.len == strlen(body));
		if (r == 0) { /* only dereference a source the reader owns */
			CHECK(memcmp(src.text, body, strlen(body)) == 0);
			CHECK(src.text[src.len] == 0);
			CHECK(src.path != fp &&
			      strcmp(src.path, fp) == 0); /* copied */
			CHECK(src.text >= (char *)slab3 &&
			      src.text < (char *)slab3 + sizeof(slab3));
		}                        /* owned */
		before = diagcap_n;
		r = blcc_source_read(&s, "/tmp/blcc_t2_missing.c", &src);
		CHECK(r == 2 && s.rc == 2 && s.diag_seen == 1);
		CHECK(strncmp(diagcap + before,
			"/tmp/blcc_t2_missing.c:0:0: source: cannot open "
			"input file, found 'sh_open'\n",
			strlen("/tmp/blcc_t2_missing.c:0:0: source: cannot open "
			       "input file, found 'sh_open'\n") - 1) == 0);
		CHECK(sh_unlink(fp) == 0);
	}

	/* (d) argv: joined vs separate operands + §4.1 mode-arity law.
	 * rc law 0/2/3: every answer below is 0 or 2 — never 3, never a
	 * silent swallow (the LOUD lines name the offending operand). */
	{
		BlccCtx a;
		BlccArgv v;
		size_t before;
		int rc;
		{ /* link-one era shape: input + -o, rc 0 */
			char *x[] = {"vm.c", "-o", "vm.o"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 3, x, &v);
			CHECK(rc == 0 && v.n_ins == 1 && v.ins[0] == x[0] &&
			      v.out_path == x[2] && v.link_static == 0);
		}
		{ /* -E keeps its era shape: no -o needed */
			char *x[] = {"-E", "k.c"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 2, x, &v);
			CHECK(rc == 0 && v.pp_only == 1 && v.out_path == 0);
		}
		{ /* -c with -o; --emit-asm and -v flags ride */
			char *x[] = {"-c", "k.c", "-o", "k.o", "-v",
				     "--emit-asm"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 6, x, &v);
			CHECK(rc == 0 && v.compile_only == 1 &&
			      v.verbose == 1 && v.emit_asm == 1);
		}
		{ /* 0 inputs: LOUD "need an input file" */
			char *x[] = {"-c"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 1, x, &v);
			CHECK(rc == 2 && a.rc == 2);
			CHECK(strncmp(diagcap + before,
				"blcc: need an input file\nusage: blcc",
				strlen("blcc: need an input file\nusage: blcc"))
			      == 0);
		}
		{ /* >=2 inputs on a single-input mode: era names the extra */
			char *x[] = {"a.c", "b.c", "-o", "o"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 4, x, &v);
			CHECK(rc == 2);
			CHECK(strncmp(diagcap + before,
				"blcc: more than one input file 'b.c'\n",
				strlen("blcc: more than one input file 'b.c'\n"))
			      == 0);
		}
		{ /* -E also takes exactly ONE input (§4.1 arity) */
			char *x[] = {"-E", "a.c", "b.c"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 3, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: more than one input file 'b.c'\n",
				strlen("blcc: more than one input file 'b.c'\n"))
			      == 0);
		}
		{ /* -c without -o: era LOUD */
			char *x[] = {"-c", "a.c"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 2, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: -c needs -o <output>\n",
				strlen("blcc: -c needs -o <output>\n")) == 0);
		}
		{ /* link-one keeps the era -o law */
			char *x[] = {"a.c"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 1, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: need an input file and -o <output>\n",
				strlen("blcc: need an input file and -o <output>\n"))
			      == 0);
		}
		{ /* -o is SEPARATE only, operand must not start with '-' */
			char *x[] = {"a.c", "-o", "-x"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 3, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: -o needs an output path\n",
				strlen("blcc: -o needs an output path\n")) == 0);
		}
		{ /* --link-static: ordered .o inputs, rc 0 (§4.1) */
			char *x[] = {"--link-static", "b.o", "a.o", "-o", "vm"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 5, x, &v);
			CHECK(rc == 0 && v.link_static == 1 && v.n_ins == 2 &&
			      strcmp(v.ins[0], "b.o") == 0 &&
			      strcmp(v.ins[1], "a.o") == 0); /* ORDER */
		}
		{ /* .c/.o mix is LOUD naming the offending operand */
			char *x[] = {"--link-static", "a.o", "b.c", "-o", "vm"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 5, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: --link-static accepts .o inputs only, found 'b.c'\n",
				strlen("blcc: --link-static accepts .o inputs only, found 'b.c'\n"))
			      == 0);
		}
		{ /* --link-static requires -o (§4.1 out_path law) */
			char *x[] = {"--link-static", "a.o"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 2, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: --link-static needs -o <output>\n",
				strlen("blcc: --link-static needs -o <output>\n"))
			      == 0);
		}
		{ /* joined pp spellings: all consumed, rc 0 */
			char *x[] = {"-Ix", "-isystemy", "-includez.h",
				     "-std=gnu99", "-DFOO=1", "-UBAR",
				     "-nostdinc", "-Wp,@a.d", "a.c",
				     "-o", "o"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 11, x, &v);
			CHECK(rc == 0);
		}
		{ /* separate spellings: SAME grammar, rc 0 */
			char *x[] = {"-I", "x", "-isystem", "y",
				     "-include", "z.h", "-std", "gnu99",
				     "-D", "FOO=1", "-U", "BAR",
				     "-nostdinc", "-Wp,@a.d", "a.c",
				     "-o", "o"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 17, x, &v);
			CHECK(rc == 0);
		}
		{ /* separate -D consumes even a '-'-leading operand
		     (era F-c5-B Joined-Separate law) */
			char *x[] = {"-D", "-weird", "a.c", "-o", "o"};
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 5, x, &v);
			CHECK(rc == 0);
		}
		{ /* bare -D missing operand: era names the BARE LETTER */
			char *x[] = {"-D"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 1, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: D needs an argument\n",
				strlen("blcc: D needs an argument\n")) == 0);
		}
		{ /* "-stdz" is NOT a joined -std: era chain -> LOUD */
			char *x[] = {"-stdz", "a.c"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 2, x, &v);
			CHECK(rc == 2 && strncmp(diagcap + before,
				"blcc: unknown flag '-stdz'\n",
				strlen("blcc: unknown flag '-stdz'\n")) == 0);
		}
		{ /* unknown flag LOUD, usage face follows (rc law: 2) */
			char *x[] = {"-Q", "a.c"};
			before = diagcap_n;
			blcc_ctx_init(&a, slab4, sizeof(slab4));
			rc = blcc_argv_parse(&a, 2, x, &v);
			CHECK(rc == 2 && a.rc == 2 && a.diag_seen == 0);
			CHECK(strncmp(diagcap + before,
				"blcc: unknown flag '-Q'\nusage: blcc",
				strlen("blcc: unknown flag '-Q'\nusage: blcc"))
			      == 0);
		}
	}
}

int main(int argc, char **argv)
{
	char *no_args[] = {NULL};
	char *version[] = {"blcc", "--version", NULL};
	char *compile[] = {"blcc", "-c", "x.c", "-o", "x.o", NULL};
	char *dup_version[] = {"blcc", "--version", "--version", NULL};

	if (argc > 1 && strcmp(argv[1], "diag") == 0) {
		static long dslab[64];
		BlccCtx c;
		blcc_ctx_init(&c, dslab, sizeof(dslab));
		emit_diag_pair(&c);
		return 0; /* the pair on stderr is the whole face */
	}
	if (argc > 1 && strcmp(argv[1], "ice") == 0) {
		static long isl[2];
		BlccCtx c;
		halt_mode = 1;
		blcc_ctx_init(&c, isl, sizeof(isl));
		(void)blcc_arena_alloc(&c.arena, 64);
		/* §4.1 halt contract: sh_exit never returns; reaching here
		 * means the halt is broken — fail LOUD, never a false green. */
		printf("FAIL arena did not halt\n");
		return 1;
	}

	/* The pinned face — same literal the Python-side baseline test
	 * asserts (tests/test_c_rewrite_baseline.py VERSION_STRING). */
	CHECK(strcmp(blcc_version(), "blcc 0.8.0-c-skeleton") == 0);
	CHECK(strncmp(blcc_version(), "blcc ", 5) == 0);
	/* rc law 0/2/3: --version rc 0; NO compiler stage exists, so
	 * every other invocation is LOUD usage rc 2. */
	CHECK(blcc_skel_main(2, version) == 0);
	CHECK(blcc_skel_main(1, no_args) == 2);
	CHECK(blcc_skel_main(5, compile) == 2);
	CHECK(blcc_skel_main(3, dup_version) == 2);

	/* T2 FOUNDATION (arena ownership, §8 bytes, source offsets, argv). */
	foundation_checks();

	if (fails == 0)
		printf("TEST_MAIN-OK\n");
	return fails ? 1 : 0;
}
