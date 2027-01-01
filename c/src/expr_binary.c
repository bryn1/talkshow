/*
 * c/src/expr_binary.c — binary + short-circuit + conditional arms
 * (T7a era-seam split of expr_codegen.c; value dispatch and type
 * helpers stay there).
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

/* ---- short-circuit (era _short_circuit, minus the W20d fact law) -- */

static void short_circuit(BlccCodegen *g, BlccNode *n)
{
	const char *l_out = cg_label(g, "sc");
	const char *l_s = 0;

	if (strcmp(n->text, "&&") == 0) {
		l_s = cg_label(g, "scfalse");
		cg_expr(g, n->kids[0]);
		cg_truth(g, n->kids[0]);
		cg_e(g, cg_fmt(g->c, "je %s", l_s));
		cg_expr(g, n->kids[1]);
		cg_truth(g, n->kids[1]);
		cg_e(g, "setne %al");
		cg_e(g, "movzbq %al, %rax");
		cg_e(g, cg_fmt(g->c, "jmp %s", l_out));
		cg_line(g, cg_fmt(g->c, "%s:", l_s));
		cg_e(g, "xorl %eax, %eax");
	} else {
		l_s = cg_label(g, "sctrue");
		cg_expr(g, n->kids[0]);
		cg_truth(g, n->kids[0]);
		cg_e(g, cg_fmt(g->c, "jne %s", l_s));
		cg_expr(g, n->kids[1]);
		cg_truth(g, n->kids[1]);
		cg_e(g, "setne %al");
		cg_e(g, "movzbq %al, %rax");
		cg_e(g, cg_fmt(g->c, "jmp %s", l_out));
		cg_line(g, cg_fmt(g->c, "%s:", l_s));
		cg_e(g, "movl $1, %eax");
	}
	cg_line(g, cg_fmt(g->c, "%s:", l_out));
}

/* ---- binary (era _ex_binary, minus i128 / linkaddr fold) ---------- */

void ex_binary(BlccCodegen *g, BlccNode *n)
{
	const char *op = n->text;
	const BlccTy *lt, *rt, *ct;
	int lp, rp;

	if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
		short_circuit(g, n);
		return;
	}
	lt = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	rt = cg_decay(g, cg_expr_ty(g, n->kids[1]));
	if (lt == 0 || rt == 0) {
		cg_ice(g, "binary untyped (T7a deferred)");
		return;
	}
	if ((is_i128t(lt) || is_i128t(rt))
	    && lt->kind != BLCC_TY_PTR && rt->kind != BLCC_TY_PTR) {
		/* era _ex_binary: pure-128 pairs ride the pair module;
		 * ptr+i128 mixes stay LOUD. */
		cg_i128_binary(g, n, cg_i128_signed(g, lt, rt));
		return;
	}
	lp = lt->kind == BLCC_TY_PTR;
	rp = rt->kind == BLCC_TY_PTR;
	if ((strcmp(op, "+") == 0 || strcmp(op, "-") == 0) && (lp || rp)) {
		cg_expr_ptr_add(g, n, op, lp ? lt->inner : rt->inner);
		return;
	}
	if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0) {
		const char *t;

		cg_expr(g, n->kids[0]);
		if (g->fail) {
			return;
		}
		cg_conv(g, cg_expr_ty(g, n), n);
		t = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, n->kids[1]);
		cg_e(g, "movq %rax, %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
		cg_unt(g, 1);
		cg_e(g, cg_fmt(g->c, "%s %%cl, %%rax", strcmp(op, "<<") == 0
		    ? "shlq" : (is_uns(cg_expr_ty(g, n)) ? "shrq" : "sarq")));
		cg_conv(g, cg_expr_ty(g, n), n);
		return;
	}
	if ((strcmp(op, "==") == 0 || strcmp(op, "!=") == 0
	    || strcmp(op, "<") == 0 || strcmp(op, "<=") == 0
	    || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0)
	    && (lp || rp)) {
		/* era _SETCC_U: pointer comparisons are unsigned. */
		cg_expr(g, n->kids[0]);
		{
			const char *t = cg_t(g);

			cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
			cg_expr(g, n->kids[1]);
			cg_e(g, "movq %rax, %rcx");
			cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
			cg_unt(g, 1);
			cg_e(g, "cmpq %rcx, %rax");
			cg_e(g, cg_fmt(g->c, "%s %%cl",
			    strcmp(op, "==") == 0 ? "sete"
			    : strcmp(op, "!=") == 0 ? "setne"
			    : strcmp(op, "<") == 0 ? "setb"
			    : strcmp(op, "<=") == 0 ? "setbe"
			    : strcmp(op, ">") == 0 ? "seta" : "setae"));
			cg_e(g, "movzbq %cl, %rax");
			return;
		}
	}
	ct = common_ty(g, n);
	if (ct == 0) {
		/* era _uac/_common_ty: non-numeric (fp, void, non-builtin)
		 * operands are a LOUD error, not a codegen ICE. */
		cg_err(g, n, "sema", op,
		    "arithmetic on a non-numeric type is not in the subset (§4)");
		return;
	}
	cg_expr(g, n->kids[0]);
	cg_conv(g, ct, n);
	{
		const char *t = cg_t(g);

		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, n->kids[1]);
		cg_conv(g, ct, n);
		cg_e(g, "movq %rax, %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
		cg_unt(g, 1);
		if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0
		    || strcmp(op, "<") == 0 || strcmp(op, "<=") == 0
		    || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0) {
			int uns = is_uns(ct);

			cg_e(g, "cmpq %rcx, %rax");
			cg_e(g, cg_fmt(g->c, "%s %%cl",
			    strcmp(op, "==") == 0 ? "sete"
			    : strcmp(op, "!=") == 0 ? "setne"
			    : uns ? (strcmp(op, "<") == 0 ? "setb"
			           : strcmp(op, "<=") == 0 ? "setbe"
			           : strcmp(op, ">") == 0 ? "seta" : "setae")
			    : (strcmp(op, "<") == 0 ? "setl"
			       : strcmp(op, "<=") == 0 ? "setle"
			       : strcmp(op, ">") == 0 ? "setg" : "setge")));
			cg_e(g, "movzbq %cl, %rax");
			return;
		}
		if (strcmp(op, "*") == 0) {
			cg_e(g, "imulq %rcx, %rax");
		} else if (strcmp(op, "/") == 0 || strcmp(op, "%") == 0) {
			if (is_uns(ct)) {
				cg_e(g, "xorl %edx, %edx");
				cg_e(g, "divq %rcx");
			} else {
				cg_e(g, "cqto");
				cg_e(g, "idivq %rcx");
			}
			if (strcmp(op, "%") == 0) {
				cg_e(g, "movq %rdx, %rax");
			}
		} else {
			cg_e(g, cg_fmt(g->c, "%s %%rcx, %%rax",
			    strcmp(op, "+") == 0 ? "addq"
			    : strcmp(op, "-") == 0 ? "subq"
			    : strcmp(op, "&") == 0 ? "andq"
			    : strcmp(op, "|") == 0 ? "orq" : "xorq"));
		}
		cg_conv(g, ct, n);
	}
}

