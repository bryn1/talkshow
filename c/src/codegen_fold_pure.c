/*
 * c/src/codegen_fold_pure.c — the effect-free subtree question (era
 * blcc/types/_fold_pure.py) + the body-bearing callee lookup shared
 * with the const-stub CALL fold in codegen_fold.c. One concern: may
 * the fold drop this operand without evaluating it (the &&/||
 * constant side and the AND-WITH-ZERO identity ask).
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* cg_sig_get returns the FIRST entry (a prototype has no body); this
 * scans for the body-bearing definition, the Python funcs-dict
 * last-wins posture. */
BlccNode *cg_fold_find_body(BlccCodegen *g, const char *name)
{
	long i;

	for (i = 0; i < g->n_sig; i++) {
		if (strcmp(g->sig_name[i], name) == 0
		    && (g->sig_fd[i]->imm & (1L << 4))) {
			return g->sig_fd[i];
		}
	}
	return 0;
}

/* Effect-free subtree question: a call is pure only when its callee is
 * a TU-static body that is itself pure (cycle guarded); every other
 * effect-carrying kind refuses. */
static int fold_pure_d(BlccCodegen *g, BlccNode *n, const char **seen,
    int nseen)
{
	long i;
	BlccNode *fd;
	const char *name;
	const char *next[32];

	if (n == 0) {
		return 1;
	}
	switch (n->kind) {
	case BLCC_AST_CALL:
		if (n->n_kids < 1 || n->kids[0]->kind != BLCC_AST_IDENT
		    || n->kids[0]->text == 0) {
			return 0;
		}
		name = n->kids[0]->text;
		for (i = 0; i < nseen; i++) {
			if (strcmp(seen[i], name) == 0) {
				return 0;
			}
		}
		if (nseen >= 32) {
			return 0;
		}
		fd = cg_fold_find_body(g, name);
		if (fd == 0 || !(fd->imm & 1)
		    || !(fd->imm & (1L << 4))
		    || cg_attr_has(fd, "weak")
		    || cg_attr_has(fd, "asm_bind")) {
			return 0;
		}
		for (i = 0; i < nseen; i++) {
			next[i] = seen[i];
		}
		next[nseen] = name;
		if (!fold_pure_d(g, fd->kids[fd->n_kids - 1], next,
		    nseen + 1)) {
			return 0;
		}
		break;
	case BLCC_AST_ASSIGN:
	case BLCC_AST_ASSIGN_OP:
	case BLCC_AST_INCDEC:
	case BLCC_AST_ASM_STMT:
	case BLCC_AST_STMT_EXPR:
	case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_COMPUTED_GOTO:
	case BLCC_AST_COMPOUND_LIT:
		return 0;
	default:
		break;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (!fold_pure_d(g, n->kids[i], seen, nseen)) {
			return 0;
		}
	}
	return 1;
}

int cg_fold_pure(BlccCodegen *g, BlccNode *n)
{
	return fold_pure_d(g, n, 0, 0);
}
