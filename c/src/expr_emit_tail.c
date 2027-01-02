/*
 * reason: ONE lvalue-tail face (era _emit_addr/_ex_assign) — the
 * address/assign/incdec arms ride this file with their dispatch,
 * not a second home; >400 lines is that single face.
 * c/src/expr_emit_tail.c — the lvalue tail (MC 13792 phase 2 / T7a):
 * era expr_emitter.py _emit_addr + _ex_index/_ex_select/_ex_assign/
 * _ex_assignop/_ex_incdec, minus the bitfield / i128 / aggregate /
 * asm-regasm arms (all LOUD via cg_ice, named in
 * .tmp/T7a-evidence.md). Local-slot targets only: globals ride
 * T7a-DEFERRED (the data face owns the symbol table law).
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
extern int strcmp(const char *a, const char *b);
static int is_uns(const BlccTy *ty)
{
	return ty != 0 && blcc_ty_is_unsigned(ty);
}
static int is_i128t(const BlccTy *ty)
{
	return ty != 0 && blcc_ty_is_i128(ty);
}
/* era _member_off: layout slot offset, bitfields LOUD. */
static long member_off(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *bt = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	BlccTyLayout out;
	if (bt == 0) {
		return -1;
	}
	if (n->imm != 0) {
		if (bt->kind != BLCC_TY_PTR) {
			return -1;
		}
		bt = cg_decay(g, bt->inner);
	}
	while (bt->kind == BLCC_TY_QUAL) {
		bt = bt->inner; /* era W-X: the door unwraps */
	}
	if (bt->kind != BLCC_TY_STRUCT
	    || blcc_ty_layout(&g->tm, bt, 0, &out) != 0) {
		return -1;
	}
	{
		int i;
		for (i = 0; i < out.n_slots; i++) {
			if (out.slots[i].name != 0
			    && strcmp(out.slots[i].name, n->text) == 0) {
				if (out.slots[i].is_bit) {
					cg_ice(g, "bitfield member (T7a deferred)");
					return -1;
				}
				return out.slots[i].off;
			}
		}
		/* era _member_off_ty flat arm: names PROMOTED from anonymous
		 * nested members live only in the layout's flat offs map
		 * (biosregs.ax inside a union of anonymous structs) — the
		 * slots carry only the anonymous member itself. */
		for (i = 0; i < out.n_offs; i++) {
			if (out.offs[i].name != 0
			    && strcmp(out.offs[i].name, n->text) == 0) {
				return out.offs[i].off;
			}
		}
	}
	return -1;
}
/* era _emit_addr on the local / deref / index / select shapes. */
void cg_ex_addr(BlccCodegen *g, BlccNode *n)
{
	if (n == 0) {
		cg_ice(g, "address shape (T7a deferred)");
		return;
	}
	switch (n->kind) {
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);
		int gi;
		if (l != 0 && l->reg != 0) {
			/* T11-pre16 §3.10/S17: a bind has no storage
			 * object; &bind is 0-site, loud. */
			cg_err(g, n, "asm", l->reg,
			    "address of a §3.10 register-asm variable: "
			    "the value has no storage object");
			return;
		}
		if (l != 0) {
			cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax",
			    l->off));
			return;
		}
		/* §1c: a function-scope static's address is rip-rel
		 * through its TU symbol (locals-first, above). */
		{
			const BlccStatic *st = cg_static_find(g, n->text);
			if (st != 0) {
				cg_e(g, cg_fmt(g->c,
				    "leaq %s(%%rip), %%rax", st->sym));
				return;
			}
		}
		/* T11-pre: a file-scope object's address is rip-rel. */
		gi = df_gl_find(g, n->text);
		if (gi >= 0) {
			cg_e(g, cg_fmt(g->c, "leaq %s(%%rip), %%rax",
			    n->text));
			return;
		}
		if (cg_sig_get(g, n->text) != 0) {
			cg_e(g, cg_fmt(g->c, "movq $%s, %%rax", n->text));
			return;
		}
		cg_ice(g, "address global (T7a deferred)");
		return;
	}
	case BLCC_AST_COMPOUND_LIT: {
		const BlccTy *ty;
		long off;
		BlccNode *init;
		if (n->n_kids < 2) {
			cg_ice(g, "compound literal (T11-pre10)");
			return;
		}
		ty = cg_conv_ty(g, n->kids[0]);
		while (ty != 0 && ty->kind == BLCC_TY_QUAL) {
			ty = ty->inner;
		}
		init = n->kids[1];
		if (ty != 0 && ty->kind == BLCC_TY_ARRAY
		    && ty->arrkind == BLCC_ARR_INCOMPLETE) {
			long cnt = 0;
			if (init->kind == BLCC_AST_STR_LIT) {
				cnt = (long)init->len + 1;
			} else if (init->kind == BLCC_AST_INIT_LIST) {
				cnt = init->n_kids;
			} else {
				cg_ice(g, "compound literal (T11-pre10)");
				return;
			}
			ty = blcc_ty_array(g->c, ty->inner, cnt, BLCC_ARR_OK,
			    g->path, n->line, n->col);
		}
		if (ty == 0) {
			cg_ice(g, "compound literal (T11-pre10)");
			return;
		}
		if (ty->kind != BLCC_TY_ARRAY && ty->kind != BLCC_TY_STRUCT) {
			if (init->kind == BLCC_AST_INIT_LIST) {
				if (init->n_kids != 1) {
					cg_ice(g, "compound literal (T11-pre10)");
					return;
				}
				init = init->kids[0];
			}
			off = cg_slot(g, ty, n);
			cg_expr(g, init);
			cg_conv(g, ty, n);
			cg_expr_store(g, ty, cg_fmt(g->c, "%ld(%%rbp)", off),
			    "%rax", n);
			cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax", off)); return; }
		off = cg_slot(g, ty, n);
		cg_zero_local(g, off, cg_size(g, ty, n));
		cg_init_local_at(g, ty, off, n->kids[1], n);
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax", off));
		return;
	}
	case BLCC_AST_UNARY:
		if (strcmp(n->text, "*") == 0) {
			cg_expr(g, n->kids[0]);
			return;
		}
		break;
	case BLCC_AST_INDEX: {
		const char *t;

		if (n->n_kids < 2 || n->kids[0] == 0 || n->kids[1] == 0) {
			cg_ice(g, "address shape (T7a deferred)");
			return;
		}
		cg_expr(g, n->kids[0]);
		t = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, n->kids[1]);
		{
			/* era _emit_addr Index: _size(self._ty(n)) — the
			 * UNDECAYED element type: an array row keeps its
			 * full stride (multi-dim indexing decays at the
			 * next index, not here); decaying here collapsed
			 * every row stride to 8. */
			long esz = cg_size(g, cg_expr_ty(g, n), n);
			if (esz > 1) {
				cg_e(g, cg_fmt(g->c, "imulq $%ld, %%rax", esz));
			}
		}
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t));
		cg_unt(g, 1);
		cg_e(g, "addq %rcx, %rax");
		return;
	}
	case BLCC_AST_SELECT: {
		long off;

		if (n->n_kids < 1 || n->kids[0] == 0) {
			cg_ice(g, "address shape (T7a deferred)");
			return;
		}
		off = member_off(g, n);
		if (off < 0) {
			return;
		}
		if (n->imm != 0) {
			cg_expr(g, n->kids[0]);
		} else {
			cg_ex_addr(g, n->kids[0]);
		}
		if (off != 0) { cg_e(g, cg_fmt(g->c, "addq $%ld, %%rax", off)); }
		return;
	}
	case BLCC_AST_ASSIGN:
		cg_expr(g, n); /* value-as-address: target already in %rax */
		return;
	case BLCC_AST_CALL:
	case BLCC_AST_COND:
		if (cg_decay(g, cg_expr_ty(g, n)) == 0
		    || cg_decay(g, cg_expr_ty(g, n))->kind != BLCC_TY_STRUCT) {
			cg_ice(g, "address shape (T7a deferred)");
			return;
		}
		cg_expr(g, n); /* struct temp/result address in %rax */
		return;
	case BLCC_AST_STMT_EXPR: {
		int i;
		int save = g->n_loc;
		if (!(n->imm & 1) || n->n_kids == 0) {
			cg_ice(g, "address shape (T7a deferred)");
			return;
		}
		cg_se_enter(g, n);
		for (i = 0; i < n->n_kids - 1; i++) {
			cg_stmt(g, n->kids[i]);
		}
		cg_ex_addr(g, n->kids[n->n_kids - 1]);
		cg_se_leave(g);
		g->n_loc = save;
		return;
	}
	default:
		break;
	}
	cg_ice(g, "address shape (T7a deferred)");
}

