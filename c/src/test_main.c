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
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"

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

	if (fails == 0)
		printf("TEST_MAIN-OK\n");
	return fails ? 1 : 0;
}
