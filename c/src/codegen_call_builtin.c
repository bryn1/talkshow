/*
 * reason: cg_call's builtin/intrinsic families are one era dispatch
 * seam (expr_emitter.py 546-853); splitting it would be a law edit.
 * c/src/codegen_call_builtin.c — the builtin hint/intrinsic families
 * of cg_call (era _ex_call, expr_emitter.py 546-853, 712-732): the
 * §2.7 va intrinsics, the §1 row 19 bit-manipulation intrinsics,
 * prefetch / frame / return_address / unreachable, and the §2.12
 * types_compatible_p identity fold. Returns 1 when the call was
 * handled (incl. the LOUD cg_err arms), 0 when `name` is not one of
 * these families — cg_call then tries the §6 BUILTINS table, the
 * indirect door, or the T7 ICE. §4.9: no libc includes.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
static int builtin_mem(BlccCodegen *g, BlccNode *call, const char *name);

static int nargs(BlccNode *call)
{
	return (int)call->n_kids - 1;
}

static int err_arity(BlccCodegen *g, BlccNode *call, const char *name,
    long want)
{
	cg_err(g, call, "sema", name,
	    cg_fmt(g->c, "'%s' takes exactly %ld argument(s) (§1 row 19)",
	        name, want));
	return 1;
}

static int builtin_va(BlccCodegen *g, BlccNode *call, const char *name)
{
	long named = g->fn_named;
	long gp = named < 6 ? 8 * named : 48;
	long ovf = 16 + 8 * (named > 6 ? named - 6 : 0);

	if (strcmp(name, "__builtin_va_start") == 0) {
		if (nargs(call) != 2) {
			return err_arity(g, call, name, 2);
		}
		cg_expr(g, call->kids[1]);
		cg_e(g, cg_fmt(g->c, "movl $%ld, %%ecx", gp));
		cg_e(g, "movl %ecx, (%rax)");            /* VA_GP_OFF = 0 */
		cg_e(g, "movl $48, 4(%rax)");            /* VA_FP_OFF = 4 */
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rcx", ovf));
		cg_e(g, "movq %rcx, 8(%rax)");           /* VA_OVF_OFF = 8 */
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rcx", g->var_save));
		cg_e(g, "movq %rcx, 16(%rax)");          /* VA_RSA_OFF = 16 */
		return 1;
	}
	if (strcmp(name, "__builtin_va_end") == 0) {
		if (nargs(call) != 1) {
			return err_arity(g, call, name, 1);
		}
		return 1; /* blcc model: no-op */
	}
	if (strcmp(name, "__builtin_va_copy") == 0) {
		char *t;
		int i;

		if (nargs(call) != 2) {
			return err_arity(g, call, name, 2);
		}
		cg_expr(g, call->kids[2]);               /* src -> %rax */
		t = (char *)cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_expr(g, call->kids[1]);               /* dst -> %rax */
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t));
		cg_unt(g, 1);
		for (i = 0; i < 3; i++) {
			cg_e(g, cg_fmt(g->c, "movq %ld(%%rcx), %%rdx", 8 * i));
			cg_e(g, cg_fmt(g->c, "movq %%rdx, %ld(%%rax)", 8 * i));
		}
		return 1;
	}
	/* __builtin_va_arg(ap, TYPE): type rides kids[2] */
	{
		const BlccTy *ty;
		long sz;
		const char *l_ovf, *l_end;

		if (nargs(call) != 2) {
			return err_arity(g, call, name, 2);
		}
		ty = cg_conv_ty(g, call->kids[2]);
		if (ty != 0) {
			const BlccTy *d = cg_decay(g, ty);

			if (d->kind == BLCC_TY_BUILTIN
			    && (d->bid == BLCC_B_FLOAT || d->bid == BLCC_B_DOUBLE)) {
				cg_err(g, call, "sema", "float",
				    "va_arg of 'float'/'double' is not in the "
				    "subset — the tree has ZERO FP va args "
				    "(§2.7)");
				return 1;
			}
			if (d->kind == BLCC_TY_STRUCT) {
				cg_err(g, call, "sema", "struct",
				    "va_arg of a 'struct' type breaks the "
				    "8-byte-slot model (§2.7 all-GP)");
				return 1;
			}
			sz = cg_size(g, ty, call);
			if (g->fail) {
				return 1;
			}
			if (sz > 8) {
				cg_err(g, call, "sema", name,
				    "va_arg type wider than 8 bytes is beyond "
				    "the GP-slot model (§2.7)");
				return 1;
			}
		}
		cg_expr(g, call->kids[1]);               /* %rax = &ap[0] */
		cg_e(g, "movq %rax, %rsi");
		cg_e(g, "movl (%rax), %ecx");            /* gp_offset */
		l_ovf = cg_label(g, "va");
		l_end = cg_label(g, "va");
		cg_e(g, cg_fmt(g->c, "cmpl $48, %%ecx"));
		cg_e(g, cg_fmt(g->c, "jge %s", l_ovf));
		cg_e(g, "movq 16(%rsi), %rdx");          /* register save area */
		cg_e(g, "addq %rcx, %rdx");
		cg_load(g, ty, "(%rdx)", call);
		cg_e(g, "addq $8, (%rsi)");
		cg_e(g, cg_fmt(g->c, "jmp %s", l_end));
		cg_line(g, cg_fmt(g->c, "%s:", l_ovf));
		cg_e(g, "movq 8(%rsi), %rdx");           /* overflow area */
		cg_load(g, ty, "(%rdx)", call);
		cg_e(g, "addq $8, 8(%rsi)");
		cg_line(g, cg_fmt(g->c, "%s:", l_end));
		return 1;
	}
}