static int is_ident(BlccNode *n)
{
	return n->kind == BLCC_AST_IDENT;
}

/* era _copy_block (memfold _chunks): %rdi dst / %rsi src, chunked
 * GPR moves <=16, rep movsb beyond. */
void cg_copy_block(BlccCodegen *g, long sz)
{
	long off = 0;
	int wi;
	static const long W[4] = { 8, 4, 2, 1 };

	if (sz > 16) {
		cg_e(g, cg_fmt(g->c, "movl $%ld, %%ecx", sz));
		cg_e(g, "rep movsb");
		return;
	}
	for (wi = 0; wi < 4; wi++) {
		while (sz - off >= W[wi]) {
			switch (W[wi]) {
			case 8:
				cg_e(g, cg_fmt(g->c,
				    "movq %ld(%%rsi), %%rax", off));
				cg_e(g, cg_fmt(g->c,
				    "movq %%rax, %ld(%%rdi)", off));
				break;
			case 4:
				cg_e(g, cg_fmt(g->c,
				    "movl %ld(%%rsi), %%edx", off));
				cg_e(g, cg_fmt(g->c,
				    "movl %%edx, %ld(%%rdi)", off));
				break;
			case 2:
				cg_e(g, cg_fmt(g->c,
				    "movzwl %ld(%%rsi), %%edx", off));
				cg_e(g, cg_fmt(g->c,
				    "movw %%dx, %ld(%%rdi)", off));
				break;
			default:
				cg_e(g, cg_fmt(g->c,
				    "movzbl %ld(%%rsi), %%edx", off));
				cg_e(g, cg_fmt(g->c,
				    "movb %%dl, %ld(%%rdi)", off));
				break;
			}
			off += W[wi];
		}
	}
}

