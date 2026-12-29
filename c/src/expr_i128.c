/*
 * c/src/expr_i128.c — 128-bit binary/cast lowering (era blcc/i128.py,
 * M4 W-B): the pair-object value law — %rax carries the ADDRESS of a
 * 16-byte object; pair ops move limbs through %rax:%rdx. Ported by
 * T11-pre4 (MC 13792) from _i128_binary/_i128_compare/_i128_shift/
 * _i128_cast/_i128_value/_i128_stage2/_i128_pair_out/_i128_widen.
 */
#include "blcc/blcc.h"
#include <string.h>
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

static int is_i128d(BlccCodegen *g, const BlccTy *ty)
{
	return ty != 0 && blcc_ty_is_i128(cg_decay(g, ty));
}

static int is_uns(BlccCodegen *g, const BlccTy *ty)
{
	return ty != 0 && blcc_ty_is_unsigned(cg_decay(g, ty));
}

/* mem8: high-limb address of a 16-byte object at `mem` (the +8 rides
 * inside the parentheses: "-16+8(%rsp)", never "-16(%rsp)+8"). */
static const char *mem8(BlccCodegen *g, const char *mem)
{
	const char *p = mem;
	size_t head;

	while (*p != 0 && *p != '(') {
		p++;
	}
	head = (size_t)(p - mem);
	if (head == 0) {
		return cg_fmt(g->c, "8%s", p);
	}
	{
		char buf[32];

		if (head >= sizeof(buf)) {
			return 0;
		}
		memcpy(buf, mem, head);
		buf[head] = 0;
		return cg_fmt(g->c, "%s+8%s", buf, p);
	}
}

/* era _i128_widen: %rax holds a 64-bit interned scalar; land it in a
 * fresh 16-byte pair, %rax = its address. Returns slots consumed (2). */
static long i128_widen(BlccCodegen *g, int signed_, BlccNode *at)
{
	const char *t = cg_t(g);

	(void)cg_t(g); /* reserve the hi limb */
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
	if (signed_) {
		cg_e(g, "movq %rax, %rdx");
		cg_e(g, "sarq $63, %rdx");
		cg_e(g, cg_fmt(g->c, "movq %%rdx, %s", mem8(g, t)));
	} else {
		cg_e(g, cg_fmt(g->c, "movq $0, %s", mem8(g, t)));
	}
	cg_e(g, cg_fmt(g->c, "leaq %s, %%rax", t));
	(void)at;
	return 2;
}

/* era _i128_value: %rax ends carrying the ADDRESS of a 128-bit
 * object. Returns slots consumed (0 for already-128, 2 for widened). */
long cg_i128_value(BlccCodegen *g, BlccNode *e)
{
	const BlccTy *et = cg_decay(g, cg_expr_ty(g, e));

	if (is_i128d(g, et)) {
		cg_expr(g, e);
		return 0;
	}
	if (et != 0 && (et->kind == BLCC_TY_STRUCT || et->kind == BLCC_TY_ARRAY)) {
		cg_err(g, e, "sema", "i128",
		    "a non-scalar value cannot convert to a 128-bit type (§4)");
		return 0;
	}
	cg_expr(g, e);
	if (et != 0 && et->kind == BLCC_TY_BUILTIN) {
		cg_conv(g, et, e);
	} else if (et == 0 || et->kind != BLCC_TY_PTR) {
		cg_err(g, e, "sema", "i128",
		    "cannot convert this value to a 128-bit type (§4)");
		return 0;
	}
	return i128_widen(g, et != 0 && et->kind == BLCC_TY_BUILTIN
	    && !blcc_ty_is_unsigned(et), e);
}

/* era _i128_pair_out: %rax:%rdx hold the result limbs. */
static void i128_pair_out(BlccCodegen *g)
{
	const char *t = cg_t(g);

	(void)cg_t(g); /* reserve the hi limb */
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
	cg_e(g, cg_fmt(g->c, "movq %%rdx, %s", mem8(g, t)));
	cg_e(g, cg_fmt(g->c, "leaq %s, %%rax", t));
}

/* era _i128_stage2: both operands to pair objects; ta/tb carry the
 * operand ADDRESSES; returns total slots to _unt (ta+tb+widened pairs). */
typedef struct { const char *ta, *tb; long k; } I128Stage;

static I128Stage i128_stage2(BlccCodegen *g, BlccNode *n)
{
	I128Stage s;
	long k = cg_i128_value(g, n->kids[0]);

	s.ta = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", s.ta));
	k += cg_i128_value(g, n->kids[1]);
	s.tb = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", s.tb));
	s.k = k + 2;
	return s;
}

/* era _i128_signed: result signedness of the 128-bit usual conversions. */
int cg_i128_signed(BlccCodegen *g, const BlccTy *lt, const BlccTy *rt)
{
	int li = is_i128d(g, lt), ri = is_i128d(g, rt);

	if (li && ri) {
		return !is_uns(g, lt) && !is_uns(g, rt);
	}
	return !is_uns(g, li ? lt : rt);
}

