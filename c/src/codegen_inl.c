/*
 * c/src/codegen_inl.c — the inline-splice pass (MC 13792 phase 2,
 * T11-pre2). Ports blcc/inliner/inliner_mixin.py `_splice_call`
 * (eligibility universe + alpha-renamed param binding + fresh `inlend`
 * epilogue), minus the asm const-fold imm-map (C operands take the
 * runtime slot value instead). reason: ONE splice concern (eligibility,
 * binding, emission, caller-state restore) — >400 lines is that single
 * pass, not a god file; the loop-stack save/restore rides it.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"
#include <string.h>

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

/* Recursive statement walk (era _stmts_of): ONLY statement-position
 * nodes are scanned. Expression subtrees are never entered, so a
 * register-asm/static local or a group label inside an expression-
 * position `({...})` is invisible here exactly as it is to the era
 * _inl_universe (which reads _stmts_of). The W-S scoped label law
 * handles group labels at splice time (cg_walk_labels/cg_label_ref). */
typedef int (*StmtVisit)(BlccNode *n, void *ud);

static int stmt_walk(BlccNode *n, StmtVisit f, void *ud)
{
	long i, nk;

	if (n == 0) {
		return 1;
	}
	if (!f(n, ud)) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_COMPOUND:
		for (i = 0; i < n->n_kids; i++) {
			if (!stmt_walk(n->kids[i], f, ud)) {
				return 0;
			}
		}
		break;
	case BLCC_AST_IF:
		for (i = 1; i < n->n_kids; i++) {
			if (!stmt_walk(n->kids[i], f, ud)) {
				return 0;
			}
		}
		break;
	case BLCC_AST_WHILE:
		if (n->n_kids > 1 && !stmt_walk(n->kids[1], f, ud)) {
			return 0;
		}
		break;
	case BLCC_AST_DO_WHILE:
		if (n->n_kids > 0 && !stmt_walk(n->kids[0], f, ud)) {
			return 0;
		}
		break;
	case BLCC_AST_FOR:
		if (n->n_kids > 0
		    && !stmt_walk(n->kids[n->n_kids - 1], f, ud)) {
			return 0;
		}
		break;
	case BLCC_AST_SWITCH:
		for (i = 1; i < n->n_kids; i++) {
			if (!stmt_walk(n->kids[i], f, ud)) {
				return 0;
			}
		}
		break;
	case BLCC_AST_CASE:
	case BLCC_AST_DEFAULT:
		if (n->n_kids > 0
		    && !stmt_walk(n->kids[n->n_kids - 1], f, ud)) {
			return 0;
		}
		break;
	case BLCC_AST_CASE_RANGE:
		if (n->n_kids > 1 && !stmt_walk(n->kids[1], f, ud)) {
			return 0;
		}
		break;
	case BLCC_AST_LABEL:
		if (n->n_kids > 0 && !stmt_walk(n->kids[0], f, ud)) {
			return 0;
		}
		break;
	case BLCC_AST_STMT_EXPR:
		nk = n->n_kids - (n->imm & 1); /* hidden value expr */
		for (i = 0; i < nk; i++) {
			if (!stmt_walk(n->kids[i], f, ud)) {
				return 0;
			}
		}
		break;
	default:
		break;
	}
	return 1;
}

typedef struct BadCtx { int void_fn; } BadCtx;

static int body_bad_visit(BlccNode *n, void *ud)
{
	BadCtx *b = ud;

	switch (n->kind) {
	case BLCC_AST_GOTO:
	case BLCC_AST_COMPUTED_GOTO:
		return 0;
	case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_LABEL_DECL:
		return 0;
	case BLCC_AST_VAR_DECL:
		if ((n->imm & 1) || cg_attr_has(n, "asm_bind")) {
			return 0;
		}
		break;
	case BLCC_AST_RETURN:
		if (b->void_fn && n->n_kids > 0) {
			return 0; /* value return in void */
		}
		break;
	case BLCC_AST_ASM_STMT:
		if ((n->imm & 2) == 0 && n->len > 0) {
			return 0; /* label section without goto */
		}
		if ((n->imm & 2) != 0 && (n->imm >> 8 & 0xff) > 0) {
			return 0; /* asm goto with outputs (w05) */
		}
		break;
	default:
		break;
	}
	return 1;
}

static int body_bad(BlccNode *n, int void_fn)
{
	BadCtx b;

	b.void_fn = void_fn;
	return !stmt_walk(n, body_bad_visit, &b);
}