/* era _assign_copy: same-type struct/union block copy; value = target
 * address. Array LHS and type mismatches LOUD (gcc sentences). */
static void assign_copy(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *lraw = df_untype(cg_expr_ty(g, n->kids[0]));
	const BlccTy *rty = df_untype(cg_expr_ty(g, n->kids[1]));
	const BlccTy *lty = cg_decay(g, lraw);
	const char *t1, *t2;

	if (lraw != 0 && lraw->kind == BLCC_TY_ARRAY) {
		cg_err(g, n, "sema", "assignment",
		    "assignment to expression with array type");
		return;
	}
	if (lty == 0 || lty->kind != BLCC_TY_STRUCT
	    || rty == 0 || rty->kind != BLCC_TY_STRUCT
	    || ((lty->tag == 0 || rty->tag == 0 || strcmp(lty->tag, rty->tag) != 0)
		&& lty != rty)
	    || lty->is_union != rty->is_union) {
		cg_err(g, n, "sema", "assignment",
		    "incompatible types when assigning to type");
		return;
	}
	{
		long sz = cg_size(g, lty, n);

		cg_ex_addr(g, n->kids[1]);
		t1 = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t1));
		cg_ex_addr(g, n->kids[0]);
		t2 = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t2));
		cg_e(g, "movq %rax, %rdi");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rsi", t1));
		cg_copy_block(g, sz);
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t2));
		cg_unt(g, 2);
	}
}

