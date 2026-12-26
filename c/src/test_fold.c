/*
 * c/src/test_fold.c — the harness's FOLD face furniture: the full era
 * python-int print and the literal door the `stmt` mode's F/M rows ride
 * (T5e; HY3 split of c/src/test_main.c, MC 13792 phase 2 / card 13843).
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

/* T5e helpers: the FULL era python-int print (128-bit decimal, sign
 * kept — the era prints str(python int) for the fold face; T3g widened
 * the imm carriage to the era-exact values, the fold face prints them
 * byte-exact) and the literal door the mem law's size/fill reads ride
 * (the stub host's _fold_const; the long faces keep the era's signed-64
 * wrap bytes). */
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

void print_i128(__uint128_t bits, int sgn)
{
	if (sgn && ((__int128_t)bits) < 0) {
		putchar('-');
		print_u128((__uint128_t)0 - bits);
		return;
	}
	print_u128(bits);
}

long lit_door(void *ud, const BlccNode *n, int *ok)
{
	(void)ud;
	if (n->kind == BLCC_AST_INT_LIT || n->kind == BLCC_AST_CHAR_LIT) {
		*ok = 1;
		return (long)(long long)(unsigned long long)n->imm;
	}
	if (n->kind == BLCC_AST_UNARY && n->n_kids == 1
	    && n->text != 0 && strcmp(n->text, "-") == 0
	    && (n->kids[0]->kind == BLCC_AST_INT_LIT
	        || n->kids[0]->kind == BLCC_AST_CHAR_LIT)) {
		*ok = 1;
		return (long)(long long)(unsigned long long)(-n->kids[0]->imm);
	}
	*ok = 0;
	return 0;
}