/* era _inl_universe is_void: the decayed return type is void. */
static int inl_void_ret(BlccCodegen *g, BlccNode *fd)
{
	const BlccTy *d = cg_conv_ty(g, fd->kids[0]);

	if (d == 0) { return 0; }
	d = cg_decay(g, d);
	while (d != 0 && d->kind == BLCC_TY_QUAL) { d = d->inner; }
	return d != 0 && d->kind == BLCC_TY_BUILTIN && d->bid == BLCC_B_VOID;
}

typedef struct GnCtx { const char **out; int *nout; } GnCtx;

static int gn_visit(BlccNode *n, void *ud)
{
	GnCtx *c = ud;
	long i;

	if (n->kind == BLCC_AST_ASM_STMT && (n->imm & 2) != 0) {
		long nops = (n->imm >> 8 & 0xff) + (n->imm >> 16 & 0xff);
		long nclo = n->imm >> 24 & 0xff;

		for (i = 0; i < (long)n->len; i++) {
			const char *nm = n->kids[nops + nclo + i]->text;
			int k;

			for (k = 0; k < *c->nout; k++) {
				if (strcmp(c->out[k], nm) == 0) {
					break;
				}
			}
			if (k == *c->nout) {
				if (*c->nout >= 32) {
					return 0;
				}
				c->out[(*c->nout)++] = nm;
			}
		}
	}
	return 1;
}

static int inl_collect_gnames(BlccNode *n, const char **out, int *nout)
{
	GnCtx c;

	c.out = out;
	c.nout = nout;
	return stmt_walk(n, gn_visit, &c);
}

typedef struct LblCtx { const char **out; int *nout; } LblCtx;

static int lbl_visit(BlccNode *n, void *ud)
{
	LblCtx *c = ud;
	int k;

	if (n->kind != BLCC_AST_LABEL) {
		return 1;
	}
	for (k = 0; k < *c->nout; k++) {
		if (strcmp(c->out[k], n->text) == 0) {
			return 1;
		}
	}
	if (*c->nout >= 128) {
		return 0;
	}
	c->out[(*c->nout)++] = n->text;
	return 1;
}

static int name_in(const char **v, int n, const char *nm)
{
	int i;

	for (i = 0; i < n; i++) {
		if (strcmp(v[i], nm) == 0) {
			return 1;
		}
	}
	return 0;
}

/* W-R flat-label law (era _inl_universe tail): every statement-position
 * Label def sits directly under the body compound and the def set ==
 * the asm-goto target set exactly. Expression-position group labels
 * stay the W-S scoped-mint law (era _inl_group_defs), never a flat
 * claim. */