static void ex_assign(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *ty = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	const BlccTy *rty = df_untype(cg_expr_ty(g, n->kids[1]));
	const BlccTy *lraw0 = df_untype(cg_expr_ty(g, n->kids[0]));

	if (ty == 0) {
		cg_ice(g, "assign untyped (T7a deferred)");
		return;
	}
	if (n->kids[0]->kind == BLCC_AST_SELECT && cg_bf_probe(g, n->kids[0])) {
		cg_bf_assign(g, n);
		return;
	}
	/* era _ex_assign: aggregate gate BEFORE the i128 arm. */
	if ((rty != 0 && rty->kind == BLCC_TY_STRUCT)
	    || (lraw0 != 0 && lraw0->kind == BLCC_TY_ARRAY)
	    || ty->kind == BLCC_TY_STRUCT) {
		assign_copy(g, n);
		return;
	}
	if (is_i128t(ty)) {
		/* era pair copy: RHS 128-address (scalar widened by
		 * cg_i128_value); assignment value = target address. */
		long k = cg_i128_value(g, n->kids[1]);
		const char *t = cg_t(g);

		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_ex_addr(g, n->kids[0]);
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t));
		cg_e(g, "movq (%rcx), %rdx");
		cg_e(g, "movq %rdx, (%rax)");
		cg_e(g, "movq 8(%rcx), %rdx");
		cg_e(g, "movq %rdx, 8(%rax)");
		cg_unt(g, k + 1);
		return;
	}
	if (is_ident(n->kids[0])
	    && cg_loc_find(g, n->kids[0]->text) != 0) {
		const BlccLoc *l = cg_loc_find(g, n->kids[0]->text);

		if (l->reg != 0) {
			/* T11-pre16 §3.10(c): %rax -> shadow; STABLE
			 * additionally movq into the register;
			 * rsp/rbp binds LOUD (N2). */
			if (strcmp(l->reg, "rsp") == 0
			    || strcmp(l->reg, "rbp") == 0) {
				cg_err(g, n, "asm", l->reg,
				    "C write to a variable bound to the "
				    "frame register (N2 loud)");
				return;
			}
			if (is_i128t(ty)) {
				cg_err(g, n, "asm", "=",
				    "an asm-bound 128-bit store is not "
				    "in the subset");
				return;
			}
			cg_expr(g, n->kids[1]);
			cg_expr_store(g, ty,
			    cg_fmt(g->c, "%ld(%%rbp)", l->off), "a", n);
			if (strcmp(l->reg, "rbx") == 0
			    || strcmp(l->reg, "r12") == 0
			    || strcmp(l->reg, "r13") == 0
			    || strcmp(l->reg, "r14") == 0
			    || strcmp(l->reg, "r15") == 0) {
				cg_e(g, cg_fmt(g->c, "movq %%rax, %%%s",
				    l->reg));
			}
			/* T11-pre88: a lazy-TypeOf bind's C-write law is
			 * the oracle's _reintern_stored(TypeOf) = no-op. */
			if (!l->tyof_lazy) {
				cg_conv(g, ty, n);
			}
			return;
		}
		cg_expr(g, n->kids[1]);
		cg_expr_store(g, ty, cg_fmt(g->c, "%ld(%%rbp)", l->off),
		    "a", n);
		cg_conv(g, ty, n);
		return;
	}
	if (is_ident(n->kids[0])) {
		const BlccStatic *st = cg_static_find(g,
		    n->kids[0]->text);

		if (st != 0 && st->ty->kind != BLCC_TY_ARRAY) {
			cg_expr(g, n->kids[1]);
			cg_expr_store(g, ty,
			    cg_fmt(g->c, "%s(%%rip)", st->sym), "a", n);
			cg_conv(g, ty, n);
			return;
		}
		/* era _ex_assign global arm: a file-scope IDENT stores
		 * rip-relative directly (no temp round-trip). */
		{
			int gi = df_gl_find(g, n->kids[0]->text);

			if (gi >= 0 && g->gl_node[gi]->n_kids > 0) {
				cg_expr(g, n->kids[1]);
				cg_expr_store(g, ty,
				    cg_fmt(g->c, "%s(%%rip)",
					n->kids[0]->text), "a", n);
				cg_conv(g, ty, n);
				return;
			}
		}
	}
	{
		const char *t;

		cg_expr(g, n->kids[1]);
		t = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_ex_addr(g, n->kids[0]);
		cg_e(g, "movq %rax, %rdx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t));
		cg_expr_store(g, ty, "(%rdx)", "c", n);
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
		cg_unt(g, 1);
		cg_conv(g, ty, n);
	}
}

/* era _promote over the decayed target type: narrow integer types
 * lift to int; everything else rides unchanged. */