static const char *i128_div_sym(int signed_, const char *op)
{
	if (signed_) {
		return strcmp(op, "/") == 0 ? "__divti3" : "__modti3";
	}
	return strcmp(op, "/") == 0 ? "__udivti3" : "__umodti3";
}

static void i128_compare(BlccCodegen *g, BlccNode *n, int signed_);
static void i128_shift(BlccCodegen *g, BlccNode *n, int signed_);

/* era _i128_binary. */
void cg_i128_binary(BlccCodegen *g, BlccNode *n, int signed_)
{
	const char *op = n->text;

	if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 || strcmp(op, "&") == 0
	    || strcmp(op, "|") == 0 || strcmp(op, "^") == 0) {
		I128Stage s = i128_stage2(g, n);
		const char *lo = strcmp(op, "+") == 0 ? "addq"
		    : strcmp(op, "-") == 0 ? "subq"
		    : strcmp(op, "&") == 0 ? "andq"
		    : strcmp(op, "|") == 0 ? "orq" : "xorq";
		const char *hi = strcmp(op, "+") == 0 ? "adcq"
		    : strcmp(op, "-") == 0 ? "sbbq" : lo;

		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", s.tb));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", s.ta));
		cg_e(g, "movq (%rdx), %rax");
		cg_e(g, cg_fmt(g->c, "%s (%%rcx), %%rax", lo));
		cg_e(g, "movq 8(%rdx), %rdx");
		cg_e(g, cg_fmt(g->c, "%s 8(%%rcx), %%rdx", hi));
		cg_unt(g, s.k);
		i128_pair_out(g);
		return;
	}
	if (strcmp(op, "*") == 0) {
		I128Stage s = i128_stage2(g, n);

		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", s.ta));
		cg_e(g, "movq 8(%rax), %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", s.tb));
		cg_e(g, "movq 8(%rdx), %rax");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", s.tb));
		cg_e(g, "imulq (%rdx), %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", s.ta));
		cg_e(g, "imulq (%rdx), %rax");
		cg_e(g, "addq %rax, %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", s.tb));
		cg_e(g, "movq (%rdx), %rax");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", s.ta));
		cg_e(g, "mulq (%rdx)");
		cg_e(g, "addq %rcx, %rdx");
		cg_unt(g, s.k);
		i128_pair_out(g);
		return;
	}
	if (strcmp(op, "/") == 0 || strcmp(op, "%") == 0) {
		I128Stage s = i128_stage2(g, n);

		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", s.tb));
		cg_e(g, "movq (%rax), %rdx");
		cg_e(g, "movq 8(%rax), %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", s.ta));
		cg_e(g, "movq (%rax), %rdi");
		cg_e(g, "movq 8(%rax), %rsi");
		cg_e(g, "pushq %rax");
		cg_e(g, cg_fmt(g->c, "call %s", i128_div_sym(signed_, op)));
		cg_e(g, "popq %rcx");
		cg_unt(g, s.k);
		i128_pair_out(g);
		return;
	}
	if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0
	    || strcmp(op, "<") == 0 || strcmp(op, "<=") == 0
	    || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0) {
		i128_compare(g, n, signed_);
		return;
	}
	if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0) {
		i128_shift(g, n, signed_);
		return;
	}
	cg_err(g, n, "sema", op,
	    cg_fmt(g->c, "'%s' on 128-bit values is not in the subset (§5)", op));
}

/* era _i128_compare. */
static void i128_compare(BlccCodegen *g, BlccNode *n, int signed_)
{
	const char *op = n->text;
	I128Stage s = i128_stage2(g, n);
	const char *ta = s.ta, *tb = s.tb;

	if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", ta));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", tb));
		cg_e(g, "movq (%rcx), %rax");
		cg_e(g, "xorq (%rdx), %rax");
		cg_e(g, "movq 8(%rcx), %rcx");
		cg_e(g, "xorq 8(%rdx), %rcx");
		cg_e(g, "orq %rcx, %rax");
		cg_e(g, cg_fmt(g->c, "%s %%al",
		    strcmp(op, "==") == 0 ? "sete" : "setne"));
		cg_e(g, "movzbl %al, %eax");
		cg_unt(g, s.k);
		return;
	}
	if (strcmp(op, "<=") == 0 || strcmp(op, ">") == 0) {
		ta = s.tb;
		tb = s.ta;
	}
	cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", ta));
	cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", tb));
	cg_e(g, "movq (%rcx), %rax");
	cg_e(g, "cmpq (%rdx), %rax");
	cg_e(g, "movq 8(%rcx), %rax");
	cg_e(g, "sbbq 8(%rdx), %rax");
	cg_e(g, cg_fmt(g->c, "%s %%al",
	    (strcmp(op, "<") == 0 || strcmp(op, ">") == 0)
	    ? (signed_ ? "setl" : "setc")
	    : (signed_ ? "setge" : "setnc")));
	cg_e(g, "movzbl %al, %eax");
	cg_unt(g, s.k);
}

