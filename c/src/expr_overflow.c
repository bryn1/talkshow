/*
 * c/src/expr_overflow.c — __builtin_{add,sub,mul}_overflow (MC 13792
 * phase 2 / T11-pre13): era expr_emitter.py _ex_overflow byte-faithful
 * port (DESIGN-v2 §4.9, §1 row 16). Kids: [a, b, ptr]; text = op
 * ("add"/"sub"/"mul"). Width legs (operands at result width, same
 * sign) ride ONE hardware op with seto/setc; everything else rides
 * the wide true-arithmetic hi/lo fit law. Non-scalar / non-pointer
 * result: LOUD (cg_ice), as the Python _err.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
extern int strcmp(const char *a, const char *b);

/* era _untype on a BlccTy: strip top QUAL wrappers only. */
static const BlccTy *untype(const BlccTy *ty)
{
	while (ty != 0 && ty->kind == BLCC_TY_QUAL) {
		ty = ty->inner;
	}
	return ty;
}

static int is_scalar(BlccCodegen *g, const BlccTy *ty, BlccNode *at,
    long *sz)
{
	if (ty == 0 || ty->kind != BLCC_TY_BUILTIN || cg_ty_is_fp(ty)
	    || ty->bid == BLCC_B_VOID) {
		return 0;
	}
	*sz = cg_size(g, ty, at);
	return *sz == 1 || *sz == 2 || *sz == 4 || *sz == 8;
}

static const char *fam(int idx, const char *reg)
{
	const char *fams[2][4] = {
	    { "%rax", "%eax", "%al", "%ax" },
	    { "%rcx", "%ecx", "%cl", "%cx" } };

	return fams[reg[2] == 'c' ? 1 : 0][idx];
}