static int builtin_bit(BlccCodegen *g, BlccNode *call, const char *name)
{
	if (nargs(call) != 1) {
		return err_arity(g, call, name, 1);
	}
	cg_expr(g, call->kids[1]);
	if (strcmp(name, "__builtin_bswap16") == 0) {
		cg_e(g, "movzwl %ax, %eax");
		cg_e(g, "rorw $8, %ax");
	} else if (strcmp(name, "__builtin_bswap32") == 0) {
		cg_e(g, "bswapl %eax");
	} else if (strcmp(name, "__builtin_bswap64") == 0) {
		cg_e(g, "bswapq %rax");
	} else if (strcmp(name, "__builtin_ctz") == 0) {
		cg_e(g, "bsrl %eax, %eax");
	} else if (strcmp(name, "__builtin_ctzll") == 0) {
		cg_e(g, "bsfq %rax, %rax");
	} else if (strcmp(name, "__builtin_clz") == 0) {
		cg_e(g, "bsrl %eax, %ecx");
		cg_e(g, "movl $31, %eax");
		cg_e(g, "subl %ecx, %eax");
	} else if (strcmp(name, "__builtin_clzll") == 0) {
		cg_e(g, "bsrq %rax, %rcx");
		cg_e(g, "movl $63, %eax");
		cg_e(g, "subl %ecx, %eax");
	} else if (strcmp(name, "__builtin_ffs") == 0) {
		const char *l0 = cg_label(g, "ffs0");
		const char *l1 = cg_label(g, "ffs1");

		cg_e(g, "testl %eax, %eax");
		cg_e(g, cg_fmt(g->c, "jz %s", l0));
		cg_e(g, "bsfl %eax, %eax");
		cg_e(g, "incl %eax");
		cg_e(g, cg_fmt(g->c, "jmp %s", l1));
		cg_line(g, cg_fmt(g->c, "%s:", l0));
		cg_e(g, "xorl %eax, %eax");
		cg_line(g, cg_fmt(g->c, "%s:", l1));
	}
	return 1;
}

