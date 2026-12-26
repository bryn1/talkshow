/*
 * c/src/test_ser.c — the harness's node serializer: the era _dump
 * mirror the `expr`/`decl`/`stmt` differential faces share (HY3 split of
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

/* Serializer: one row per node, preorder, kids in the pinned era
 * child order (parser.h/expr_parser.c child law = the ast.py FIELD
 * order). The python leg mirrors this face row-for-row.
 * The era dump law: value rows print the SIGNED-64 WRAP of the era
 * value (era _dump `_m64` / `%d`). T3g widened the imm carriage
 * (ast.h) — these bytes do NOT change: erav() is the era _m64. */
static long erav(__int128_t v)
{
	return (long)(long long)(unsigned long long)v;
}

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
		return (long)(n->n_kids - (n->imm & 1));
	}
	if (n->kind == BLCC_AST_CASE_RANGE) {
		return n->n_kids - 1;
	}
	return n->n_kids;
}

void ser_node(BlccNode *n)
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
		printf(" %s %ld", n->text, erav(n->imm));
		break;
	case BLCC_AST_SELECT:
		printf(" %ld %s", erav(n->imm), n->text);
		break;
	case BLCC_AST_INT_LIT:
		printf(" %ld %s", erav(n->imm), n->text);
		break;
	case BLCC_AST_CHAR_LIT:
		printf(" %ld", erav(n->imm));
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
		printf(" %ld", erav(n->imm));
		break;
	case BLCC_AST_STRUCT_TYPE:
		printf(" %s %ld", n->text, erav(n->imm));
		break;
	case BLCC_AST_ARRAY_TYPE:
		printf(" %ld", erav(n->imm));   /* the fam flag */
		break;
	case BLCC_AST_FUNC_TYPE:
		printf(" %ld %ld", erav(n->imm & 1), erav((n->imm >> 1) & 1));
		break;
	case BLCC_AST_VAR_DECL:
		printf(" %s %ld %ld", n->text, erav(n->imm & 1),
		    erav((n->imm >> 1) & 1));
		break;
	case BLCC_AST_TYPEDEF_DECL:
		printf(" %s", n->text);
		break;
	case BLCC_AST_FUNC_DECL:
		printf(" %s %ld %ld %s", n->text, erav(n->imm & 1),
		    erav((n->imm >> 1) & 1),
		    (const char *[]){ "-", "inline", "static-inline",
			"extern-inline" }[(n->imm >> 2) & 3]);
		break;
	case BLCC_AST_STRUCT_DECL:
		printf(" %s %ld %ld", n->text, erav((n->imm >> 1) & 1),
		    erav(n->imm & 1));
		break;
	case BLCC_AST_DESIG:
		printf(" %s", n->text);
		break;
	case BLCC_AST_CASE:
		printf(" %ld", erav(n->imm));      /* the W-Z converted val */
		break;
	case BLCC_AST_CASE_RANGE:
		printf(" %ld %ld", erav(n->imm), erav(n->kids[0]->imm));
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
			    n->kids[i]->imm > 0 ? erav(n->kids[i]->imm - 1) : -1);
			printf("\n");
			ser_node(n->kids[i]->kids[0]);
		}
		return;
	}
	if (n->kind == BLCC_AST_ENUM_DECL) {
		for (i = 0; i < n->n_kids; i++) {
			printf("K %s %ld\n", n->kids[i]->text,
			    erav(n->kids[i]->imm));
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