/* ---- conditional (era _ex_cond, runtime only) --------------------- */

void ex_cond(BlccCodegen *g, BlccNode *n)
{
	const char *l_else, *l_end;
	const BlccTy *dty = cg_decay(g, cg_expr_ty(g, n));
	int d_keep = g->disc_parent; /* era W-V e19: caller's view */

	if (n->n_kids >= 3 && !(n->imm & 1)
	    && dty != 0 && dty->kind != BLCC_TY_STRUCT
	    && !(dty->kind == BLCC_TY_BUILTIN
	        && (dty->bid == BLCC_B_FLOAT || dty->bid == BLCC_B_DOUBLE
	            || dty->bid == BLCC_B_I128 || dty->bid == BLCC_B_U128))) {
		/* era DCE-1 (W20): a ternary whose test folds at the ONE
		 * fold entry keeps the selected arm only — no test, no
		 * dead arm, no symbol reference it carried. */
		long k;

		if (cg_asm_const_fold(g, n->kids[0], &k)
		    && !cg_fold_unsafe(g, k != 0 ? n->kids[2] : n->kids[1])) {
			g->disc = d_keep;
			cg_expr(g, k != 0 ? n->kids[1] : n->kids[2]);
			cg_conv(g, cg_expr_ty(g, n), n);
			return;
		}
	}
	if (dty != 0 && dty->kind == BLCC_TY_STRUCT) {
		/* era _ex_cond struct arm (W-AB): one temp, selected arm
		 * copied by address, value = temp address. */
		long toff, sz;

		if (n->imm & 1) {
			cg_ice(g, "cond struct gnu");
			return;
		}
		sz = cg_size(g, dty, n);
		toff = cg_slot(g, dty, n);
		cg_expr(g, n->kids[0]);
		cg_truth(g, n->kids[0]);
		l_else = cg_label(g, "tern");
		cg_e(g, cg_fmt(g->c, "je %s", l_else));
		cg_ex_addr(g, n->kids[1]);
		cg_e(g, "movq %rax, %rsi");
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rdi", toff));
		if (sz) {
			cg_copy_block(g, sz);
		}
		l_end = cg_label(g, "ternend");
		cg_e(g, cg_fmt(g->c, "jmp %s", l_end));
		cg_line(g, cg_fmt(g->c, "%s:", l_else));
		cg_ex_addr(g, n->kids[2]);
		cg_e(g, "movq %rax, %rsi");
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rdi", toff));
		if (sz) {
			cg_copy_block(g, sz);
		}
		cg_line(g, cg_fmt(g->c, "%s:", l_end));
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax", toff));
		return;
	}

	if (n->imm & 1) { /* GNU a ?: b: true value is the test itself */
		if (n->n_kids < 2) {
			cg_ice(g, "cond shape");
			return;
		}
		cg_expr(g, n->kids[0]);
		cg_truth(g, n->kids[0]);
		l_else = cg_label(g, "tern");
		cg_e(g, cg_fmt(g->c, "je %s", l_else));
		cg_conv(g, cg_expr_ty(g, n), n);
		l_end = cg_label(g, "ternend");
		cg_e(g, cg_fmt(g->c, "jmp %s", l_end));
		cg_line(g, cg_fmt(g->c, "%s:", l_else));
		g->disc = d_keep;
		cg_expr(g, n->kids[1]);
		cg_conv(g, cg_expr_ty(g, n), n);
		cg_line(g, cg_fmt(g->c, "%s:", l_end));
		return;
	}
	if (n->n_kids < 3) {
		cg_ice(g, "cond shape");
		return;
	}
	cg_expr(g, n->kids[0]);
	cg_truth(g, n->kids[0]);
	l_else = cg_label(g, "tern");
	cg_e(g, cg_fmt(g->c, "je %s", l_else));
	g->disc = d_keep;
	cg_expr(g, n->kids[1]);
	cg_conv(g, cg_expr_ty(g, n), n);
	l_end = cg_label(g, "ternend");
	cg_e(g, cg_fmt(g->c, "jmp %s", l_end));
	cg_line(g, cg_fmt(g->c, "%s:", l_else));
	g->disc = d_keep;
	cg_expr(g, n->kids[2]);
	cg_conv(g, cg_expr_ty(g, n), n);
	cg_line(g, cg_fmt(g->c, "%s:", l_end));
}