static int builtin_frame(BlccCodegen *g, BlccNode *call, const char *name)
{
	long k;

	if (nargs(call) != 1) {
		return err_arity(g, call, name, 1);
	}
	if (!cg_asm_const(call->kids[1], &k) || k != 0) {
		cg_err(g, call, "sema", name,
		    "'__builtin_return_address' levels above 0 are not "
		    "in the subset (§5)");
		return 1;
	}
	cg_e(g, strcmp(name, "__builtin_return_address") == 0
	    ? "movq 8(%rbp), %rax" : "movq %rbp, %rax");
	return 1;
}

int cg_call_builtin(BlccCodegen *g, BlccNode *call, const char *name)
{
	if (strcmp(name, "__builtin_memcpy") == 0
	    || strcmp(name, "__builtin_memset") == 0
	    || strcmp(name, "__builtin_memcmp") == 0
	    || strcmp(name, "__builtin_memmove") == 0
	    || strcmp(name, "memcpy") == 0
	    || strcmp(name, "memset") == 0
	    || strcmp(name, "memcmp") == 0
	    || strcmp(name, "memmove") == 0) {
		return builtin_mem(g, call, name);
	}
	if (strcmp(name, "__builtin_types_compatible_p") == 0) {
		if (nargs(call) != 2) {
			return err_arity(g, call, name, 2);
		}
		cg_imm(g, g->fp != 0
		    && blcc_types_compat(g->fp, call->kids[1],
		        call->kids[2]) ? 1 : 0);
		return 1;
	}
	if (strcmp(name, "__builtin_unreachable") == 0) {
		if (nargs(call) != 0) {
			return err_arity(g, call, name, 0);
		}
		cg_imm(g, 0);
		return 1;
	}
	if (strcmp(name, "__builtin_prefetch") == 0) {
		if (nargs(call) < 1 || nargs(call) > 3) {
			cg_err(g, call, "sema", name,
			    "'__builtin_prefetch' takes 1-3 arguments "
			    "(§1 row 19)");
			return 1;
		}
		cg_imm(g, 0);
		return 1;
	}
	if (strcmp(name, "__builtin_return_address") == 0
	    || strcmp(name, "__builtin_frame_address") == 0) {
		return builtin_frame(g, call, name);
	}
	if (strncmp(name, "__builtin_va_", 12) == 0) {
		return builtin_va(g, call, name);
	}
	if (strcmp(name, "__builtin_bswap16") == 0
	    || strcmp(name, "__builtin_bswap32") == 0
	    || strcmp(name, "__builtin_bswap64") == 0
	    || strcmp(name, "__builtin_ctz") == 0
	    || strcmp(name, "__builtin_ctzll") == 0
	    || strcmp(name, "__builtin_clz") == 0
	    || strcmp(name, "__builtin_clzll") == 0
	    || strcmp(name, "__builtin_ffs") == 0) {
		return builtin_bit(g, call, name);
	}
	(void)strncmp;
	return 0;
}

/* ---- §2.17 mem folds (memfold.py): runtime-size arms. Constant
 * sizes <= 16 ride the straight-line chunk law; larger / runtime
 * sizes ride rep movsb/stosb and the byte loops. ---- */

static int mem_chunks(int n, int *offs, int *ws)
{
	static const int W[4] = { 8, 4, 2, 1 };
	int cnt = 0, off = 0, wi;

	for (wi = 0; wi < 4; wi++) {
		while (n - off >= W[wi]) {
			offs[cnt] = off;
			ws[cnt] = W[wi];
			cnt++;
			off += W[wi];
		}
	}
	return cnt;
}