void cg_overflow(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *pty = cg_decay(g, cg_expr_ty(g, n->kids[2]));
	const BlccTy *rt, *ta, *tb;
	long w, wa, wb;
	int ru, sa, sb, case_a, i;
	const char *sfx, *tb_slot, *ta_slot;

	if (n->n_kids < 3 || pty == 0 || pty->kind != BLCC_TY_PTR) {
		cg_ice(g, "overflow result pointer");
		return;
	}
	rt = cg_decay(g, untype(pty->inner));
	ta = cg_decay(g, untype(cg_expr_ty(g, n->kids[0])));
	tb = cg_decay(g, untype(cg_expr_ty(g, n->kids[1])));
	if (!is_scalar(g, rt, n, &w) || !is_scalar(g, ta, n, &wa)
	    || !is_scalar(g, tb, n, &wb)) {
		cg_ice(g, "overflow scalar");
		return;
	}
	ru = blcc_ty_is_unsigned(rt);
	sa = blcc_ty_is_unsigned(ta);
	sb = blcc_ty_is_unsigned(tb);
	/* evaluate b, then a into interned slots, then the result pointer */
	cg_expr(g, n->kids[1]);
	tb_slot = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", tb_slot));
	cg_expr(g, n->kids[0]);
	ta_slot = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", ta_slot));
	cg_expr(g, n->kids[2]);
	cg_e(g, "movq %rax, %rdx");
	cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", tb_slot));
	cg_e(g, cg_fmt(g->c, "movq %s, %%rax", ta_slot));
	cg_unt(g, 2);
	case_a = (sa == sb && sb == ru && wa == w && wb == w
	    && !(strcmp(n->text, "mul") == 0 && (w < 4 || ru)));
	i = w == 8 ? 0 : w == 4 ? 1 : w == 1 ? 2 : 3;
	sfx = w == 1 ? "b" : w == 2 ? "w" : w == 4 ? "l" : "q";
	if (case_a) {
		if (strcmp(n->text, "mul") == 0) {
			cg_e(g, cg_fmt(g->c, "imul%s %s, %s", sfx,
			    fam(i, "%rcx"), fam(i, "%rax")));
		} else {
			cg_e(g, cg_fmt(g->c, "%s%s %s, %s", n->text, sfx,
			    fam(i, "%rcx"), fam(i, "%rax")));
		}
		if (w == 1) {
			cg_e(g, ru ? "movzbl %al, %eax" : "movsbq %al, %rax");
		} else if (w == 2) {
			cg_e(g, ru ? "movzwq %ax, %rax" : "movswq %ax, %rax");
		}
		cg_e(g, cg_fmt(g->c, "set%s %%bl", ru ? "c" : "o"));
		cg_e(g, "movzbl %bl, %ebx");
		cg_expr_store(g, rt, "(%rdx)", "%rax", n);
		cg_e(g, "movq %rbx, %rax");
		return;
	}
	/* wide path: true-arithmetic hi/lo fit law */
	cg_e(g, "movq %rdx, %r8");
	cg_e(g, "movq %rax, %r9");
	if (strcmp(n->text, "mul") == 0) {
		cg_e(g, "mulq %rcx");
		if (!sa) {
			const char *lbl = cg_label(g, "ofhi");

			cg_e(g, "testq %r9, %r9");
			cg_e(g, cg_fmt(g->c, "jns %s", lbl));
			cg_e(g, "subq %rcx, %rdx");
			cg_e(g, cg_fmt(g->c, "%s:", lbl));
		}
		if (!sb) {
			const char *lbl = cg_label(g, "ofhi");

			cg_e(g, "testq %rcx, %rcx");
			cg_e(g, cg_fmt(g->c, "jns %s", lbl));
			cg_e(g, "subq %r9, %rdx");
			cg_e(g, cg_fmt(g->c, "%s:", lbl));
		}
		cg_e(g, "movq %rdx, %r10");
	} else {
		cg_e(g, strcmp(n->text, "add") == 0 ? "addq %rcx, %rax"
		    : "subq %rcx, %rax");
		cg_e(g, "setc %r11b");
		cg_e(g, "movzbl %r11b, %r11d");
		cg_e(g, "movq %r11, %r10");
		if (strcmp(n->text, "sub") == 0) {
			cg_e(g, "negq %r10");
		}
		if (!sa) {
			const char *lbl = cg_label(g, "ofhi");

			cg_e(g, "testq %r9, %r9");
			cg_e(g, cg_fmt(g->c, "jns %s", lbl));
			cg_e(g, "subq $1, %r10");
			cg_e(g, cg_fmt(g->c, "%s:", lbl));
		}
		if (!sb) {
			const char *lbl = cg_label(g, "ofhi");

			cg_e(g, "testq %rcx, %rcx");
			cg_e(g, cg_fmt(g->c, "jns %s", lbl));
			cg_e(g, strcmp(n->text, "add") == 0
			    ? "subq $1, %r10" : "addq $1, %r10");
			cg_e(g, cg_fmt(g->c, "%s:", lbl));
		}
	}
	cg_e(g, "movq %r8, %rdx");
	cg_expr_store(g, rt, "(%rdx)", "%rax", n);
	/* w-extend-equality templates (f-shape); 32-bit zero-extension
	 * is the plain 32-bit MOV. */
	if (ru) {
		const char *l_fit = cg_label(g, "oflo");
		const char *l_done = cg_label(g, "oflo");

		cg_e(g, "xorl %esi, %esi");
		cg_e(g, "testq %r10, %r10");
		cg_e(g, cg_fmt(g->c, "jz %s", l_fit));
		cg_e(g, "movl $1, %esi");
		cg_e(g, cg_fmt(g->c, "jmp %s", l_done));
		cg_e(g, cg_fmt(g->c, "%s:", l_fit));
		if (w < 8) {
			cg_e(g, w == 1 ? "movzbq %al, %rdx"
			    : w == 2 ? "movzwq %ax, %rdx"
			    : "movl %eax, %edx");
			cg_e(g, "cmpq %rdx, %rax");
			cg_e(g, cg_fmt(g->c, "je %s", l_done));
			cg_e(g, "movl $1, %esi");
		}
		cg_e(g, cg_fmt(g->c, "%s:", l_done));
	} else {
		const char *l_bad = cg_label(g, "oflo");
		const char *l_w = cg_label(g, "oflo");
		const char *l_m1 = cg_label(g, "oflo");
		const char *l_done = cg_label(g, "oflo");

		cg_e(g, "xorl %esi, %esi");
		cg_e(g, "cmpq $0, %r10");
		cg_e(g, cg_fmt(g->c, "jne %s", l_m1));
		cg_e(g, "testq %rax, %rax");
		cg_e(g, cg_fmt(g->c, "js %s", l_bad));
		cg_e(g, cg_fmt(g->c, "jmp %s", l_w));
		cg_e(g, cg_fmt(g->c, "%s:", l_m1));
		cg_e(g, "cmpq $-1, %r10");
		cg_e(g, cg_fmt(g->c, "jne %s", l_bad));
		cg_e(g, "testq %rax, %rax");
		cg_e(g, cg_fmt(g->c, "jns %s", l_bad));
		cg_e(g, cg_fmt(g->c, "%s:", l_w));
		if (w < 8) {
			cg_e(g, w == 1 ? "movsbq %al, %rdx"
			    : w == 2 ? "movswq %ax, %rdx"
			    : "movslq %eax, %rdx");
			cg_e(g, "cmpq %rdx, %rax");
			cg_e(g, cg_fmt(g->c, "je %s", l_done));
		} else {
			cg_e(g, cg_fmt(g->c, "jmp %s", l_done));
		}
		cg_e(g, cg_fmt(g->c, "%s:", l_bad));
		cg_e(g, "movl $1, %esi");
		cg_e(g, cg_fmt(g->c, "%s:", l_done));
	}
	cg_e(g, "movq %rsi, %rax");
}