static const BlccTy *assignop_promote(BlccCodegen *g, const BlccTy *ty,
    BlccNode *at)
{
	int bid;

	if (ty != 0 && ty->kind == BLCC_TY_BUILTIN
	    && (ty->bid == BLCC_B_CHAR || ty->bid == BLCC_B_SIGNED_CHAR
	        || ty->bid == BLCC_B_UNSIGNED_CHAR || ty->bid == BLCC_B_SHORT
	        || ty->bid == BLCC_B_UNSIGNED_SHORT || ty->bid == BLCC_B_BOOL)) {
		bid = blcc_ty_builtin_id("int");
		return bid >= 0 ? blcc_ty_builtin(g->c, bid, g->path,
		    at->line, at->col) : ty;
	}
	return ty;
}

static void ex_assignop(BlccCodegen *g, BlccNode *n)
{
	const char *op = n->text;
	const BlccTy *ty = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	const BlccTy *vt = cg_decay(g, cg_expr_ty(g, n->kids[1]));
	const char *t0, *t1;
	int lp, rp;

	if (ty == 0 || vt == 0 || is_i128t(ty) || ty->kind == BLCC_TY_STRUCT) {
		cg_ice(g, "assignop i128/struct (T7a deferred)");
		return;
	}
	if (n->kids[0]->kind == BLCC_AST_SELECT && cg_bf_probe(g, n->kids[0])) {
		cg_bf_assignop(g, n);
		return;
	}
	/* T11-pre16 §3.10: compound RMW on a bind is 0-site, loud. */
	if (n->kids[0]->kind == BLCC_AST_IDENT) {
		const BlccLoc *l = cg_loc_find(g, n->kids[0]->text);

		if (l != 0 && l->reg != 0) {
			cg_err(g, n, "asm", l->reg,
			    "compound assignment on a §3.10 register-bound "
			    "variable is a 0-site construct");
			return;
		}
	}
	lp = ty->kind == BLCC_TY_PTR;
	rp = vt->kind == BLCC_TY_PTR;
	if (lp || rp) {
		/* era _ptr_assignop: scaled RMW on the target. */
		const BlccTy *elem = lp ? ty->inner : vt->inner;
		long esz = cg_size(g, elem, n); /* era _ptr_assignop: _size(ty.inner) un-decayed */

		cg_expr(g, n->kids[1]);
		t0 = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t0));
		cg_ex_addr(g, n->kids[0]);
		t1 = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t1));
		cg_load(g, ty, "(%rax)", n);
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t0));
		/* scale the increment in %rcx */
		if (esz > 1) {
			cg_e(g, cg_fmt(g->c, "imulq $%ld, %%rcx", esz));
		}
		cg_e(g, cg_fmt(g->c, "%s %%rcx, %%rax",
		    op[0] == '+' ? "addq" : "subq"));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", t1));
		cg_expr_store(g, ty, "(%rdx)", "a", n);
		cg_unt(g, 2);
		return;
	}
	(void)lp;
	(void)rp;
	/* era _ex_assignop: the VALUE converts at the PROMOTED type
	 * (nty = _promote(_ty(n)) — narrow targets lift to int, so a
	 * constant RHS sign-extends movl/movslq, not movzbq); the
	 * stored result converts back to the target type below. */
	cg_expr(g, n->kids[1]);
	cg_conv(g, assignop_promote(g, ty, n), n);
	t0 = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t0));
	cg_ex_addr(g, n->kids[0]);
	t1 = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t1));
	cg_load(g, ty, "(%rax)", n);
	if (strcmp(op, "/=") == 0 || strcmp(op, "%=") == 0) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t0));
		if (is_uns(assignop_promote(g, ty, n))) {
			cg_e(g, "xorl %edx, %edx");
			cg_e(g, "divq %rcx");
		} else {
			cg_e(g, "cqto");
			cg_e(g, "idivq %rcx");
		}
		if (strcmp(op, "%=") == 0) {
			cg_e(g, "movq %rdx, %rax");
		}
	} else if (strcmp(op, "<<=") == 0 || strcmp(op, ">>=") == 0) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t0));
		cg_e(g, cg_fmt(g->c, "%s %%cl, %%rax",
		    strcmp(op, "<<=") == 0 ? "shlq"
		    : (is_uns(assignop_promote(g, ty, n)) ? "shrq" : "sarq")));
	} else if (strcmp(op, "*=") == 0) {
		cg_e(g, cg_fmt(g->c, "imulq %s, %%rax", t0));
	} else {
		cg_e(g, cg_fmt(g->c, "%s %s, %%rax", op[0] == '+' ? "addq"
		    : op[0] == '-' ? "subq" : op[0] == '&' ? "andq"
		    : op[0] == '|' ? "orq" : "xorq", t0));
	}
	cg_conv(g, ty, n);
	cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", t1));
	cg_expr_store(g, ty, "(%rdx)", "a", n);
	cg_unt(g, 2);
}

