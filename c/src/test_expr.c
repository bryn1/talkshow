/*
 * reason: test-file class (600-line hygiene cap) — the `expr` face's
 * fixture hooks, driver and tyexpr builder are the one face they serve;
 * the serializer the decl/stmt faces SHARE moved to test_ser.c (HY3, MC 13792 phase 2 / card 13843).
 * c/src/test_expr.c — the harness's EXPR differential face: the T5b
 * fixture hooks (fx_*), `expr_case`, the `expr` mode and the tyexpr
 * builder (HY3 split of c/src/test_main.c).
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
		*out = (long)(long long)(unsigned long long)n->imm;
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
	0, fx_is_typename, fx_parse_type,
	0 /* parse_type_cast: T11-pre83 cast face */,
	fx_callable_known, fx_expr_type,
	0 /* parse_stmt_expr: T5d */, fx_fold_truthy,
	0 /* fold_offset: T5e */, 0 /* parse_init: T5c */, 0, 0, 0
};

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

void mode_expr(void)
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

