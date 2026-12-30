/*
 * c/src/asm_alloc.c — inline-asm pool allocation + operand staging
 * (M8 T7b, MC 13792 phase 2 / card 13866; era blcc/asmgen.py
 * _asm_alloc/_asm_eval_in/_asm_addr_emit ported): greedy POOL
 * assignment (outputs then inputs; clobber/implicit/fixed excluded),
 * match linking, input evaluation into value slots, computed
 * address emission.
 */

#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

static const char *const POOL[] = {
	"rax", "rcx", "rdx", "rbx", "rsi", "rdi",
	"r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"
};
#define N_POOL 16

static int in_list(const char **list, int n, const char *s)
{
	int i;

	for (i = 0; i < n; i++) {
		if (strcmp(list[i], s) == 0) {
			return 1;
		}
	}
	return 0;
}

static void asm_err(BlccCodegen *g, BlccNode *at, const char *found,
    const char *msg)
{
	cg_err(g, at, "asm", found, msg);
}

void alloc_ops(BlccCodegen *g, AsmOp *ops, int nops, int n_out,
    char **clo, int n_clo, const char **iuse, int n_use,
    const char **idef, int n_def, BlccNode *stmt)
{
	const char *excl[32];
	int n_excl = 0, i, j;
	const char *taken[16];
	int n_taken = 0;

	for (i = 0; i < n_clo; i++) {
		excl[n_excl++] = clo[i];
	}
	for (i = 0; i < n_use; i++) {
		excl[n_excl++] = iuse[i];
	}
	for (i = 0; i < n_def; i++) {
		excl[n_excl++] = idef[i];
	}
	for (i = 0; i < nops; i++) {
		if ((ops[i].form == 0 || ops[i].form == 4)
		    && ops[i].reg != 0) {
			excl[n_excl++] = ops[i].reg;
		}
	}
	/* greedy in ops[] order (outputs precede inputs) */
	for (i = 0; i < nops; i++) {
		AsmOp *o = &ops[i];
		int need = 0;

		if (o->form == 0 && o->reg == 0) {
			need = 1; /* reg operand */
		} else if (o->form == 1 && o->mem == 0) {
			need = 1; /* computed memory: base reg */
		}
		if (!need) {
			continue;
		}
		for (j = 0; j < N_POOL; j++) {
			if (!in_list(excl, n_excl, POOL[j])
			    && !in_list(taken, n_taken, POOL[j])) {
				o->reg = POOL[j];
				taken[n_taken++] = POOL[j];
				break;
			}
		}
		if (o->reg == 0) {
			asm_err(g, stmt, "asm",
			    "inline asm register pressure: no pool colour");
			return;
		}
	}
	for (i = 0; i < nops; i++) {
		if (ops[i].form == 3) {
			AsmOp *tgt = 0;

			if (ops[i].ci.match >= 0) {
				if (ops[i].ci.match >= n_out) {
					asm_err(g, ops[i].node, "asm",
					    "matching constraint names no output");
					return;
				}
				tgt = &ops[ops[i].ci.match];
			} else {
				int k;

				for (k = 0; k < n_out; k++) {
					if (ops[k].node->text != 0
					    && ops[k].node->text != 0
					    && strcmp(ops[k].node->text,
						ops[i].ci.sym) == 0) {
						tgt = &ops[k];
						break;
					}
				}
				if (tgt == 0) {
					asm_err(g, ops[i].node, "asm",
					    "symbolic match names no operand");
					return;
				}
			}
			if (tgt->form != 0 || tgt->reg == 0) {
				asm_err(g, ops[i].node, "asm",
				    "matching constraint onto a non-register "
				    "operand");
				return;
			}
			ops[i].reg = tgt->reg;
			ops[i].form = 0;
		}
	}
}

long op_width(BlccCodegen *g, AsmOp *o, BlccNode *at)
{
	const BlccTy *ty = cg_expr_ty(g, o->node->kids[0]);

	if (ty == 0) {
		return 8;
	}
	return cg_size(g, cg_decay(g, ty), at);
}

void eval_in(BlccCodegen *g, AsmOp *o, BlccNode *stmt)
{
	const char *st = asm_static_value(g, o->node->kids[0]);

	if (st != 0) {
		o->vslot = st;
		return;
	}
	cg_expr(g, o->node->kids[0]);
	{
		long off = cg_slot_long(g, stmt);

		cg_e(g, asm_fmt(g, "movq %%rax, %ld(%%rbp)", off));
		o->vslot = asm_fmt(g, "%ld(%%rbp)", off);
	}
}

/* Era _asm_matable (asmgen.py): a memory operand needs
 * materialization when the address law refuses it — a Cast (any
 * operand) or a constant-foldable rvalue; addressable shapes and the
 * value-as-address family answer False. */
static int asm_matable(BlccNode *e)
{
	switch (e->kind) {
	case BLCC_AST_CAST:
	case BLCC_AST_BINARY:
	case BLCC_AST_INT_LIT:
	case BLCC_AST_CHAR_LIT:
	case BLCC_AST_BCP_DEFERRED:
		return 1;
	case BLCC_AST_UNARY:
		return strcmp(e->text, "*") != 0;
	default:
		return 0;
	}
}

void addr_emit(BlccCodegen *g, AsmOp *o, BlccNode *stmt, int is_in)
{
	BlccNode *e = o->node->kids[0];

	if (o->ci.cls == 'p' && e->kind != BLCC_AST_UNARY) {
		cg_expr(g, e);
	} else if (is_in && asm_matable(e)) {
		/* Era _asm_addr_emit {F} door: park the value in a fresh
		 * slot and answer its address — the memory IS the temp,
		 * not the source object's address. */
		long off;

		cg_expr(g, e);
		off = cg_slot_long(g, stmt);
		cg_e(g, asm_fmt(g, "movq %%rax, %ld(%%rbp)", off));
		cg_e(g, asm_fmt(g, "leaq %ld(%%rbp), %%rax", off));
		o->vslot = asm_fmt(g, "%ld(%%rbp)", off);
	} else {
		cg_addr(g, e);
	}
}