static void mem_copy_pairs(BlccCodegen *g, int cn, int down)
{
	int offs[20], ws[20], cnt = mem_chunks(cn, offs, ws), i;

	for (i = 0; i < cnt; i++) {
		int j = down ? cnt - 1 - i : i;

		switch (ws[j]) {
		case 8:
			cg_e(g, cg_fmt(g->c, "movq %ld(%%rsi), %%rax", (long)offs[j]));
			cg_e(g, cg_fmt(g->c, "movq %%rax, %ld(%%rdi)", (long)offs[j]));
			break;
		case 4:
			cg_e(g, cg_fmt(g->c, "movl %ld(%%rsi), %%edx", (long)offs[j]));
			cg_e(g, cg_fmt(g->c, "movl %%edx, %ld(%%rdi)", (long)offs[j]));
			break;
		case 2:
			cg_e(g, cg_fmt(g->c, "movzwl %ld(%%rsi), %%edx", (long)offs[j]));
			cg_e(g, cg_fmt(g->c, "movw %%dx, %ld(%%rdi)", (long)offs[j]));
			break;
		default:
			cg_e(g, cg_fmt(g->c, "movzbl %ld(%%rsi), %%edx", (long)offs[j]));
			cg_e(g, cg_fmt(g->c, "movb %%dl, %ld(%%rdi)", (long)offs[j]));
			break;
		}
	}
}

static void mem_count(BlccCodegen *g, int have_cn, long cn, const char *tn)
{
	if (have_cn) {
		cg_e(g, cg_fmt(g->c, "movl $%ld, %%ecx", cn));
	} else {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", tn));
	}
}

