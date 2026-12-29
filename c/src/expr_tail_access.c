/*
 * c/src/expr_tail_access.c — the INDEX/SELECT access face (MC 13792
 * phase 2 / T11-pre12): era _ex_index/_ex_select — address, then
 * content load unless the result is an array. Split from
 * expr_emit_tail.c at 600 lines; bitfield SELECTs ride cg_bf_read.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
/* era _ex_index / _ex_select: address, then content load unless
 * the result is an array (decays to the address itself). */
void cg_ex_access(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *ty = cg_expr_ty(g, n);

	if (n->kind == BLCC_AST_SELECT && cg_bf_read(g, n)) {
		return; /* bitfield read handled */
	}
	cg_ex_addr(g, n);
	if (g->fail) {
		return;
	}
	if (ty == 0 || ty->kind == BLCC_TY_ARRAY) {
		return;
	}
	cg_load(g, ty, "(%rax)", n);
}