static void ex_incdec(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *ty = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	const char *t0, *t1 = 0;
	long delta;

	if (ty == 0 || ty->kind == BLCC_TY_STRUCT) {
		cg_ice(g, "incdec struct (T7a deferred)");
		return;
	}
	if (n->kids[0]->kind == BLCC_AST_SELECT && cg_bf_probe(g, n->kids[0])) {
		cg_bf_incdec(g, n);
		return;
	}
	delta = ty->kind == BLCC_TY_PTR
	    ? cg_size(g, ty->inner, n) : 1; /* era _ptr_incdec: _size(inner) un-decayed */
	if (strcmp(n->text, "--") == 0) {
		delta = -delta;
	}
	cg_ex_addr(g, n->kids[0]);
	t0 = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t0));
	cg_load(g, ty, "(%rax)", n);
	if (n->imm == 0) { /* postfix: keep the old value */
		t1 = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t1));
	}
	cg_e(g, cg_fmt(g->c, "addq $%ld, %%rax", delta));
	cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", t0));
	cg_expr_store(g, ty, "(%rdx)", "a", n);
	if (t1 != 0) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t1));
		cg_unt(g, 2);
	} else {
		cg_unt(g, 1);
	}
	cg_conv(g, cg_expr_ty(g, n->kids[0]), n);
}

/* era _ptr_add: the scaled pointer +/- (no linkaddr fold). */
void cg_expr_ptr_add(BlccCodegen *g, BlccNode *n, const char *op,
    const BlccTy *elem_ty)
{
	const BlccTy *lt = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	const BlccTy *rt = cg_decay(g, cg_expr_ty(g, n->kids[1]));
	int lp = lt->kind == BLCC_TY_PTR;
	int rp = rt->kind == BLCC_TY_PTR;
	long esz = cg_size(g, elem_ty, n); /* era _ptr_add/_ptr_scale: _size(elem) un-decayed */

	if (strcmp(op, "+") == 0 && lp && rp) {
		cg_ice(g, "pointer + pointer");
		return;
	}
	if (strcmp(op, "-") == 0 && lp && rp) {
		const char *t;

		cg_expr(g, n->kids[0]);
		t = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, n->kids[1]);
		cg_e(g, "movq %rax, %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
		cg_unt(g, 1);
		cg_e(g, "subq %rcx, %rax");
		if (esz > 1) {
			cg_e(g, cg_fmt(g->c, "movq $%ld, %%rcx", esz));
			cg_e(g, "cqto");
			cg_e(g, "idivq %rcx");
		}
		return;
	}
	if (strcmp(op, "-") == 0 && !lp) {
		cg_ice(g, "long - pointer");
		return;
	}
	/* pointer value first, then the count, scaled by esz */
	cg_expr(g, lp ? n->kids[0] : n->kids[1]);
	{
		const char *t = cg_t(g);

		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, lp ? n->kids[1] : n->kids[0]);
		if (esz > 1) {
			cg_e(g, cg_fmt(g->c, "imulq $%ld, %%rax", esz));
		}
		cg_e(g, "movq %rax, %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
		cg_unt(g, 1);
		cg_e(g, cg_fmt(g->c, "%s %%rcx, %%rax",
		    strcmp(op, "+") == 0 ? "addq" : "subq"));
	}
}

void cg_expr_tail(BlccCodegen *g, BlccNode *n)
{
	switch (n->kind) {
	case BLCC_AST_ASSIGN:
		ex_assign(g, n);
		return;
	case BLCC_AST_ASSIGN_OP:
		ex_assignop(g, n);
		return;
	case BLCC_AST_INCDEC:
		ex_incdec(g, n);
		return;
	case BLCC_AST_INDEX:
	case BLCC_AST_SELECT:
		cg_ex_access(g, n);
		return;
	default:
		cg_ice(g, "tail kind");
		return;
	}
}
