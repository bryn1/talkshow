/*
 * c/src/codegen_inl.c — the inline-splice pass (MC 13792 phase 2,
 * T11-pre2). Ports the codegen-time splice of
 * blcc/inliner/inliner_mixin.py `_splice_call` (eligibility universe
 * + alpha-renamed param binding + fresh `inlend` epilogue), minus
 * the asm const-fold imm-map (C operands take the runtime slot
 * value instead). One concern: decide eligibility, bind args, emit
 * the callee body, restore caller state.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* A type the splice universe refuses: fp, struct, i128 (era
 * _inl_universe). Arrays are allowed (they decay to pointers). */
static int ty_bad(BlccCodegen *g, const BlccTy *t)
{
	const BlccTy *d;

	if (t == 0) {
		return 1;
	}
	d = cg_decay(g, t);
	while (d != 0 && d->kind == BLCC_TY_QUAL) {
		d = d->inner;
	}
	if (d == 0 || d->kind == BLCC_TY_STRUCT) {
		return 1;
	}
	if (cg_ty_is_fp(d)) {
		return 1;
	}
	if (d->kind == BLCC_TY_BUILTIN && d->bid == BLCC_B_I128) {
		return 1;
	}
	return 0;
}

/* Recursive body scan: goto / labels / computed goto / asm-goto /
 * static locals refuse the splice (era _inl_universe). */
static int body_bad(BlccNode *n)
{
	long i;

	if (n == 0) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_GOTO:
	case BLCC_AST_LABEL:
	case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_LABEL_DECL:
	case BLCC_AST_COMPUTED_GOTO:
		return 1;
	case BLCC_AST_VAR_DECL:
		if ((n->imm & 1) != 0) {
			return 1; /* static local */
		}
		break;
	case BLCC_AST_ASM_STMT:
		if ((n->imm & 2) != 0) {
			return 1; /* asm goto */
		}
		break;
	default:
		break;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (body_bad(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

static int active_has(BlccCodegen *g, const char *name)
{
	int i;

	for (i = 0; i < g->inl_active_n; i++) {
		if (strcmp(g->inl_active[i], name) == 0) {
			return 1;
		}
	}
	return 0;
}

/* 1 = spliced (or already failed); 0 = not eligible, caller falls
 * through to the normal call path. */
int cg_inl_splice(BlccCodegen *g, BlccNode *call, BlccNode *fd)
{
	long np, nargs, i;
	BlccNode *body;
	const BlccTy *ret;
	const char *save_ep;
	const BlccTy *save_ret, *save_sret;
	BlccLoc *save_loc;
	int save_nloc, save_loops, save_rn;
	long frame_save;
	char *renames[32];
	const char *fresh;

	if (!(fd->imm & (1L << 4))) {
		return 0;
	}
	if (((fd->imm >> 1) & 1) != 0) {
		return 0;
	}
	if (active_has(g, fd->text)) {
		return 0; /* call cycles stay the CALL law */
	}
	np = (fd->imm & (1L << 4)) ? fd->n_kids - 2 : fd->n_kids - 1;
	nargs = call->n_kids - 1;
	if (nargs != np) {
		return 0;
	}
	if (np > 32) {
		return 0;
	}
	ret = cg_conv_ty(g, fd->kids[0]);
	if (ret != 0 && ty_bad(g, ret)) {
		return 0;
	}
	for (i = 0; i < np; i++) {
		const BlccTy *pt = cg_conv_ty(g, fd->kids[1 + i]->kids[0]);

		if (ty_bad(g, pt)) {
			return 0;
		}
	}
	body = fd->kids[fd->n_kids - 1];
	if (body == 0 || body->kind != BLCC_AST_COMPOUND
	    || body_bad(body)) {
		return 0;
	}
	save_ep = g->epilogue;
	save_ret = g->ret_ty;
	save_sret = g->sret;
	save_nloc = g->n_loc;
	save_loops = g->n_loops;
	save_rn = g->inl_n;
	frame_save = g->frame;
	save_loc = blcc_arena_alloc(&g->c->arena,
	    sizeof(BlccLoc) * (size_t)(save_nloc > 0 ? save_nloc : 1));
	for (i = 0; i < save_nloc; i++) {
		save_loc[i] = g->loc[i];
	}
	g->inl_active[g->inl_active_n++] = fd->text;
	g->epilogue = cg_label(g, "inlend");
	g->ret_ty = ret;
	g->sret = 0;
	g->n_loops = 0;
	g->inl_base = g->n_loc;
	for (i = 0; i < np; i++) {
		BlccNode *wrap = fd->kids[1 + i];
		BlccNode *arg = call->kids[1 + i];
		const BlccTy *pty = cg_conv_ty(g, wrap->kids[0]);
		long off;
		int k = 1;
		char *nm;

		if (wrap->text == 0) {
			return 0;
		}
		cg_expr(g, arg);
		if (g->fail) {
			goto done;
		}
		cg_conv(g, pty, arg);
		if (g->fail) {
			goto done;
		}
		off = cg_slot(g, pty, wrap);
		nm = cg_fmt(g->c, "%s__blccinl%ld", wrap->text, (long)k);
		while (cg_loc_find(g, nm) != 0) {
			k++;
			nm = cg_fmt(g->c, "%s__blccinl%ld", wrap->text, (long)k);
		}
		cg_loc_bind(g, nm, off, pty, wrap->kids[0]);
		if (g->inl_n < 32) {
			g->inl_from[g->inl_n] = wrap->text;
			g->inl_to[g->inl_n] = nm;
			g->inl_n++;
		}
		(void)renames;
	}
	cg_stmt(g, body);
	if (g->fail) {
		goto done;
	}
	fresh = g->epilogue;
	cg_line(g, cg_fmt(g->c, "%s:", fresh));
done:
	g->inl_active_n--;
	g->epilogue = save_ep;
	g->ret_ty = save_ret;
	g->sret = save_sret;
	g->n_loc = save_nloc;
	for (i = 0; i < save_nloc; i++) {
		g->loc[i] = save_loc[i];
	}
	g->n_loops = save_loops;
	g->inl_n = save_rn;
	(void)frame_save; /* frame grows monotonically, era law */
	return 1;
}