/* era _i128_emit_shift_imm. */
static void i128_shift_imm(BlccCodegen *g, const char *op, long k, int signed_)
{
	if (strcmp(op, "<<") == 0) {
		if (k < 64) {
			cg_e(g, cg_fmt(g->c, "shldq $%ld, %%rax, %%rdx", k));
			cg_e(g, cg_fmt(g->c, "shlq $%ld, %%rax", k));
		} else if (k == 64) {
			cg_e(g, "movq %rax, %rdx");
			cg_e(g, "xorl %eax, %eax");
		} else {
			cg_e(g, "movq %rax, %rdx");
			cg_e(g, "xorl %eax, %eax");
			cg_e(g, cg_fmt(g->c, "shlq $%ld, %%rdx", k - 64));
		}
		return;
	}
	if (k < 64) {
		cg_e(g, cg_fmt(g->c, "shrdq $%ld, %%rdx, %%rax", k));
		cg_e(g, cg_fmt(g->c, "%s $%ld, %%rdx",
		    signed_ ? "sarq" : "shrq", k));
	} else if (k == 64) {
		cg_e(g, "movq %rdx, %rax");
		if (signed_) {
			cg_e(g, "cqto");
		} else {
			cg_e(g, "xorl %edx, %edx");
		}
	} else {
		cg_e(g, "movq %rdx, %rax");
		if (signed_) {
			cg_e(g, "cqto");
			cg_e(g, cg_fmt(g->c, "sarq $%ld, %%rax", k - 64));
		} else {
			cg_e(g, "xorl %edx, %edx");
			cg_e(g, cg_fmt(g->c, "shrq $%ld, %%rax", k - 64));
		}
	}
}

/* era _i128_shift. */
static void i128_shift(BlccCodegen *g, BlccNode *n, int signed_)
{
	BlccNode *r = n->kids[1];
	long k = cg_i128_value(g, n->kids[0]);

	cg_e(g, "movq 8(%rax), %rdx");
	cg_e(g, "movq (%rax), %rax");
	cg_unt(g, k);
	if (r->kind == BLCC_AST_INT_LIT) {
		long cnt = (long)r->imm;

		if (cnt < 0 || cnt > 127) {
			cg_err(g, r, "sema", n->text,
			    "shift amount must be a constant in 0..127 for a 128-bit value (§4)");
			return;
		}
		if (cnt != 0) {
			i128_shift_imm(g, n->text, cnt, signed_);
		}
		i128_pair_out(g);
		return;
	}
	{
		const char *t = cg_t(g);

		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, r);
		cg_e(g, "movq %rax, %rcx");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
		cg_unt(g, 1);
		if (strcmp(n->text, "<<") == 0) {
			cg_e(g, "xorl %esi, %esi");
			cg_e(g, "shldq %rax, %rdx");
			cg_e(g, "shlq %cl, %rax");
			cg_e(g, "andb $64, %cl");
			cg_e(g, "cmovne %rax, %rdx");
			cg_e(g, "cmovne %rsi, %rax");
		} else if (!signed_) {
			cg_e(g, "xorl %esi, %esi");
			cg_e(g, "shrdq %rdx, %rax");
			cg_e(g, "shrq %cl, %rdx");
			cg_e(g, "andb $64, %cl");
			cg_e(g, "cmovne %rdx, %rax");
			cg_e(g, "cmovne %rsi, %rdx");
		} else {
			cg_e(g, "shrdq %rdx, %rax");
			cg_e(g, "sarq %cl, %rdx");
			cg_e(g, "movq %rdx, %rsi");
			cg_e(g, "sarq $63, %rsi");
			cg_e(g, "andb $64, %cl");
			cg_e(g, "cmovne %rdx, %rax");
			cg_e(g, "cmovne %rsi, %rdx");
		}
		i128_pair_out(g);
	}
}

/* era _i128_cast: one dispatch for every Cast with a 128-bit side.
 * Returns 1 when handled. */
int cg_i128_cast(BlccCodegen *g, BlccNode *n, const BlccTy *ty)
{
	const BlccTy *st = cg_decay(g, cg_expr_ty(g, n->kids[1]));

	if (!is_i128d(g, ty) && !is_i128d(g, st)) {
		return 0;
	}
	if (is_i128d(g, st) && is_i128d(g, ty)) {
		cg_expr(g, n->kids[1]);
		return 1;
	}
	if (is_i128d(g, st)) {
		cg_expr(g, n->kids[1]);
		cg_e(g, "movq (%rax), %rax");
		if (ty != 0 && ty->kind == BLCC_TY_BUILTIN) {
			cg_conv(g, ty, n);
		}
		return 1;
	}
	(void)cg_i128_value(g, n->kids[1]);
	return 1;
}