static int inl_goto_ok(BlccNode *body)
{
	const char *labels[128], *gnames[128], *top[128];
	int nl = 0, ng = 0, nt = 0, i;
	LblCtx lc;

	lc.out = labels;
	lc.nout = &nl;
	if (!stmt_walk(body, lbl_visit, &lc)) {
		return 0;
	}
	if (!inl_collect_gnames(body, gnames, &ng)) {
		return 0;
	}
	for (i = 0; i < (int)body->n_kids; i++) {
		BlccNode *kid = body->kids[i];

		if (kid->kind == BLCC_AST_LABEL && !name_in(top, nt, kid->text)) {
			if (nt >= 128) {
				return 0;
			}
			top[nt++] = kid->text;
		}
	}
	if (ng > 0) {
		if (nl != nt) {
			return 0; /* asm-goto label below the body top */
		}
		for (i = 0; i < nl; i++) {
			if (!name_in(top, nt, labels[i])) {
				return 0;
			}
		}
		for (i = 0; i < ng; i++) {
			if (!name_in(labels, nl, gnames[i])) {
				return 0; /* target label never defined */
			}
		}
		if (nl != ng) {
			return 0; /* plain label w/o asm-goto */
		}
	} else if (nl > 0) {
		return 0; /* labels without asm-goto stay the CALL law */
	}
	return 1;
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
int active_in_splice(BlccCodegen *g, BlccNode *fd)
{
	return active_has(g, fd->text);
}



/* Splicability over the fd alone (no call site): the cg_inl_splice
 * eligibility universe minus arity / recursion. cg_call consults it
 * to keep a failed splice of a splicable body LOUD (era _inl_map
 * miss falls through to a normal call only when the body cannot
 * splice at all, or a recursion guard fired). */
int cg_inl_splicable(BlccCodegen *g, BlccNode *fd)
{
	long np, i;
	BlccNode *body;
	const BlccTy *ret;

	if (!(fd->imm & (1L << 4))) {
		return 0;
	}
	if (((fd->imm >> 1) & 1) != 0) {
		return 0;
	}
	np = fd->n_kids - 2;
	if (np < 0 || np > 32) {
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
	return body != 0 && body->kind == BLCC_AST_COMPOUND
	    && !body_bad(body, inl_void_ret(g, fd)) && inl_goto_ok(body);
}

/* 1 = the splice universe refuses this fd ONLY on a struct/fp/i128
 * return or parameter (a clean body that cg_inl_splice would never
 * emit but the call law must still resolve — era _inl_map miss with
 * a live call site). Body-shape refusals stay the defer-set. */
int cg_inl_type_refused(BlccCodegen *g, BlccNode *fd)
{
	long np, i;
	const BlccTy *ret;

	np = fd->n_kids - 2;
	if (np < 0 || np > 32) {
		return 0;
	}
	ret = cg_conv_ty(g, fd->kids[0]);
	if (ret != 0 && ty_bad(g, ret)) {
		return 1;
	}
	for (i = 0; i < np; i++) {
		const BlccTy *pt = cg_conv_ty(g, fd->kids[1 + i]->kids[0]);

		if (ty_bad(g, pt)) {
			return 1;
		}
	}
	return 0;
}
int cg_inl_unsplicable_types_only(BlccCodegen *g, BlccNode *fd)
{
	BlccNode *body;

	if (!cg_inl_type_refused(g, fd)) {
		return 0;
	}
	body = fd->kids[fd->n_kids - 1];
	return body != 0 && body->kind == BLCC_AST_COMPOUND
	    && !body_bad(body, inl_void_ret(g, fd)) && inl_goto_ok(body);
}

/* 1 = spliced (or already failed); 0 = not eligible, caller falls
 * through to the normal call path. */
/* T11-pre84: era _inl_imm_off slot-only law — a callee param that the
 * body WRITES (assign/assignop/incdec/asm output or +/= operand) is
 * pinned to its slot, so its caller arg must NOT enter the splice-time
 * imm map (nor the constloc seed). Without this, `if (nid == -1)`
 * inside alloc_pages_node folds against the caller's 0 and drops the
 * `nid = numa_mem_id()` arm the oracle keeps (block_blk-map /
 * mm_readahead RED). */
static void inl_mark_written(BlccNode *n, BlccNode *fd, int np, int *mask)
{
	long i;
	if (n == 0) {
		return;
	}
	if (n->kind == BLCC_AST_ASSIGN || n->kind == BLCC_AST_ASSIGN_OP
	    || n->kind == BLCC_AST_INCDEC) {
		BlccNode *t = n->n_kids > 0 ? n->kids[0] : 0;

		while (t != 0 && t->kind == BLCC_AST_CAST) {
			t = t->n_kids > 1 ? t->kids[1] : 0;
		}
		if (t != 0 && t->kind == BLCC_AST_IDENT && t->text != 0) {
			for (i = 0; i < np; i++)
				if (fd->kids[1 + i]->text != 0
				    && strcmp(fd->kids[1 + i]->text, t->text) == 0) {
					mask[i] = 1;
				}
		}
	}
	if (n->kind == BLCC_AST_ASM_STMT) {
		int n_out = (int)(n->imm >> 8 & 0xff);
		int n_ins = (int)(n->imm >> 16 & 0xff);
		int k;

		for (k = 0; k < n_out + n_ins && k < n->n_kids; k++) {
			BlccNode *op = n->kids[k];
			BlccNode *e;
			int writes = k < n_out;

			if (op == 0 || op->kind != BLCC_AST_ASM_OPERAND
			    || op->n_kids == 0) {
				continue;
			}
			if (!writes && op->n_kids > 1) {
				const char *c = op->kids[1]->text;

				if (c != 0 && (strchr(c, '=') != 0
				    || strchr(c, '+') != 0)) {
					writes = 1;
				}
			}
			if (!writes) {
				continue;
			}
			e = op->kids[0];
			while (e != 0 && e->kind == BLCC_AST_CAST) {
				e = e->n_kids > 1 ? e->kids[1] : 0;
			}
			if (e != 0 && e->kind == BLCC_AST_IDENT && e->text != 0) {
				for (i = 0; i < np; i++)
					if (fd->kids[1 + i]->text != 0
					    && strcmp(fd->kids[1 + i]->text, e->text) == 0) {
						mask[i] = 1;
					}
			}
		}
	}
	for (i = 0; i < n->n_kids; i++) {
		inl_mark_written(n->kids[i], fd, np, mask);
	}
}

int cg_inl_splice(BlccCodegen *g, BlccNode *call, BlccNode *fd)
{
	long np, nargs, i;
	BlccNode *body;
	const BlccTy *ret;
	const char *save_ep;
	const BlccTy *save_ret, *save_sret;
	BlccLoc *save_loc;
	int save_nloc, save_loops, save_rn, save_lab_n, save_imm_n, save_inl_arg, save_inl_arg_n;
	int save_imm_lo, save_imm_hi;
	int written[32];
	long save_nclo;
	BlccLoop save_loops_arr[16];
	long frame_save;
	char *renames[32];
	const char *fresh;

	if (!(fd->imm & (1L << 4))) { return 0;
	}
	if (fd->imm & (1L << 21)) { return 0; /* T11-pre70: address-taken */
	}
	if (((fd->imm >> 1) & 1) != 0) { return 0;
	}
	if (active_has(g, fd->text)) { return 0; }
	np = (fd->imm & (1L << 4)) ? fd->n_kids - 2 : fd->n_kids - 1;
	nargs = call->n_kids - 1;
	if (nargs != np) { return 0; }
	if (np > 32) {
		return 0;
	}
	ret = cg_conv_ty(g, fd->kids[0]);
	if (ret != 0 && ty_bad(g, ret)) { return 0; }
	for (i = 0; i < np; i++) {
		const BlccTy *pt = cg_conv_ty(g, fd->kids[1 + i]->kids[0]);

		if (ty_bad(g, pt)) { return 0; }
	}
	body = fd->kids[fd->n_kids - 1];
	if (body == 0 || body->kind != BLCC_AST_COMPOUND) { return 0; }
	if (body_bad(body, inl_void_ret(g, fd))) { return 0; }
	if (!inl_goto_ok(body)) { return 0; }
	for (i = 0; i < np; i++) written[i] = 0;
	inl_mark_written(body, fd, (int)np, written);
	save_ep = g->epilogue;
	save_ret = g->ret_ty;
	save_sret = g->sret;
	save_nloc = g->n_loc;
	save_loops = g->n_loops;
	memcpy(save_loops_arr, g->loops, sizeof(BlccLoop) * (size_t)save_loops);
	save_rn = g->inl_n;
	save_inl_arg = g->inl_arg;
	save_inl_arg_n = g->inl_arg_n;
	/* Rename entries added by THIS splice start at the saved
	 * inl_n; arg emission must not see them (see param loop).
	 * A splice nested inside an arg expression stays under the
	 * enclosing arg boundary: entries added since that boundary
	 * (the outer splice's just-bound params) are not in the
	 * caller scope the arg is emitted in. */
	if (!g->inl_arg) {
		g->inl_arg_n = g->inl_n;
	}
	save_lab_n = g->inl_lab_n;
	save_imm_n = g->inl_imm_n;
	save_imm_lo = g->inl_imm_lo;
	save_imm_hi = g->inl_imm_hi;
	save_nclo = g->n_clo;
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
	g->inl_base = g->n_loc;
	/* W-R per-site label mint (era _inl_site_body): sorted goto
	 * names, fresh cg_label("inl_"+nm) each, registered flat
	 * (depth 0) via the inl_lab table for the body emission. */
	{
		const char *gn[32];
		int ng = 0, a, b;

		if (!inl_collect_gnames(body, gn, &ng)) {
			return 0;
		}
		for (a = 1; a < ng; a++) {
			const char *tmp = gn[a];

			for (b = a - 1; b >= 0 && strcmp(gn[b], tmp) > 0;
			     b--) {
				gn[b + 1] = gn[b];
			}
			gn[b + 1] = tmp;
		}
		for (a = 0; a < ng; a++) {
			if (g->inl_lab_n >= 32) {
				return 0;
			}
			g->inl_lab_from[g->inl_lab_n] = gn[a];
			g->inl_lab_to[g->inl_lab_n] =
			    cg_label(g, cg_fmt(g->c, "inl_%s", gn[a]));
			g->inl_lab_n++;
		}
	}
	for (i = 0; i < np; i++) {
		BlccNode *wrap = fd->kids[1 + i];
		BlccNode *arg = call->kids[1 + i];
		const BlccTy *pty = cg_conv_ty(g, wrap->kids[0]);
		long off;
		int k = 1;
		char *nm;
		int have_fv = 0;
		long fv_seed = 0;

		if (wrap->text == 0) {
			return 0;
		}
		/* T11-pre24: fold the caller arg into the asm imm-map
		 * (era _inl_imm) before binding the runtime slot. */
		{
			int is_sym;
			long fv;
			const char *fsn;
			long fso;

			g->inl_arg = 1; /* arg expr: caller scope (see codegen_value.c);
			 * asm_fold must run under it too — typing an arg
			 * against this splice's own just-bound params would
			 * poison the cg_expr_ty cache for the operand node. */
			if (asm_fold(g, arg, &is_sym, &fv, &fsn, &fso)
			    && !is_sym) {
				have_fv = 1; fv_seed = fv;
			}
			/* T11-pre78-r2: full fold (arithmetic/shifts) for the
			 * constloc seed — asm_fold answers literals only. */
			if (!have_fv && cg_asm_const_fold(g, arg, &fv_seed))
				have_fv = 1;
			/* T11-pre84: the SAME folded arg seeds the splice-time
			 * imm map (era _inl_imm: Python's _asm_fold falls back
			 * to _fold_const, so enum/constant args answer there
			 * even when the C asm_fold's literal arms do not). */
			if (have_fv && !written[i] && g->inl_imm_n < 32) {
				g->inl_imm_name[g->inl_imm_n] = wrap->text;
				g->inl_imm_val[g->inl_imm_n] = fv_seed;
				g->inl_imm_n++;
			}
		}
		cg_expr(g, arg);
		g->inl_arg = 0;
		if (g->fail) {
			goto done;
		}
		cg_conv(g, pty, arg);
		if (g->fail) {
			goto done;
		}
		off = cg_slot(g, pty, wrap);
		/* Python _splice_call law: the evaluated arg rides %rax and
		 * is stored into the fresh param slot — binding alone
		 * leaves the slot uninitialized for the spliced body. */
		cg_e(g, cg_fmt(g->c, "movq %%rax, %ld(%%rbp)", (long)off));
		nm = cg_fmt(g->c, "%s__blccinl%ld", wrap->text, (long)k);
		while (cg_loc_find(g, nm) != 0) {
			k++;
			nm = cg_fmt(g->c, "%s__blccinl%ld", wrap->text, (long)k);
		}
		cg_loc_bind(g, nm, off, pty, wrap->kids[0]);
		if (have_fv && !written[i]) cg_constloc_seed(g, nm, fv_seed, wrap->kids[0]);
		if (g->inl_n < 32) {
			g->inl_from[g->inl_n] = wrap->text;
			g->inl_to[g->inl_n] = nm;
			g->inl_n++;
		}
		(void)renames;
	}
	/* T11-pre84: the spliced body now sees ONLY this splice's
	 * imm entries (the args above saw the enclosing window). */
	g->inl_imm_lo = save_imm_n;
	g->inl_imm_hi = g->inl_imm_n;
	/* Reset the loop stack only for the spliced body itself: the
	 * goto-collection refusals above fall through to the normal
	 * call path, and the caller's loop context must survive them
	 * (a refused splice that zeroed n_loops made every later
	 * break/continue in the caller read as outside a loop). */
	g->n_loops = 0;
	cg_walk_labels(g, body, g->n_se);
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
	/* Restore the caller's loop entries, not just the count: the
	 * body emission above reset n_loops and may have pushed (and
	 * popped) its own entries over the caller's slots, so a
	 * count-only restore left a spliced switch's step-less entry
	 * in the caller's slot and every later break/continue read
	 * as outside a loop. */
	memcpy(g->loops, save_loops_arr, sizeof(BlccLoop) * (size_t)save_loops);
	g->n_loops = save_loops;
	g->n_clo = save_nclo; /* T11-pre78-r2: seeded splice params die here */
	g->inl_n = save_rn;
	g->inl_arg = save_inl_arg;
	g->inl_arg_n = save_inl_arg_n;
	g->inl_lab_n = save_lab_n;
	g->inl_imm_n = save_imm_n;
	g->inl_imm_lo = save_imm_lo;
	g->inl_imm_hi = save_imm_hi;
	(void)frame_save; /* frame grows monotonically, era law:
	 * _splice_call only reclaims fn.frame under the
	 * _sched_frame_reuse TU gate, which the C census inputs
	 * (clean .c streams) never trigger. */
	return 1;
}