static int builtin_mem(BlccCodegen *g, BlccNode *call, const char *name)
{
	const char *plain = name;
	char *td, *tm, *tn;
	int have_cn = 0, have_cf = 0;
	long cn = 0, cf = 0;
	int is_cmp, is_set, is_mv;

	if (strncmp(name, "__builtin_", 10) == 0) {
		plain = name + 10;
	}
	is_cmp = strcmp(plain, "memcmp") == 0;
	is_set = strcmp(plain, "memset") == 0;
	is_mv = strcmp(plain, "memmove") == 0;
	if (nargs(call) != 3) {
		return err_arity(g, call, name, 3);
	}
	cg_expr(g, call->kids[1]);
	td = (char *)cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", td));
	cg_expr(g, call->kids[2]);
	tm = (char *)cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", tm));
	cg_expr(g, call->kids[3]);
	tn = (char *)cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", tn));
	if (cg_asm_const_fold(g, call->kids[3], &cn)) {
		have_cn = 1;
		if (cn < 0 || cn > 2147483647L) {
			cg_err(g, call, "sema", name,
			    "mem* size constant exceeds the implementation "
			    "limit (§2.17)");
			return 1;
		}
	}
	/* era _mem_fold: the memset fill byte folds ONLY when the size is
	 * a constant too (a variable size keeps the runtime temp load). */
	if (is_set && have_cn && cg_asm_const_fold(g, call->kids[2], &cf)) {
		have_cf = 1;
	}
	if (is_cmp) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdi", td));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rsi", tm));
		mem_count(g, have_cn, cn, tn);
		{
			const char *lab = cg_label(g, "mc");

			cg_line(g, cg_fmt(g->c, "%sl:", lab));
			cg_e(g, "testq %rcx, %rcx");
			cg_e(g, cg_fmt(g->c, "je %se", lab));
			cg_e(g, "movzbl (%rdi), %eax");
			cg_e(g, "movzbl (%rsi), %edx");
			cg_e(g, "cmpl %edx, %eax");
			cg_e(g, cg_fmt(g->c, "jne %sn", lab));
			cg_e(g, "incq %rdi");
			cg_e(g, "incq %rsi");
			cg_e(g, "decq %rcx");
			cg_e(g, cg_fmt(g->c, "jmp %sl", lab));
			cg_line(g, cg_fmt(g->c, "%sn:", lab));
			cg_e(g, "subl %edx, %eax");
			cg_e(g, "movslq %eax, %rax");
			cg_e(g, cg_fmt(g->c, "jmp %sd", lab));
			cg_line(g, cg_fmt(g->c, "%se:", lab));
			cg_e(g, "xorl %eax, %eax");
			cg_line(g, cg_fmt(g->c, "%sd:", lab));
		}
	} else if (is_set) {
		int offs[20], ws[20], cnt, i;

		cg_e(g, cg_fmt(g->c, "movq %s, %%rdi", td));
		if (have_cn && cn <= 16 && have_cf) {
			long b = cf & 0xFF;

			cnt = mem_chunks((int)cn, offs, ws);
			for (i = 0; i < cnt; i++) {
				if (b == 0) {
					cg_e(g, cg_fmt(g->c, "%s $0, %ld(%%rdi)",
					    ws[i] == 8 ? "movq"
					    : ws[i] == 4 ? "movl"
					    : ws[i] == 2 ? "movw" : "movb",
					    (long)offs[i]));
				} else if (ws[i] == 8) {
					cg_e(g, cg_fmt(g->c, "movabsq $0x%ld, %%rax",
					    (unsigned long)b * 0x0101010101010101UL));
					cg_e(g, cg_fmt(g->c, "movq %%rax, %ld(%%rdi)",
					    (long)offs[i]));
				} else if (ws[i] == 4) {
					long v = b * 0x01010101L;

					cg_e(g, cg_fmt(g->c, "movl $%ld, %ld(%%rdi)",
					    v < 2147483648L ? v : v - 4294967296L,
					    (long)offs[i]));
				} else if (ws[i] == 2) {
					long v = b * 0x0101L;

					cg_e(g, cg_fmt(g->c, "movw $%ld, %ld(%%rdi)",
					    v < 32768L ? v : v - 65536L, (long)offs[i]));
				} else {
					cg_e(g, cg_fmt(g->c, "movb $%ld, %ld(%%rdi)",
					    b < 128 ? b : b - 256, (long)offs[i]));
				}
			}
		} else {
			if (have_cf) {
				cg_e(g, cg_fmt(g->c, "movabsq $0x%ld, %%rax",
				    (unsigned long)(cf & 0xFF)
				    * 0x0101010101010101UL));
			} else {
				cg_e(g, cg_fmt(g->c, "movq %s, %%rax", tm));
			}
			mem_count(g, have_cn, cn, tn);
			cg_e(g, "rep stosb");
		}
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", td));
	} else if (is_mv) {
		const char *lab = cg_label(g, "mm");

		cg_e(g, cg_fmt(g->c, "movq %s, %%rdi", td));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rsi", tm));
		cg_e(g, "cmpq %rsi, %rdi");
		cg_e(g, cg_fmt(g->c, "jb %sf", lab));
		if (have_cn && cn <= 16) {
			mem_copy_pairs(g, (int)cn, 1);
			cg_e(g, cg_fmt(g->c, "jmp %sd", lab));
		} else {
			mem_count(g, have_cn, cn, tn);
			cg_line(g, cg_fmt(g->c, "%sb:", lab));
			cg_e(g, "testq %rcx, %rcx");
			cg_e(g, cg_fmt(g->c, "je %sd", lab));
			cg_e(g, "decq %rcx");
			cg_e(g, "movzbl (%rsi,%rcx), %eax");
			cg_e(g, "movb %al, (%rdi,%rcx)");
			cg_e(g, cg_fmt(g->c, "jmp %sb", lab));
		}
		cg_line(g, cg_fmt(g->c, "%sf:", lab));
		if (have_cn && cn <= 16) {
			mem_copy_pairs(g, (int)cn, 0);
		} else {
			mem_count(g, have_cn, cn, tn);
			cg_e(g, "rep movsb");
		}
		cg_line(g, cg_fmt(g->c, "%sd:", lab));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", td));
	} else {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdi", td));
		cg_e(g, cg_fmt(g->c, "movq %s, %%rsi", tm));
		if (have_cn && cn <= 16) {
			mem_copy_pairs(g, (int)cn, 0);
		} else {
			mem_count(g, have_cn, cn, tn);
			cg_e(g, "rep movsb");
		}
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", td));
	}
	cg_unt(g, 3);
	return 1;
}
