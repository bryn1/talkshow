/*
 * c/src/expr_stmtexpr_ty.c — statement-expression typing scope
 * (T11-pre11, MC 13792): era _ty_stmtexpr's group-local pre-bind.
 * Split from expr_codegen.c to keep it under the 600-line hard
 * limit; cg_expr_ty owns the STMT_EXPR case and calls this.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

void cg_se_collect(BlccCodegen *g, BlccNode *s)
{
	int i;

	if (s == 0) {
		return;
	}
	if (s->kind == BLCC_AST_VAR_DECL) {
		if (s->text != 0 && s->n_kids > 0) {
			const BlccTy *ty = cg_conv_ty(g, s->kids[0]);

			if (ty != 0) {
				cg_loc_bind(g, s->text, 0, ty, 0);
			}
		}
		return;
	}
	switch (s->kind) {
	case BLCC_AST_COMPOUND:
	case BLCC_AST_IF:
	case BLCC_AST_WHILE:
	case BLCC_AST_DO_WHILE:
	case BLCC_AST_FOR:
	case BLCC_AST_SWITCH:
	case BLCC_AST_CASE:
	case BLCC_AST_CASE_RANGE:
	case BLCC_AST_DEFAULT:
	case BLCC_AST_LABEL:
		for (i = 0; i < s->n_kids; i++) {
			cg_se_collect(g, s->kids[i]);
		}
		return;
	case BLCC_AST_STMT_EXPR:
		for (i = 0; i < (s->imm & 1 ? s->n_kids - 1 : s->n_kids); i++) {
			cg_se_collect(g, s->kids[i]);
		}
		return;
	default:
		return;
	}
}

const BlccTy *cg_member_ty(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *bt = cg_decay(g, cg_expr_ty(g, n->kids[0]));

	const BlccTy *r;
	BlccTyLayout out;

	if (bt == 0) {
		return 0;
	}
	if (n->imm != 0) {
		if (bt->kind != BLCC_TY_PTR) {
			return 0;
		}
		bt = cg_decay(g, bt->inner);
	}
	while (bt->kind == BLCC_TY_QUAL) {
		bt = bt->inner; /* era W-X: the door unwraps */
	}
	if (bt->kind != BLCC_TY_STRUCT) {
		return 0;
	}
	(void)out; /* type lookup needs only the registry, not layout */
	/* era _member_ty: _untype(mtype) — top-level qualifiers
	 * drop (e.g. `const unsigned int` answers unsigned, so
	 * _load zero-extends, not sign-extends). */
	r = cg_sd_member(g, cg_sd_find(g, bt->tag), n->text);
	while (r != 0 && r->kind == BLCC_TY_QUAL) {
		r = r->inner;
	}
	return r;
}

/* era _ty Select: an unnamed (anonymous union/struct) member is
 * transparent — search inside it, recursively. */

/* era _ty_stmtexpr: the final expression's type, resolved with
 * the group's declarations pre-bound (typing only, off=0); the
 * caller restores n_loc after — emission re-binds with slots. */
const BlccTy *cg_stmtexpr_ty(BlccCodegen *g, BlccNode *n)
{
	int save, i;
	const BlccTy *r;
	int bid;

	if (!(n->imm & 1) || n->n_kids == 0) {
		bid = blcc_ty_builtin_id("void");
		return bid >= 0 ? blcc_ty_builtin(g->c, bid, g->path,
		    n->line, n->col) : 0;
	}
	save = g->n_loc;
	for (i = 0; i < n->n_kids - 1; i++) {
		cg_se_collect(g, n->kids[i]);
	}
	r = cg_expr_ty(g, n->kids[n->n_kids - 1]);
	g->n_loc = save;
	return r;
}
