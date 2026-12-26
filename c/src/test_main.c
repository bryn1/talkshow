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
 * T3 EXTENDS it with the LEXER-AST legs: `lex <path>`, `astkinds`,
 * `astwalk`, in-process lexer_checks()/ast_checks(). (M8 T3, MC 13792.)
 * T4 EXTENDS it with the PREPROC faces: `pp`/`ppdeps`/`ppdefs` modes +
 * in-process pp_checks(); the dev-host pp_now_date()/pp_now_time()
 * definitions live here (the product never reads a clock; §4.8 row).
 * Reason-note update: the T4 additions ride the SAME pinned seam (one
 * C test binary per c/Makefile). T5a EXTENDS it with the TYPES face:
 * `types` reads a case script on stdin and answers the differential
 * row face (M8 T5a, MC 13792 card 13831). The split that was scheduled
 * "with T5" CANNOT land inside this card (its brief pins NO new files;
 * a harness split needs its own face-file seam) — file now ~1100 lines,
 * the split stays SCHEDULED for the lead's T5-follow-up wave alongside
 * the type_layout.c split named there (coding-discipline: a reason line
 * schedules, never absolves).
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
	} else if (fd == 1) {
		fwrite(buf, 1, (size_t)n, stdout); /* T4: the ppdefs and
		    * dep faces stream on fd 1 through the product code */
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

/* ---- T3 LEXER-AST faces (port laws: lexer.c/ast.c file headers) --------- */

static BlccCtx g_lc; /* the lex-mode ctx, shared with print_tokline */

/* The serializer the python oracle leg mirrors (kind line col len imm). */
static void print_tokline(const Tok *t)
{
	unsigned long i;
	printf("%s %d %d %lu %ld ", blcc_tok_kind_name(t->kind), t->line,
	       t->col, (unsigned long)t->len, t->imm);
	for (i = 0; i < (unsigned long)t->len; i++) { printf("%02x", (unsigned char)t->text[i]); }
	if (t->kind == BLCC_TOK_STR || t->kind == BLCC_TOK_WSTR) {
		size_t vl = 0;
		char *v = blcc_lex_str_value(&g_lc, t, &vl);
		printf(" ");
		for (i = 0; v != 0 && i < vl; i++) { printf("%02x", (unsigned char)v[i]); }
	}
	if (t->kind == BLCC_TOK_INT) { printf(" %s", blcc_tok_itype(t)); }
	printf("\n");
}

static int mode_lex(const char *path)
{
	static long lslab[131072];
	BlccSrc src;
	Tok *toks = 0;
	int n = 0, i, rc;
	blcc_ctx_init(&g_lc, lslab, sizeof(lslab));
	if (blcc_source_read(&g_lc, path, &src) != 0) { printf("RC 2\n"); return 0; }
	rc = blcc_lex(&g_lc, &src, &toks, &n);
	for (i = 0; rc == 0 && i < n; i++) { print_tokline(&toks[i]); }
	printf("RC %d\n", rc); return 0;
}

/* The mirror tree the python ASTWALK_EXPECT pins (positions included). */
static BlccNode *build_mirror(BlccCtx *c)
{
	BlccNode *tu = blcc_ast_new(c, BLCC_AST_TRANSLATION_UNIT, 0, 1, 1);
	BlccNode *var, *fn, *comp, *ret, *ifn, *bin, *call;
	var = blcc_ast_new(c, BLCC_AST_VAR_DECL, 0, 1, 1);
	blcc_ast_add(c, var, blcc_ast_new(c, BLCC_AST_BUILTIN_TYPE, 0, 1, 1));
	blcc_ast_add(c, tu, var);
	fn = blcc_ast_new(c, BLCC_AST_FUNC_DECL, 0, 3, 1);
	blcc_ast_add(c, fn, blcc_ast_new(c, BLCC_AST_IDENT, 0, 3, 5));
	comp = blcc_ast_new(c, BLCC_AST_COMPOUND, 0, 3, 12);
	ret = blcc_ast_new(c, BLCC_AST_RETURN, 0, 4, 3);
	blcc_ast_add(c, ret, blcc_ast_new(c, BLCC_AST_INT_LIT, 0, 4, 10));
	blcc_ast_add(c, comp, ret);
	ifn = blcc_ast_new(c, BLCC_AST_IF, 0, 5, 3);
	bin = blcc_ast_new(c, BLCC_AST_BINARY, 0, 5, 7);
	blcc_ast_add(c, bin, blcc_ast_new(c, BLCC_AST_IDENT, 0, 5, 7));
	blcc_ast_add(c, bin, blcc_ast_new(c, BLCC_AST_INT_LIT, 0, 5, 13));
	blcc_ast_add(c, ifn, bin);
	call = blcc_ast_new(c, BLCC_AST_CALL, 0, 6, 3);
	blcc_ast_add(c, call, blcc_ast_new(c, BLCC_AST_IDENT, 0, 6, 3));
	blcc_ast_add(c, call, blcc_ast_new(c, BLCC_AST_STR_LIT, 0, 6, 8));
	blcc_ast_add(c, ifn, call);
	blcc_ast_add(c, comp, ifn);
	blcc_ast_add(c, fn, comp);
	blcc_ast_add(c, tu, fn);
	return tu;
}

static int walk_print(BlccNode *n, void *ud)
{
	(void)ud;
	printf("%s %d %d %ld\n", blcc_ast_kind_name(n->kind), n->line, n->col,
	       n->n_kids);
	return 0;
}

/* ---- in-process T3 legs (default face) ---------------------------------- */

static const int EXPK[15] = {
	BLCC_AST_TRANSLATION_UNIT, BLCC_AST_VAR_DECL, BLCC_AST_BUILTIN_TYPE,
	BLCC_AST_FUNC_DECL, BLCC_AST_IDENT, BLCC_AST_COMPOUND,
	BLCC_AST_RETURN, BLCC_AST_INT_LIT, BLCC_AST_IF, BLCC_AST_BINARY,
	BLCC_AST_IDENT, BLCC_AST_INT_LIT, BLCC_AST_CALL, BLCC_AST_IDENT,
	BLCC_AST_STR_LIT
};
static const int EXPL[15] = { 1, 1, 1, 3, 3, 3, 4, 4, 5, 5, 5, 5, 6, 6, 6 };

static int walk_seq(BlccNode *n, void *ud)
{
	long *p = (long *)ud;
	CHECK(*p < 15 && n->kind == EXPK[*p] && n->line == EXPL[*p]);
	(*p)++;
	return 0;
}

static int walk_stop(BlccNode *n, void *ud)
{
	(void)n;
	(*(long *)ud)++;
	return 7;
}

static void ast_checks(void)
{
	static long slab[8192];
	BlccCtx c;
	BlccNode *tu, *nd;
	long seen = 0, i;
	blcc_ctx_init(&c, slab, sizeof(slab));
	tu = build_mirror(&c);
	CHECK(blcc_ast_walk(tu, walk_seq, &seen) == 0 && seen == 15);
	nd = blcc_ast_new(&c, BLCC_AST_IDENT, 7, 42, 3); /* ctor triple pinned */
	for (i = 0; i < 5; i++) { /* child-vector growth, append order kept */
		blcc_ast_add(&c, nd, blcc_ast_new(&c, BLCC_AST_INT_LIT, 7, 43 + i, 1));
	}
	CHECK(nd->n_kids == 5 && nd->kid_cap >= 5 && nd->kids[4]->line == 47);
	seen = 0; /* the STOP contract: first non-zero cb result, walk ends */
	CHECK(blcc_ast_walk(tu, walk_stop, &seen) == 7 && seen == 1);
}

static void lexer_checks(void)
{
	static long slab[131072];
	BlccCtx c;
	BlccSrc src;
	Tok *toks = 0; int n = 0;
	size_t vl = 0, before; char *v;
	static const char body[] =
		"int x = 2147483648; wchar_t *p = L\"q\"; "
		"f(\"A\" \"B\"); char c = '\\x41'; s = \"a\\nb\";\n";

	blcc_ctx_init(&c, slab, sizeof(slab));
	src.text = body; src.len = strlen(body); src.path = "<t>";
	CHECK(blcc_lex(&c, &src, &toks, &n) == 0 && n == 26); /* 25 rows + eof:
	    the CL-3 merge folds the "A" "B" pair to ONE row (era _merge_juxt) */
	CHECK((char *)toks >= (char *)slab &&
	      (char *)toks < (char *)slab + (long)sizeof(slab)); /* arena-owned */
	/* fixed indices under the 26-row law: WSTR 9, CHAR 19, STR 13/23 */
	CHECK(toks[3].kind == BLCC_TOK_INT && toks[3].col == 9 &&
	      toks[3].len == 10 && toks[3].imm == 2147483648L);
	CHECK(toks[9].kind == BLCC_TOK_WSTR && toks[9].len == 4 &&
	      memcmp(toks[9].text, "L\"q\"", 4) == 0);
	CHECK(toks[19].kind == BLCC_TOK_CHAR && toks[19].imm == 0x41);
	CHECK(toks[13].kind == BLCC_TOK_STR && toks[13].len == 4 &&
	      memcmp(toks[13].text, "\"AB\"", 4) == 0);
	v = blcc_lex_str_value(&c, &toks[23], &vl);
	CHECK(v != 0 && vl == 3 && v[0] == 'a' && v[1] == '\n' && v[2] == 'b');
	/* the LOUD row: rc 2, NO stream, §8 bytes at the exact location */
	before = diagcap_n;
	src.text = "int x = 1x;"; src.len = 11; src.path = "d.c";
	toks = 0; n = -1;
	CHECK(blcc_lex(&c, &src, &toks, &n) == 2 && toks == 0 && n == 0);
	CHECK(strncmp(diagcap + before,
	              "d.c:1:9: lex: malformed number literal, found '1x'",
	              strlen("d.c:1:9: lex: malformed number literal, found '1x'"))
	      == 0);
}

/* ---- T4 PREPROC faces (port laws: preprocessor.c/pp_*.c headers) ------- */

/* The dev-host clock furniture: the C engine has NO clock on either
 * build (disclosed port law), the harness pins __DATE__/__TIME__ via
 * -D on BOTH sides; these never answer in the differential gate. */
const char *pp_now_date(void) { return "Mon Nov  3 2025"; }
const char *pp_now_time(void) { return "11:22:33"; }

static int mode_pp(int argc, char **argv, int deps_mode)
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

static void pp_checks(void)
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

/* ---- T5a TYPES face (MC 13792 / card 13831) ------------------------------ *
 * `test_main types`: reads a case SCRIPT on stdin, answers the row face
 * the python differential (_oracle in tests/test_c_rewrite_types.py)
 * generates from the era TypeMap — byte-for-byte on stdout, §8 lines on
 * stderr. Grammar (prefix tokens; builtin names spell spaces as "+", the
 * anonymous member name is "@"):
 *   S <s|u> <tag> | V <s|u> <tag> / M <name|@> <t> [W <w>] / X
 *   Q <label> <t...> | Y <label> <t...> (decay first)
 *   L <label> <s|u> <tag> | T <label> <name> | P <label> <name>
 * Dev-host furniture: the row printer rides snprintf (the product never
 * formats — the §8 face does, through sh_write).
 */
static BlccCtx ty_c;
static BlccTyMap *ty_tm;
static char ty_slab[4 << 20];

/* The face's line buffer is REUSED by fgets: every string that outlives
 * the reading of its line (registry tags, member names) is arena-copied
 * here at the face boundary — the product API never aliases argv. */
static const char *face_dup(const char *s)
{
	size_t n = strlen(s) + 1, i = 0;
	char *d = blcc_arena_alloc(&ty_c.arena, n);

	if (d == 0) {
		return s; /* 4 MiB slab: unreachable at corpus scale */
	}
	while (i < n) {
		d[i] = s[i];
		i++;
	}
	return d;
}
static char *ty_tk[64];
static BlccTyMember ty_ms[512];
static int ty_nms, ty_pend, ty_pend_u;
static const char *ty_ptag;

static void ty_row(const char *fmt, ...)
{
	char out[512];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(out, sizeof(out), fmt, ap);
	va_end(ap);
	fputs(out, stdout);
}

static const char *ty_name(const char *tok)
{
	static char nm[64];
	size_t i = 0;

	while (tok[i] != '\0' && i < sizeof(nm) - 1) {
		nm[i] = (tok[i] == '+') ? ' ' : tok[i];
		i++;
	}
	nm[i] = '\0';
	return nm;
}

/* Recursive descent over the prefix tokens (*ip advances); 0 = bad
 * token — the script is a harness bug then, loud through the marker. */
static BlccTy *ty_parse(int *ip, int ln)
{
	const char *t = ty_tk[*ip];

	if (strcmp(t, "b") == 0) {
		int bid = blcc_ty_builtin_id(ty_name(ty_tk[*ip + 1]));

		*ip += 2;
		return blcc_ty_builtin(&ty_c, bid, "t.c", ln, 1);
	}
	if (strcmp(t, "p") == 0) {
		BlccTy *inner;

		*ip += 1;
		inner = ty_parse(ip, ln);
		return blcc_ty_ptr(&ty_c, inner, "t.c", ln, 1);
	}
	if (strcmp(t, "arr") == 0) {
		BlccTy *inner;

		if (strcmp(ty_tk[*ip + 1], "ok") == 0) {
			long n = atol(ty_tk[*ip + 2]);

			*ip += 3;
			inner = ty_parse(ip, ln);
			return blcc_ty_array(&ty_c, inner, n, BLCC_ARR_OK,
			                      "t.c", ln, 1);
		}
		if (strcmp(ty_tk[*ip + 1], "fam") == 0) {
			*ip += 2;
			inner = ty_parse(ip, ln);
			return blcc_ty_array(&ty_c, inner, 0, BLCC_ARR_FAM,
			                      "t.c", ln, 1);
		}
		*ip += 2;
		inner = ty_parse(ip, ln);
		return blcc_ty_array(&ty_c, inner, 0, BLCC_ARR_INCOMPLETE,
		                      "t.c", ln, 1);
	}
	if (strcmp(t, "f") == 0) {
		BlccTy *ret;

		*ip += 1;
		ret = ty_parse(ip, ln);
		return blcc_ty_func(&ty_c, ret, "t.c", ln, 1);
	}
	if (strcmp(t, "q") == 0) {
		BlccTy *inner;

		*ip += 1;
		inner = ty_parse(ip, ln);
		return blcc_ty_qual(&ty_c, inner, "t.c", ln, 1);
	}
	if (strcmp(t, "s") == 0 || strcmp(t, "u") == 0) {
		const char *tag = face_dup(ty_tk[*ip + 1]);

		*ip += 2;
		return blcc_ty_view(&ty_c, tag, t[0] == 'u', "t.c", ln, 1);
	}
	ty_row("FAIL types-token %s\n", t);
	return 0;
}

static void mode_types(void)
{
	char line[2048];
	int ln = 0;

	blcc_ctx_init(&ty_c, ty_slab, sizeof(ty_slab));
	ty_tm = blcc_tm_init(&ty_c);
	while (fgets(line, (int)sizeof(line), stdin) != 0) {
		int n = 0, ip, has_w;
		char *s;
		const char *cmd, *label;
		BlccTy *ty;
		long v;

		ln++;
		s = line;
		while (n < 64) {
			while (*s == ' ' || *s == '\t' || *s == '\n'
			    || *s == '\r') {
				s++;
			}
			if (*s == '\0') {
				break;
			}
			ty_tk[n++] = s;
			while (*s != '\0' && *s != ' ' && *s != '\t'
			    && *s != '\n' && *s != '\r') {
				s++;
			}
			*s++ = '\0';
		}
		if (n == 0) {
			continue;
		}
		cmd = ty_tk[0];
		label = (n > 1) ? ty_tk[1] : "";
		if (strcmp(cmd, "S") == 0) {
			blcc_tm_fwd(ty_tm, ty_tk[2]);
		} else if (strcmp(cmd, "V") == 0) {
			ty_pend = 1;
			ty_pend_u = ty_tk[1][0] == 'u';
			ty_ptag = face_dup(ty_tk[2]);
			ty_nms = 0;
		} else if (strcmp(cmd, "M") == 0) {
			int end = n;

			has_w = (n >= 4 && strcmp(ty_tk[n - 2], "W") == 0);
			if (has_w) {
				end = n - 2;
			}
			ip = 2;
			ty = ty_parse(&ip, ln);
			if (ip != end || ty == 0) {
				ty_row("FAIL types-M %d\n", ln);
				continue;
			}
			ty_ms[ty_nms].name = (strcmp(ty_tk[1], "@") == 0)
			    ? 0 : face_dup(ty_tk[1]);
			ty_ms[ty_nms].ty = ty;
			ty_ms[ty_nms].width = has_w ? atol(ty_tk[n - 1]) : -1;
			ty_nms++;
		} else if (strcmp(cmd, "X") == 0) {
			blcc_tm_def(ty_tm, ty_ptag, ty_pend_u, ty_ms, ty_nms);
			ty_pend = 0;
		} else if (strcmp(cmd, "Q") == 0 || strcmp(cmd, "Y") == 0) {
			const BlccTy *d;

			ip = 2;
			ty = ty_parse(&ip, ln);
			if (ty == 0) {
				continue;
			}
			d = (strcmp(cmd, "Y") == 0)
			    ? blcc_ty_decay(&ty_c, ty) : ty;
			v = blcc_ty_size(ty_tm, d, ty);
			if (v < 0) {
				ty_row("S %s ERR\n", label);
			} else {
				ty_row("S %s %ld\n", label, v);
			}
			v = blcc_ty_align(ty_tm, d, ty);
			if (v < 0) {
				ty_row("N %s ERR\n", label);
			} else {
				ty_row("N %s %ld\n", label, v);
			}
		} else if (strcmp(cmd, "L") == 0) {
			BlccTyLayout lay;
			BlccTy *view = blcc_ty_view(&ty_c, ty_tk[3],
			                             ty_tk[2][0] == 'u',
			                             "t.c", ln, 1);
			int i;

			if (blcc_ty_layout(ty_tm, view, view, &lay) != 0) {
				ty_row("L %s ERR\n", label);
				continue;
			}
			ty_row("L %s OK\n", label);
			for (i = 0; i < lay.n_offs; i++) {
				ty_row("LO %s %s %ld\n", label,
				       lay.offs[i].name, lay.offs[i].off);
			}
			for (i = 0; i < lay.n_bits; i++) {
				ty_row("LB %s %s %ld %d %d %s\n", label,
				       lay.bits[i].name, lay.bits[i].unit_byte,
				       lay.bits[i].bit, lay.bits[i].width,
				       lay.bits[i].unit_name);
			}
			for (i = 0; i < lay.n_slots; i++) {
				ty_row("LS %s %s %ld %ld", label,
				       lay.slots[i].name ? lay.slots[i].name : "@",
				       lay.slots[i].off, lay.slots[i].bytes);
				if (lay.slots[i].is_bit) {
					ty_row(" BIT %ld %d %d %s",
					       lay.slots[i].bit.unit_byte,
					       lay.slots[i].bit.bit,
					       lay.slots[i].bit.width,
					       lay.slots[i].bit.unit_name);
				}
				if (lay.slots[i].is_fam) {
					ty_row(" FAM");
				}
				ty_row("\n");
			}
			ty_row("LT %s %ld\n", label, lay.total);
			v = blcc_ty_align(ty_tm, view, view);
			if (v < 0) {
				ty_row("N %s ERR\n", label);
			} else {
				ty_row("N %s %ld\n", label, v);
			}
		} else if (strcmp(cmd, "T") == 0) {
			ty = blcc_ty_predef_typedef(&ty_c, ty_tk[2], "t.c",
			                                ln, 1);
			if (ty == 0) {
				ty_row("TD %s MISS\n", label);
			} else {
				ty_row("TD %s OK %ld %ld\n", label,
				       blcc_ty_size(ty_tm, ty, ty),
				       blcc_ty_align(ty_tm, ty, ty));
			}
		} else if (strcmp(cmd, "P") == 0) {
			int bid = blcc_ty_builtin_id(ty_name(ty_tk[2]));
			int rk = blcc_ty_rank(ty = blcc_ty_builtin(&ty_c, bid,
			    "t.c", ln, 1));
			const char *uof = blcc_ty_unsigned_of(ty);
			char rkbuf[16];

			if (rk < 0) {
				rkbuf[0] = '-';
				rkbuf[1] = '\0';
			} else {
				snprintf(rkbuf, sizeof(rkbuf), "%d", rk);
			}
			ty_row("PR %s %d %s %d %s\n", label,
			       blcc_ty_is_unsigned(ty), rkbuf,
			       blcc_ty_is_i128(ty),
			       (uof != 0) ? uof : "-");
		} else {
			ty_row("FAIL types-cmd %s %d\n", cmd, ln);
		}
	}
	fflush(stdout);
}

/* ---- T5b: the `expr` differential face ---------------------------------- *
 * Reads a case script on stdin (rows: `T <name> <tyexpr>`, `V <name>
 * <tyexpr>`, `F <name>`, `E <id> <source text>`). The fixture hooks
 * stand in for the parser_core host knowledge that lands at T5c
 * (registered typedefs/vars/fns, the corpus type-spelling face with
 * the era positions measured in .tmp/T5b-evidence.md, and the
 * literal-only fold_truthy; DEFERRED arms named in the evidence). The
 * serializer rows are the SAME face the python leg builds from the
 * oracle tree — the byte diff IS the gate.
 * The tyexpr prefix grammar (shared with the python leg): b <name>
 * (builtin, '+' spells the space of a multi-word name), s <tag>,
 * u <tag>, p <ty>, q <qual> <ty>. Registered nodes carry the pinned
 * synthetic position 0:0 on BOTH faces. */

#define FX_MAX 32
typedef struct { const char *name; BlccNode *ty; } FxSym;
static FxSym fx_tys[FX_MAX], fx_vars[FX_MAX];
static const char *fx_fns[FX_MAX];
static int fx_ntys, fx_nvars, fx_nfns;
static BlccCtx fx_ctx;
static BlccExpr fx_ex;

static BlccNode *fx_find(FxSym *tbl, int n, const char *name)
{
	int i;

	for (i = 0; i < n; i++) {
		if (strcmp(tbl[i].name, name) == 0) {
			return tbl[i].ty;
		}
	}
	return 0;
}

static int fx_is_typename(void *ud, const char *name)
{
	(void)ud;
	return fx_find(fx_tys, fx_ntys, name) != 0;
}

static int fx_callable_known(void *ud, const char *name)
{
	int i;

	(void)ud;
	for (i = 0; i < fx_nfns; i++) {
		if (strcmp(fx_fns[i], name) == 0) {
			return 1;
		}
	}
	return 0;
}

/* The era mirror types LITERALS too (parser_core expr_type IntLit/
 * CharLit arms, M4 W-Z) — fresh node at the operand's position, the
 * itype name the era node carries. */
static BlccNode *fx_expr_type(void *ud, const BlccNode *n)
{
	BlccNode *b;

	(void)ud;
	if (n->kind == BLCC_AST_IDENT) {
		return fx_find(fx_vars, fx_nvars, n->text);
	}
	if (n->kind == BLCC_AST_CALL) {
		/* era M4 W-AA light-mirror CALL arm: the NAMED fn rides
		 * the symbol shape ("fn", ret) — the twin gate reads the
		 * class only, so the fixture answers int at any position. */
		if (n->n_kids > 0 && n->kids[0]->kind == BLCC_AST_IDENT
		    && fx_callable_known(0, n->kids[0]->text)) {
			b = blcc_ast_new(&fx_ctx, BLCC_AST_BUILTIN_TYPE, 0,
			    n->line, n->col);
			b->text = "int";
			return b;
		}
		return 0;
	}
	if (n->kind == BLCC_AST_INT_LIT || n->kind == BLCC_AST_CHAR_LIT) {
		b = blcc_ast_new(&fx_ctx, BLCC_AST_BUILTIN_TYPE, 0,
		    n->line, n->col);
		b->text = n->kind == BLCC_AST_INT_LIT ? n->text : "int";
		return b;
	}
	return 0;
}

static int fx_fold_truthy(void *ud, const BlccNode *n, long *out)
{
	(void)ud;
	if (n->kind == BLCC_AST_INT_LIT || n->kind == BLCC_AST_CHAR_LIT) {
		*out = n->imm;
		return 1;
	}
	return 0;
}

/* The corpus type face, positions MEASURED off the era oracle (the
 * differential is the arbiter): scalar words commute, the composed
 * BuiltinType rides the BREAK token (the token after the last spec
 * word — era quirk, evidence); PtrType rides the star; leading and
 * post-star qualifiers wrap at their token (era sorted(set()) order —
 * one qual per spelling in this corpus). */
static int fx_is_qual(const char *t)
{
	return strcmp(t, "const") == 0 || strcmp(t, "volatile") == 0
	    || strcmp(t, "restrict") == 0;
}

static BlccNode *fx_qual_wrap(BlccNode *ty, const char *qual, const Tok *at)
{
	BlccNode *q = blcc_ast_new(&fx_ctx, BLCC_AST_QUALIFIED, 0,
	    at->line, at->col);

	q->text = qual;
	blcc_ast_add(&fx_ctx, q, ty);
	return q;
}

static BlccNode *fx_parse_type(void *ud)
{
	BlccExpr *e = (BlccExpr *)ud;
	Tok *t, *quals[3], *qs;
	int nq = 0, longs = 0, is_u = 0, is_s = 0, is_b = 0, is_v = 0;
	const char *len = 0;
	BlccNode *ty;
	const char *name;

	/* Leading qualifiers (§2.12 marker law). */
	for (;;) {
		qs = blcc_ts_peek(&e->s, 0);
		if (qs->kind != BLCC_TOK_KW || !fx_is_qual(qs->text)) {
			break;
		}
		if (nq < 3) {
			quals[nq++] = blcc_ts_next(&e->s);
		}
	}
	t = blcc_ts_peek(&e->s, 0);
	if (t->kind == BLCC_TOK_KW
	    && (strcmp(t->text, "struct") == 0
	        || strcmp(t->text, "union") == 0)) {
		int is_union = t->text[0] == 'u';
		Tok *tag;

		tag = blcc_ts_next(&e->s);
		(void)tag;
		tag = blcc_ts_expect_id(e, "parse");
		if (tag == 0) {
			return 0;
		}
		ty = blcc_ast_new(&fx_ctx, BLCC_AST_STRUCT_TYPE, 0,
		    t->line, t->col);
		ty->text = tag->text;
		ty->imm = is_union;
	} else if (t->kind == BLCC_TOK_KW) {
		for (;;) {
			t = blcc_ts_peek(&e->s, 0);
			if (t->kind != BLCC_TOK_KW) {
				break;
			}
			if (strcmp(t->text, "unsigned") == 0) {
				is_u = 1;
			} else if (strcmp(t->text, "signed") == 0) {
				is_s = 1;
			} else if (strcmp(t->text, "_Bool") == 0) {
				is_b = 1;
			} else if (strcmp(t->text, "void") == 0) {
				is_v = 1;
			} else if (strcmp(t->text, "long") == 0) {
				longs++;
			} else if (strcmp(t->text, "char") == 0
			           || strcmp(t->text, "short") == 0
			           || strcmp(t->text, "int") == 0) {
				len = t->text;
			} else {
				break;
			}
			blcc_ts_next(&e->s);
		}
		/* Era composition: the BuiltinType rides the BREAK token
		 * (evidence: (unsigned int)x → 1:14 = the ')'). */
		t = blcc_ts_peek(&e->s, 0);
		if (is_v) {
			name = "void";
		} else if (is_b) {
			name = "_Bool";
		} else if (len != 0 && strcmp(len, "char") == 0) {
			name = is_u ? "unsigned char"
			    : (is_s ? "signed char" : "char");
		} else if (len != 0 && strcmp(len, "short") == 0) {
			name = is_u ? "unsigned short" : "short";
		} else if (longs == 2) {
			name = is_u ? "unsigned long long" : "long long";
		} else if (longs == 1) {
			name = is_u ? "unsigned long" : "long";
		} else {
			name = is_u ? "unsigned int" : "int";
		}
		ty = blcc_ast_new(&fx_ctx, BLCC_AST_BUILTIN_TYPE, 0,
		    t->line, t->col);
		ty->text = name;
	} else if (t->kind == BLCC_TOK_ID) {
		ty = fx_find(fx_tys, fx_ntys, t->text);
		if (ty == 0) {
			printf("FXFAIL typedef %s\n", t->text);
			return 0;
		}
		blcc_ts_next(&e->s);
	} else {
		printf("FXFAIL type token\n");
		return 0;
	}
	/* Leading quals wrap in the era sorted(set()) order (const <
	 * restrict < volatile; the FIRST wrap lands innermost). */
	for (; nq > 1; nq--) {
		int j;

		for (j = 0; j + 1 < nq; j++) {
			if (strcmp(quals[j]->text, quals[j + 1]->text) > 0) {
				Tok *sw = quals[j];

				quals[j] = quals[j + 1];
				quals[j + 1] = sw;
			}
		}
	}
	{
		int i;

		for (i = 0; i < nq; i++) {
			ty = fx_qual_wrap(ty, quals[i]->text, quals[i]);
		}
	}
	/* Abstract-declarator star tail (+ post-star qualifier runs,
	 * M4 W13, era sorted-set wrap). */
	for (;;) {
		Tok *star;

		if (!blcc_ts_at_punct(&e->s, "*")) {
			break;
		}
		star = blcc_ts_next(&e->s);
		{
			BlccNode *p = blcc_ast_new(&fx_ctx,
			    BLCC_AST_PTR_TYPE, 0, star->line, star->col);

			blcc_ast_add(&fx_ctx, p, ty);
			ty = p;
		}
		for (;;) {
			qs = blcc_ts_peek(&e->s, 0);
			if (qs->kind != BLCC_TOK_KW || !fx_is_qual(qs->text)) {
				break;
			}
			blcc_ts_next(&e->s);
			ty = fx_qual_wrap(ty, qs->text, qs);
		}
	}
	return ty;
}

static BlccExprHooks fx_hooks = {
	0, fx_is_typename, fx_parse_type, fx_callable_known, fx_expr_type,
	0 /* parse_stmt_expr: T5d */, fx_fold_truthy,
	0 /* fold_offset: T5e */, 0 /* parse_init: T5c */, 0, 0, 0
};

/* Serializer: one row per node, preorder, kids in the pinned era
 * child order (parser.h/expr_parser.c child law = the ast.py FIELD
 * order). The python leg mirrors this face row-for-row. */
static long ser_nk(const BlccNode *n)
{
	/* era _dump header law (T5d additions): EnumDecl/LabelDecl print 0
	 * (their rows ride K/Q); StmtExpr hides the VALUE kid behind the
	 * has-value bit; CaseRange hides the packed `hi` (payload prints
	 * both bounds). */
	if (n->kind == BLCC_AST_ENUM_DECL || n->kind == BLCC_AST_LABEL_DECL) {
		return 0;
	}
	if (n->kind == BLCC_AST_STMT_EXPR) {
		return n->n_kids - (n->imm & 1);
	}
	if (n->kind == BLCC_AST_CASE_RANGE) {
		return n->n_kids - 1;
	}
	return n->n_kids;
}

static void ser_node(BlccNode *n)
{
	long i;

	printf("N %s %d %d %ld", blcc_ast_kind_name(n->kind), n->line,
	    n->col, ser_nk(n));
	switch (n->kind) {
	case BLCC_AST_UNARY: case BLCC_AST_BINARY: case BLCC_AST_ASSIGN_OP:
	case BLCC_AST_OVERFLOW: case BLCC_AST_IDENT: case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_BUILTIN_TYPE: case BLCC_AST_QUALIFIED:
		printf(" %s", n->text);
		break;
	case BLCC_AST_INCDEC:
		printf(" %s %ld", n->text, n->imm);
		break;
	case BLCC_AST_SELECT:
		printf(" %ld %s", n->imm, n->text);
		break;
	case BLCC_AST_INT_LIT:
		printf(" %ld %s", n->imm, n->text);
		break;
	case BLCC_AST_CHAR_LIT:
		printf(" %ld", n->imm);
		break;
	case BLCC_AST_STR_LIT: case BLCC_AST_WSTR_LIT:
	case BLCC_AST_TOP_ASM: {
		size_t j;

		printf(" ");
		for (j = 0; j < n->len; j++) {
			printf("%02x", (unsigned char)n->text[j]);
		}
		break;
	}
	case BLCC_AST_COND:
		printf(" %ld", n->imm);
		break;
	case BLCC_AST_STRUCT_TYPE:
		printf(" %s %ld", n->text, n->imm);
		break;
	case BLCC_AST_ARRAY_TYPE:
		printf(" %ld", n->imm);   /* the fam flag */
		break;
	case BLCC_AST_FUNC_TYPE:
		printf(" %ld %ld", n->imm & 1, (n->imm >> 1) & 1);
		break;
	case BLCC_AST_VAR_DECL:
		printf(" %s %ld %ld", n->text, n->imm & 1,
		    (n->imm >> 1) & 1);
		break;
	case BLCC_AST_TYPEDEF_DECL:
		printf(" %s", n->text);
		break;
	case BLCC_AST_FUNC_DECL:
		printf(" %s %ld %ld %s", n->text, n->imm & 1,
		    (n->imm >> 1) & 1,
		    (const char *[]){ "-", "inline", "static-inline",
			"extern-inline" }[(n->imm >> 2) & 3]);
		break;
	case BLCC_AST_STRUCT_DECL:
		printf(" %s %ld %ld", n->text, (n->imm >> 1) & 1,
		    n->imm & 1);
		break;
	case BLCC_AST_DESIG:
		printf(" %s", n->text);
		break;
	case BLCC_AST_CASE:
		printf(" %ld", n->imm);            /* the W-Z converted val */
		break;
	case BLCC_AST_CASE_RANGE:
		printf(" %ld %ld", n->imm, n->kids[0]->imm);
		break;
	case BLCC_AST_GOTO: case BLCC_AST_LABEL:
		printf(" %s", n->text);
		break;
	default:
		break;
	}
	printf("\n");
	/* the era _dump special branches: P/M/K ride wrapper lines, the
	 * desig value is the tail-chain's leaf, EnumDecl prints NO node
	 * rows for its constants (nk is 0 on the header). */
	if (n->kind == BLCC_AST_FUNC_TYPE || n->kind == BLCC_AST_FUNC_DECL) {
		for (i = 0; i < n->n_kids; i++) {
			if (i == 0) {
				ser_node(n->kids[0]);
				continue;
			}
			if (n->kind == BLCC_AST_FUNC_DECL
			    && (n->imm & (1L << 4))
			    && i == n->n_kids - 1) {
				ser_node(n->kids[i]);   /* the BODY (T5d) */
				continue;
			}
			printf("P %s\n",
			    n->kids[i]->text != 0 ? n->kids[i]->text : "-");
			ser_node(n->kids[i]->kids[0]);
		}
		return;
	}
	if (n->kind == BLCC_AST_STRUCT_DECL) {
		for (i = 0; i < n->n_kids; i++) {
			printf("M %s %ld",
			    n->kids[i]->text != 0 ? n->kids[i]->text : "-",
			    n->kids[i]->imm > 0 ? n->kids[i]->imm - 1 : -1);
			printf("\n");
			ser_node(n->kids[i]->kids[0]);
		}
		return;
	}
	if (n->kind == BLCC_AST_ENUM_DECL) {
		for (i = 0; i < n->n_kids; i++) {
			printf("K %s %ld\n", n->kids[i]->text,
			    n->kids[i]->imm);
		}
		return;
	}
	if (n->kind == BLCC_AST_LABEL_DECL) {
		for (i = 0; i < n->n_kids; i++) {
			printf("Q %s\n", n->kids[i]->text);
		}
		return;
	}
	if (n->kind == BLCC_AST_DESIG) {
		BlccNode *d = n;

		while (d->kids[0]->kind == BLCC_AST_DESIG) {
			d = d->kids[0];
		}
		ser_node(d->kids[0]);
		return;
	}
	if (n->kind == BLCC_AST_STMT_EXPR) {
		for (i = 0; i < n->n_kids - (n->imm & 1); i++) {
			ser_node(n->kids[i]);
		}
		return;
	}
	if (n->kind == BLCC_AST_CASE_RANGE) {
		for (i = 1; i < n->n_kids; i++) {
			ser_node(n->kids[i]);
		}
		return;
	}
	for (i = 0; i < n->n_kids; i++) {
		ser_node(n->kids[i]);
	}
}

static void expr_case(char *id, char *src)
{
	BlccSrc s;
	size_t l = strlen(src);
	char *txt = blcc_arena_alloc(&fx_ctx.arena, l + 1);
	Tok *toks = 0, *trail;
	int n = 0;
	BlccNode *node;

	printf("E %s\n", id);
	if (txt == 0) {
		printf("RC 2\n");
		return;
	}
	memcpy(txt, src, l);
	txt[l] = '\0';
	s.text = txt;
	s.len = l;
	s.path = "e.c";
	if (blcc_lex(&fx_ctx, &s, &toks, &n) != 0) {
		printf("RC 2\n");     /* the lex: §8 line is already out */
		return;
	}
	fx_hooks.ud = &fx_ex;
	blcc_expr_init(&fx_ex, &fx_ctx, toks, n, "e.c", &fx_hooks);
	node = blcc_expr_comma(&fx_ex);
	if (node == 0) {
		printf("RC 2\n");
		return;
	}
	trail = blcc_ts_peek(&fx_ex.s, 0);
	if (trail->kind != BLCC_TOK_EOF) {
		/* Harness face (both sides): the expression ended before
		 * the input did — the era statement walk's role until
		 * T5d, restated as a pinned trailing law. */
		blcc_diag(&fx_ctx, "parse", "e.c", trail->line,
		    trail->col, trail->text,
		    "expected end of expression");
		printf("RC 2\n");
		return;
	}
	ser_node(node);
	printf("RC 0\n");
}

static char *strdup_arena(const char *s);
static BlccNode *fx_ty_build(char **a, int *i);

/* ---- mode_decl: the declaration-face differential harness (T5c) --------
 * ONE BlccParser lives across the WHOLE script (the era oracle keeps one
 * Parser: typedefs, tags, the fn ledger and enum constants persist);
 * every D/E line feeds a FRESH token stream into BOTH the parser stream
 * and the expression stream (era `p.expr.s = p.s`: ONE stream). */
static void mode_decl(void)
{
	static long slab[1 << 20];
	static BlccCtx dc;
	static BlccParser dp;
	char line[4096];
	char ebuf[4096];
	char epath[] = "/tmp/.blcc_decl_err.tmp";
	int saved_err = dup(2);
	int depth = 0;
	int inited = 0;
	FILE *rd;

	/* The T5c oracle contract restates every §8 raise as the era
	 * exception row "!! DiagError: <line>": the §8 bytes route to a
	 * temp file and get the pinned prefix on the way out. */
	freopen(epath, "w", stderr);

	while (fgets(line, sizeof(line), stdin)) {
		char *id, *src, *sp;
		char *toks_txt;
		BlccSrc s;
		Tok *toks = 0;
		int n = 0, i;
		size_t l;

		i = 0;
		while (line[i] != '\0' && line[i] != '\n') {
			i++;
		}
		line[i] = '\0';
		if (line[0] == '\0' || line[0] == '#') {
			continue;
		}
		if (!inited) {
			blcc_ctx_init(&dc, slab, sizeof(slab));
			blcc_parser_init(&dp, &dc, 0, 0, "e.c");
			inited = 1;
		}
		if (line[0] == 'S' && line[1] == ' ') {
			if (line[2] == '+') {
				blcc_block_push(&dp);
				depth++;
			} else {
				blcc_block_pop(&dp);
				depth--;
			}
			continue;
		}
		if (line[0] != 'D' && line[0] != 'E') {
			continue;
		}
		id = line + 2;
		sp = id;
		while (*sp != '\0' && *sp != ' ') {
			sp++;
		}
		src = "";
		if (*sp != '\0') {
			*sp++ = '\0';
			src = sp;
		}
		printf("%c %s\n", line[0], id);
		l = strlen(src);
		toks_txt = blcc_arena_alloc(&dc.arena, l + 1);
		if (toks_txt == 0) {
			printf("RC 2\n");
			continue;
		}
		memcpy(toks_txt, src, l);
		toks_txt[l] = '\0';
		s.text = toks_txt;
		s.len = l;
		s.path = "e.c";
		if (blcc_lex(&dc, &s, &toks, &n) != 0) {
			printf("RC 2\n");   /* the lex §8 line is out */
			continue;
		}
		dp.s.toks = toks;
		dp.s.n = n;
		dp.s.i = 0;
		dp.expr.s.toks = toks;
		dp.expr.s.n = n;
		dp.expr.s.i = 0;
		if (line[0] == 'D') {
			/* the statement-walker role: loop parse_decl
			 * until the stream sits at eof (mirrors the era
			 * walk). */
			int rc_line = 0;

			for (;;) {
				BlccNode **arr = 0;
				int na = 0;
				int rc, j;
				int before = dp.s.i;

				if (blcc_ts_peek(&dp.s, 0)->kind
				    == BLCC_TOK_EOF) {
					break;
				}
				rc = blcc_parse_decl(&dp, depth == 0, &arr,
				    &na);
				if (rc != 0) {
					printf("RC 2\n");
					rc_line = 1;
					break;
				}
				for (j = 0; j < na; j++) {
					ser_node(arr[j]);
				}
				if (dp.s.i == before) {
					printf("RC 2\n");   /* safety net */
					rc_line = 1;
					break;
				}
			}
			if (!rc_line) {
				printf("RC 0\n");
			}
			continue;
		}
		/* E row: the era expression face rides the SAME parser */
		{
			BlccNode *node = blcc_expr_comma(&dp.expr);
			Tok *trail;

			if (node == 0) {
				printf("RC 2\n");
				continue;
			}
			trail = blcc_ts_peek(&dp.expr.s, 0);
			if (trail->kind != BLCC_TOK_EOF) {
				blcc_diag(&dc, "parse", "e.c", trail->line,
				    trail->col, trail->text,
				    "expected end of expression");
				printf("RC 2\n");
				continue;
			}
			ser_node(node);
			printf("RC 0\n");
		}
	}
	fflush(stderr);
	dup2(saved_err, 2);
	close(saved_err);
	rd = fopen(epath, "r");
	if (rd != 0) {
		while (fgets(ebuf, sizeof(ebuf), rd) != 0) {
			fprintf(stderr, "!! DiagError: %s", ebuf);
		}
		fclose(rd);
	}
	fflush(stderr);
}

/* T5e helpers: the FULL era python-int print (128-bit decimal, sign
 * kept — the era prints str(python int) for the fold face; the signed-
 * 64 Tok.imm ceiling is T5d-disclosed) and the literal door the mem
 * law's size/fill reads ride (the stub host's _fold_const). */
static void print_u128(__uint128_t v)
{
	char buf[40];
	int i = 0;

	do {
		buf[i++] = (char)('0' + (int)(v % 10));
		v /= 10;
	} while (v != 0);
	while (i > 0) {
		putchar(buf[--i]);
	}
}

static void print_i128(__uint128_t bits, int sgn)
{
	if (sgn && ((__int128_t)bits) < 0) {
		putchar('-');
		print_u128((__uint128_t)0 - bits);
		return;
	}
	print_u128(bits);
}

static long lit_door(void *ud, const BlccNode *n, int *ok)
{
	(void)ud;
	if (n->kind == BLCC_AST_INT_LIT || n->kind == BLCC_AST_CHAR_LIT) {
		*ok = 1;
		return n->imm;
	}
	if (n->kind == BLCC_AST_UNARY && n->n_kids == 1
	    && n->text != 0 && strcmp(n->text, "-") == 0
	    && (n->kids[0]->kind == BLCC_AST_INT_LIT
	        || n->kids[0]->kind == BLCC_AST_CHAR_LIT)) {
		*ok = 1;
		return -n->kids[0]->imm;
	}
	*ok = 0;
	return 0;
}

/* ---- mode_stmt: the STATEMENT-face differential harness (T5d) ---------
 * The mode_decl session face UNCHANGED (one BlccParser across the whole
 * script, fresh token streams per row) with the two new row kinds: `T`
 * loops parse_block_item to eof (the era statement walk), `U` runs
 * parse_translation_unit once (the externals face). Own stderr temp so
 * the modes never race each other. */
static void mode_stmt(void)
{
	static long slab[1 << 20];
	static BlccCtx sc;
	static BlccParser sp;
	char line[4096];
	char ebuf[4096];
	char epath[] = "/tmp/.blcc_stmt_err.tmp";
	int saved_err = dup(2);
	int depth = 0;
	int inited = 0;
	FILE *rd;

	freopen(epath, "w", stderr);

	while (fgets(line, sizeof(line), stdin)) {
		char *id, *src, *sp2;
		char *toks_txt;
		BlccSrc s;
		Tok *toks = 0;
		int n = 0, i;
		size_t l;

		i = 0;
		while (line[i] != '\0' && line[i] != '\n') {
			i++;
		}
		line[i] = '\0';
		if (line[0] == '\0' || line[0] == '#') {
			continue;
		}
		if (!inited) {
			blcc_ctx_init(&sc, slab, sizeof(slab));
			blcc_parser_init(&sp, &sc, 0, 0, "e.c");
			inited = 1;
		}
		if (line[0] == 'S' && line[1] == ' ') {
			if (line[2] == '+') {
				blcc_block_push(&sp);
				depth++;
			} else {
				blcc_block_pop(&sp);
				depth--;
			}
			continue;
		}
		if (line[0] != 'D' && line[0] != 'E' && line[0] != 'T'
		    && line[0] != 'U' && line[0] != 'F' && line[0] != 'M') {
			continue;
		}
		id = line + 2;
		sp2 = id;
		while (*sp2 != '\0' && *sp2 != ' ') {
			sp2++;
		}
		src = "";
		if (*sp2 != '\0') {
			*sp2++ = '\0';
			src = sp2;
		}
		printf("%c %s\n", line[0], id);
		l = strlen(src);
		toks_txt = blcc_arena_alloc(&sc.arena, l + 1);
		if (toks_txt == 0) {
			printf("RC 2\n");
			continue;
		}
		memcpy(toks_txt, src, l);
		toks_txt[l] = '\0';
		s.text = toks_txt;
		s.len = l;
		s.path = "e.c";
		if (blcc_lex(&sc, &s, &toks, &n) != 0) {
			printf("RC 2\n");   /* the lex §8 line is out */
			continue;
		}
		sp.s.toks = toks;
		sp.s.n = n;
		sp.s.i = 0;
		sp.expr.s.toks = toks;
		sp.expr.s.n = n;
		sp.expr.s.i = 0;
		if (line[0] == 'D' || line[0] == 'T') {
			int rc_line = 0;

			for (;;) {
				BlccNode **arr = 0;
				int na = 0;
				int rc, j;
				int before = sp.s.i;

				if (blcc_ts_peek(&sp.s, 0)->kind
				    == BLCC_TOK_EOF) {
					break;
				}
				rc = line[0] == 'D'
				    ? blcc_parse_decl(&sp, depth == 0, &arr,
				    &na)
				    : blcc_parse_block_item(&sp, &arr, &na);
				if (rc != 0) {
					printf("RC 2\n");
					rc_line = 1;
					break;
				}
				for (j = 0; j < na; j++) {
					ser_node(arr[j]);
				}
				if (sp.s.i == before) {
					printf("RC 2\n");   /* safety net */
					rc_line = 1;
					break;
				}
			}
			if (!rc_line) {
				printf("RC 0\n");
			}
			continue;
		}
		if (line[0] == 'U') {
			BlccNode *tu = 0;

			if (blcc_parse_tu(&sp, &tu) != 0) {
				printf("RC 2\n");
				continue;
			}
			ser_node(tu);
			printf("RC 0\n");
			continue;
		}
		/* E/F/M rows: the era expression face rides the SAME
		 * parser. T5e adds F (fold_truthy of the parsed
		 * expression, the FULL era python-int print) and M
		 * (the memfold law through the stub host pinned by
		 * tests/test_c_rewrite_fold.py). */
		{
			BlccNode *node = blcc_expr_comma(&sp.expr);
			Tok *trail;

			if (node == 0) {
				printf("RC 2\n");
				continue;
			}
			trail = blcc_ts_peek(&sp.expr.s, 0);
			if (trail->kind != BLCC_TOK_EOF) {
				blcc_diag(&sc, "parse", "e.c", trail->line,
				    trail->col, trail->text,
				    "expected end of expression");
				printf("RC 2\n");
				continue;
			}
			if (line[0] == 'F') {
				__uint128_t bits;
				int sgn;

				if (blcc_fold_truthy128(&sp, node, &bits,
				    &sgn) == 0) {
					printf("FOLD -\n");
				} else {
					printf("FOLD ");
					print_i128(bits, sgn);
					printf("\n");
				}
				printf("RC 0\n");
				continue;
			}
			if (line[0] == 'M') {
				int defined;
				const char *name;
				BlccMemHost mh;
				int fr;

				defined = src[0] == '1' ? 1 : 0;
				if (node->kind != BLCC_AST_CALL
				    || node->n_kids < 1
				    || node->kids[0]->kind
				    != BLCC_AST_IDENT) {
					printf("CALL ?\n");
					printf("RC 0\n");
					continue;
				}
				name = node->kids[0]->text != 0
				    ? node->kids[0]->text : "";
				if (!blcc_mem_visible(name, defined)) {
					printf("CALL %s\n", name);
					printf("RC 0\n");
					continue;
				}
				memset(&mh, 0, sizeof(mh));
				mh.c = &sc;
				mh.p = &sp;
				mh.path = "e.c";
				fr = blcc_mem_fold(&mh, 0, lit_door, node);
				if (fr < 0) {
					blcc_diag(&sc, "sema", "e.c",
					    mh.err_line, mh.err_col,
					    mh.err_found, "%s",
					    mh.err_msg);
					printf("RC 2\n");
					continue;
				}
				if (fr == 0) {
					printf("CALL %s\n", name);
					printf("RC 0\n");
					continue;
				}
				printf("MEM %s\n", name);
				{
					int k;

					for (k = 0; k < mh.n_lines; k++) {
						printf("%s\n",
						    mh.lines[k]);
					}
				}
				printf("RC 0\n");
				continue;
			}
			ser_node(node);
			printf("RC 0\n");
		}
	}
	fflush(stderr);
	dup2(saved_err, 2);
	close(saved_err);
	rd = fopen(epath, "r");
	if (rd != 0) {
		while (fgets(ebuf, sizeof(ebuf), rd) != 0) {
			fprintf(stderr, "!! DiagError: %s", ebuf);
		}
		fclose(rd);
	}
	fflush(stderr);
}

static void mode_expr(void)
{
	static long slab[1 << 18];
	char line[2048];

	blcc_ctx_init(&fx_ctx, slab, sizeof(slab));
	while (fgets(line, sizeof(line), stdin)) {
		char *args[64];
		int na = 0, i;
		char *p;

		i = 0;
		while (line[i] != '\0' && line[i] != '\n') {
			i++;
		}
		line[i] = '\0';
		if (line[0] == '\0' || line[0] == '#') {
			continue;
		}
		if (line[0] == 'E' && (line[1] == ' ' || line[1] == '\0')) {
			/* Source VERBATIM (spaces ride the column law) —
			 * read before the splitter would NUL them. */
			char *id = line + 2, *sp = id;

			while (*sp != '\0' && *sp != ' ') {
				sp++;
			}
			if (*sp != '\0') {
				*sp++ = '\0';
				while (*sp == ' ') {
					sp++;
				}
			}
			expr_case(id, *sp != '\0' ? sp : id);
			continue;
		}
		p = line;
		while (na < 64) {
			while (*p == ' ') {
				p++;
			}
			if (*p == '\0') {
				break;
			}
			args[na++] = p;
			while (*p != '\0' && *p != ' ') {
				p++;
			}
			if (*p == ' ') {
				*p++ = '\0';
			}
		}
		if (na == 0) {
			continue;
		}
		if (na >= 3 && (strcmp(args[0], "T") == 0
		              || strcmp(args[0], "V") == 0)) {
			int ix = 2;
			BlccNode *ty = fx_ty_build(args, &ix);
			FxSym *tbl = strcmp(args[0], "T") == 0 ? fx_tys : fx_vars;
			int *cnt = strcmp(args[0], "T") == 0 ? &fx_ntys : &fx_nvars;

			if (ty != 0 && *cnt < FX_MAX) {
				tbl[*cnt].name = strdup_arena(args[1]);
				tbl[*cnt].ty = ty;
				(*cnt)++;
			}
			continue;
		}
		if (na >= 2 && strcmp(args[0], "F") == 0
		    && fx_nfns < FX_MAX) {
			fx_fns[fx_nfns++] = strdup_arena(args[1]);
		}
	}
}

/* tyexpr prefix builder (shared grammar with the python leg). '+' in
 * a builtin name spells the space of the multi-word spellings. */
static char *strdup_arena(const char *s)
{
	size_t l = strlen(s), i;
	char *out = blcc_arena_alloc(&fx_ctx.arena, l + 1);

	if (out == 0) {
		return (char *)s;  /* §4.1 ICE path; corpus sizes make it dead */
	}
	for (i = 0; i <= l; i++) {
		out[i] = s[i];
	}
	return out;
}

static BlccNode *fx_ty_build(char **a, int *i)
{
	BlccNode *ty;

	if (strcmp(a[*i], "b") == 0 && *i + 1 < 64) {
		const char *nm = a[++*i];
		char *sp = strdup_arena(nm), *q;

		for (q = sp; *q != '\0'; q++) {
			if (*q == '+') {
				*q = ' ';
			}
		}
		ty = blcc_ast_new(&fx_ctx, BLCC_AST_BUILTIN_TYPE, 0, 0, 0);
		ty->text = sp;
		return ty;
	}
	if ((strcmp(a[*i], "s") == 0 || strcmp(a[*i], "u") == 0)
	    && *i + 1 < 64) {
		ty = blcc_ast_new(&fx_ctx, BLCC_AST_STRUCT_TYPE, 0, 0, 0);
		ty->text = strdup_arena(a[++*i]);
		ty->imm = a[*i - 1][0] == 'u';
		return ty;
	}
	if (strcmp(a[*i], "p") == 0) {
		(*i)++;
		ty = blcc_ast_new(&fx_ctx, BLCC_AST_PTR_TYPE, 0, 0, 0);
		blcc_ast_add(&fx_ctx, ty, fx_ty_build(a, i));
		return ty;
	}
	if (strcmp(a[*i], "q") == 0 && *i + 2 < 64) {
		(*i)++;
		ty = blcc_ast_new(&fx_ctx, BLCC_AST_QUALIFIED, 0, 0, 0);
		ty->text = strdup_arena(a[*i]);
		(*i)++;
		blcc_ast_add(&fx_ctx, ty, fx_ty_build(a, i));
		return ty;
	}
	printf("FXFAIL tyexpr\n");
	return 0;
}

int main(int argc, char **argv)
{
	char *no_args[] = {NULL};
	char *version[] = {"blcc", "--version", NULL};
	char *compile[] = {"blcc", "-c", "x.c", "-o", "x.o", NULL};
	char *dup_version[] = {"blcc", "--version", "--version", NULL};

	if (argc > 1 && strcmp(argv[1], "types") == 0) {
		mode_types();
		return 0; /* the rows on stdout + §8 lines on stderr are it */
	}
	if (argc > 1 && strcmp(argv[1], "expr") == 0) {
		mode_expr();
		return 0; /* the T5b differential rows + §8 lines are it */
	}
	if (argc > 1 && strcmp(argv[1], "decl") == 0) {
		mode_decl();
		return 0; /* the T5c differential rows + §8 lines are it */
	}
	if (argc > 1 && strcmp(argv[1], "stmt") == 0) {
		mode_stmt();
		return 0; /* the T5d differential rows + §8 lines are it */
	}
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
	if (argc > 2 && strcmp(argv[1], "lex") == 0) { return mode_lex(argv[2]); }
	if (argc > 1 && strcmp(argv[1], "astkinds") == 0) {
		int k;
		for (k = 0; k < BLCC_AST_N; k++) { printf("%s\n", blcc_ast_kind_name(k)); }
		printf("END\n");
		return 0;
	}
	if (argc > 1 && strcmp(argv[1], "astwalk") == 0) {
		static long aslab[8192];
		BlccCtx c;
		blcc_ctx_init(&c, aslab, sizeof(aslab));
		return blcc_ast_walk(build_mirror(&c), walk_print, 0);
	}
	if (argc > 2 && strcmp(argv[1], "pp") == 0)
		return mode_pp(argc, argv, 0);
	if (argc > 2 && strcmp(argv[1], "ppdeps") == 0)
		return mode_pp(argc, argv, 1);
	if (argc > 1 && strcmp(argv[1], "ppdefs") == 0) {
		static char pdsl[1 << 20];
		BlccCtx c;
		blcc_ctx_init(&c, pdsl, sizeof(pdsl));
		return blcc_pp_dump_defs(&c, argc > 2 ? argv[2] : "");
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

	lexer_checks(); /* T3 LEXER-AST in-process legs */
	ast_checks();
	pp_checks(); /* T4 PREPROC in-process legs (the pinned face) */

	if (fails == 0)
		printf("TEST_MAIN-OK\n");
	return fails ? 1 : 0;
}
