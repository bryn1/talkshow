/*
 * c/src/test_lexer.c — the harness's LEXER-AST face: the `lex` mode,
 * the AST mirror/walk faces and the T3 in-process legs (HY3 split of
 * c/src/test_main.c, MC 13792 phase 2 / card 13843).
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

/* ---- T3 LEXER-AST faces (port laws: lexer.c/ast.c file headers) --------- */

static BlccCtx g_lc; /* the lex-mode ctx, shared with print_tokline */

/* The serializer the python oracle leg mirrors (kind line col len imm).
 * The imm print keeps the era DUMP display law — the signed-64 wrap
 * (the python mirror maps the same way). T3g widened the Tok imm
 * CARRIAGE to unsigned long long; these bytes do NOT change. */
static void print_tokline(const Tok *t)
{
	unsigned long i;
	printf("%s %d %d %lu %ld ", blcc_tok_kind_name(t->kind), t->line,
	       t->col, (unsigned long)t->len,
	       (long)(long long)(unsigned long long)t->imm);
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

int mode_lex(const char *path)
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
BlccNode *build_mirror(BlccCtx *c)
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

int walk_print(BlccNode *n, void *ud)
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

void ast_checks(void)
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

void lexer_checks(void)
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

