/*
 * reason: ONE inline-asm emission pipeline (era _stmt_asm stages 1-8:
 * build -> alloc -> placement -> template -> write-back) — the
 * §3.10 bind form rides the same stages, not a second home.
 * c/src/asm_gen.c — inline-asm generation (M8 T7b, MC 13792 phase 2 /
 * card 13866; era blcc/asmgen.py ported for the driven subset).
 *
 * Pipeline (era _stmt_asm): build operands (constraint -> reg/mem/
 * imm/match), normalize clobbers, implicit-reg scan, §3.2 pool
 * allocation (outputs then inputs, clobber/implicit/fixed excluded),
 * §3.6-T callee-saved bracket, input evaluation + placement,
 * template substitution, write-back, L9 section belt.
 * Register-asm binds, bitfields, and the 'g'/'p' computed frontiers
 * are LOUD-deferred; 'm' computed addresses ride cg_addr.
 */

#include "blcc/codegen.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"

static void asm_err(BlccCodegen *g, BlccNode *at, const char *found,
    const char *msg)
{
	cg_err(g, at, "asm", found, msg);
}

static const char *const CALLEE_SAVED[] = { "rbx", "r12", "r13", "r14", "r15" };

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

static const char *movop(long w)
{
	return w == 1 ? "movb" : w == 2 ? "movw" : w == 4 ? "movl" : "movq";
}


static void build_op(BlccCodegen *g, AsmOp *o, BlccNode *stmt, int is_out)
{
	BlccNode *opn = o->node;
	BlccNode *e = opn->kids[0];
	int is_sym;
	long val, so;
	const char *sn;

	o->form = 0;
	o->reg = 0;
	o->mem = 0;
	o->vslot = 0;
	o->aslot = -1;
	if (!asm_parse_constraint(g, opn->kids[1]->text, opn, &o->ci)) {
		return;
	}
	if (o->ci.cls == 'x') {
		o->form = 3;
		return;
	}
	if (o->ci.cls == 'f') {
		o->reg = o->ci.fixed;
		if (is_out) {
			o->mem = asm_static(g, e);
		}
		return;
	}
	/* T11-pre16 §3.10: a bind operand (local loc reg or file-scope
	 * bind) rides its register directly — never the pool. */
	if (e != 0 && e->kind == BLCC_AST_IDENT) {
		const BlccLoc *l = cg_loc_find(g, e->text);
		int stable = 0;
		const char *reg = 0;

		if (l != 0 && l->reg != 0) {
			reg = l->reg;
			o->shadow = l->off;
			stable = strcmp(reg, "rbx") == 0
			    || strcmp(reg, "r12") == 0
			    || strcmp(reg, "r13") == 0
			    || strcmp(reg, "r14") == 0
			    || strcmp(reg, "r15") == 0
			    || strcmp(reg, "rsp") == 0
			    || strcmp(reg, "rbp") == 0;
		} else {
			reg = cg_global_bind(g, e->text, &stable);
			o->shadow = -1;
		}
		if (reg != 0) {
			if (o->ci.cls == 'm' || o->ci.cls == 'p'
			    || o->ci.cls == 'i' || o->ci.cls == 'I'
			    || o->ci.cls == 'N' || o->ci.cls == 'n'
			    || o->ci.cls == 'g') {
				asm_err(g, opn, opn->kids[1]->text,
				    "register-bound variable with constraint "
				    "— a §3.10 bind is a REGISTER operand "
				    "(S17)");
				return;
			}
			o->form = 4;
			o->reg = reg;
			o->bind_stable = stable;
			return;
		}
	}
	if (o->ci.cls == 'i' || o->ci.cls == 'I' || o->ci.cls == 'N'
	    || o->ci.cls == 'n') {
		if (asm_fold(g, e, &is_sym, &val, &sn, &so)) {
			long lo = o->ci.cls == 'i' ? -2147483648L : 0;
			long hi = o->ci.cls == 'i' ? 2147483647L
			    : o->ci.cls == 'I' ? 63 : 255;

			if (!is_sym && (val < lo || val > hi)) {
				asm_err(g, opn, opn->kids[1]->text,
				    "immediate out of range for constraint");
				return;
			}
			o->form = 2;
			o->is_sym = is_sym;
			o->imm = val;
			o->sym_name = sn;
			o->sym_off = so;
			return;
		}
		if (o->ci.alt != 0) {
			o->ci.cls = o->ci.alt;
		} else {
			asm_err(g, opn, opn->kids[1]->text,
			    asm_fmt(g, "constraint '%s' operand is not a "
			    "compile-time constant (S5/L4: the closure is "
			    "{int, symbol, symbol+off})",
			    opn->kids[1]->text));
			return;
		}
	}
	if (o->ci.cls == 'g') {
		const char *st = asm_static(g, e);

		if (st != 0) {
			o->form = 1;
			o->mem = st;
			return;
		}
		if (asm_fold(g, e, &is_sym, &val, &sn, &so)) {
			o->form = 2;
			o->is_sym = is_sym;
			o->imm = val;
			o->sym_name = sn;
			o->sym_off = so;
			return;
		}
		return; /* reg */
	}
	if (o->ci.cls == 'm' || o->ci.cls == 'p') {
		o->form = 1;
		o->mem = asm_static(g, e);
		if (o->ci.cls == 'p' && o->mem != 0
		    && e->kind != BLCC_AST_UNARY) {
			const BlccTy *et = cg_expr_ty(g, e);

			if (et != 0 && et->kind != BLCC_TY_ARRAY) {
				o->mem = 0;
			}
		}
		return;
	}
	/* r / q / cc: reg form; out regs carry their static target */
	if (is_out) {
		o->mem = asm_static(g, e);
	}
	(void)stmt;
}

void cg_stmt_asm(BlccCodegen *g, BlccNode *stmt)
{
	int n_out = (int)(stmt->imm >> 8 & 0xff);
	int n_ins = (int)(stmt->imm >> 16 & 0xff);
	int n_clo = (int)(stmt->imm >> 24 & 0xff);
	int n_lab = (int)stmt->len;
	int is_goto = (stmt->imm & 2) != 0;
	int nops = n_out + n_ins;
	AsmOp *ops;
	char *clo[16];
	int n_clo_n = 0;
	const char *iuse[16];
	const char *idef[16];
	int n_use = 0, n_def = 0;
	const char *T[8];
	const char *tslot[8];
	int n_T = 0;
	int i, k;
	char *sub;

	if (n_lab > 0 && !is_goto) {
		asm_err(g, stmt, ":", "an asm LABELS section without "
		    "'goto' is not in the grammar (§3 L0/S15)");
		return;
	}
	if (g->fd != 0 && strcmp(g->fd->text, "<none>") == 0) {
		asm_err(g, stmt, "asm", "inline asm inside a file-scope "
		    "initializer is not in the subset");
		return;
	}
	ops = blcc_arena_alloc(&g->c->arena,
	    sizeof(AsmOp) * (nops > 0 ? nops : 1));
	if (ops == 0) {
		return;
	}
	for (i = 0; i < nops; i++) {
		memset(&ops[i], 0, sizeof(AsmOp));
		ops[i].node = stmt->kids[i];
		ops[i].aslot = -1;
		build_op(g, &ops[i], stmt, i < n_out);
		if (g->fail) {
			return;
		}
	}
	for (i = 0; i < n_clo; i++) {
		char buf[32];

		if (!asm_norm_clobber(g, stmt, stmt->kids[nops + i]->text,
		    buf, sizeof(buf))) {
			return;
		}
		if (strcmp(buf, "memory") == 0 || strcmp(buf, "cc") == 0) {
			continue;
		}
		if (strcmp(buf, "rsp") == 0 || strcmp(buf, "rbp") == 0) {
			asm_err(g, stmt, buf,
			    "clobber of %rsp/%rbp is not in the subset");
			return;
		}
		clo[n_clo_n++] = asm_fmt(g, "%s", buf);
	}
	if (is_goto) {
		for (i = 0; i < n_out; i++) {
			if (ops[i].ci.readwrite) {
				asm_err(g, stmt, "+",
				    "asm-goto with a '+' (TIED) output is LOUD");
				return;
			}
		}
		for (i = 0; i < n_lab; i++) {
			if (cg_label_ref(g, stmt,
			    stmt->kids[nops + n_clo + i]->text) == 0) {
				return;
			}
		}
	}
	asm_implicit(stmt->text, iuse, &n_use, idef, &n_def);
	alloc_ops(g, ops, nops, n_out, clo, n_clo_n, iuse, n_use, idef,
	    n_def, stmt);
	if (g->fail) {
		return;
	}
	for (i = 0; i < 5; i++) {
		int hit = in_list(clo, n_clo_n, CALLEE_SAVED[i])
		    || in_list(idef, n_def, CALLEE_SAVED[i]);

		for (k = 0; !hit && k < nops; k++) {
			if (ops[k].reg != 0
			    && strcmp(ops[k].reg, CALLEE_SAVED[i]) == 0) {
				hit = 1;
			}
		}
		if (hit) {
			T[n_T++] = CALLEE_SAVED[i];
		}
	}
	/* (1) output/computed addresses */
	for (i = 0; i < nops; i++) {
		if ((ops[i].form == 1 && ops[i].mem == 0)
		    || (i < n_out && ops[i].form == 0 && ops[i].mem == 0)) {
			long off = cg_slot_long(g, stmt);

			ops[i].aslot = off;
			addr_emit(g, &ops[i], stmt, i >= n_out);
			cg_e(g, asm_fmt(g, "movq %%rax, %ld(%%rbp)", off));
		}
	}
	/* (2) input evaluation */
	for (i = 0; i < nops; i++) {
		if (ops[i].form != 0) {
			continue;
		}
		if (i < n_out && !ops[i].ci.readwrite) {
			continue;
		}
		eval_in(g, &ops[i], stmt);
	}
	/* (3) T save — era fn.asm_t: ONE save slot per callee-saved
	 * register for the whole function, reused across asms. */
	for (i = 0; i < n_T; i++) {
		int j, hit = -1;

		for (j = 0; j < g->n_asm_t; j++) {
			if (strcmp(g->asm_t_reg[j], T[i]) == 0) {
				hit = j;
				break;
			}
		}
		if (hit < 0) {
			if (g->n_asm_t < 6) {
				g->asm_t_reg[g->n_asm_t] = T[i];
				g->asm_t_off[g->n_asm_t] = cg_slot_long(g, stmt);
				hit = g->n_asm_t++;
			} else {
				hit = -2; /* unreachable: 5 callee-saved regs */
			}
		}
		tslot[i] = asm_fmt(g, "%ld(%%rbp)",
		    hit >= 0 ? g->asm_t_off[hit] : cg_slot_long(g, stmt));
		cg_e(g, asm_fmt(g, "movq %%%s, %s", T[i], tslot[i]));
	}
	/* (4) placement */
	for (i = 0; i < nops; i++) {
		if (ops[i].form == 0 && ops[i].vslot != 0
		    && (i >= n_out || ops[i].ci.readwrite)) {
			long w = op_width(g, &ops[i], stmt);

			cg_e(g, asm_fmt(g, "%s %s, %s", movop(w), ops[i].vslot,
			    asm_reg_name(g, ops[i].reg, w, 0, stmt)));
		}
		if (ops[i].aslot != -1 && ops[i].form == 1) {
			cg_e(g, asm_fmt(g, "movq %ld(%%rbp), %%%s",
			    ops[i].aslot, ops[i].reg));
			if (ops[i].vslot != 0 && strcmp(ops[i].reg, "rax") != 0) {
				cg_e(g, asm_fmt(g, "movq %s, %%rax",
				    ops[i].vslot));
			}
		}
	}
	/* (4b) T11-pre16 §3.10 bind-last: SCRATCH binds materialize
	 * from their shadow slot LAST (bind-last order); STABLE
	 * binds need no move. */
	for (i = 0; i < nops; i++) {
		if (ops[i].form == 4 && !ops[i].bind_stable
		    && ops[i].shadow != -1
		    && (i >= n_out || ops[i].ci.readwrite)) {
			long w = op_width(g, &ops[i], stmt);

			cg_e(g, asm_fmt(g, "%s %ld(%%rbp), %s", movop(w),
			    ops[i].shadow,
			    asm_reg_name(g, ops[i].reg, w, 0, stmt)));
		}
	}
	/* (5) template */
	sub = asm_subst(g, stmt->text, ops, nops, stmt);
	if (sub == 0) {
		return;
	}
	{
		const char *p = sub;

		while (*p != '\0') {
			const char *eol = strchr(p, '\n');
			size_t ll = eol != 0 ? (size_t)(eol - p) : strlen(p);

			if (ll > 0) {
				cg_e(g, asm_fmt(g, "%.*s", (int)ll, p));
			}
			if (eol == 0) {
				break;
			}
			p = eol + 1;
		}
	}
	/* (6cc) flag outputs first */
	for (i = 0; i < n_out; i++) {
		if (ops[i].ci.cls == 'c') {
			long w = op_width(g, &ops[i], stmt);
			const char *r1 = asm_reg_name(g, ops[i].reg, 1, 0, stmt);

			cg_e(g, asm_fmt(g, "set%s %s", ops[i].ci.cc, r1));
			if (w > 1) {
				cg_e(g, asm_fmt(g, "movzbl %s, %s", r1,
				    asm_reg_name(g, ops[i].reg, 4, 0, stmt)));
			}
		}
	}
	/* (6) write-back pass A: save every output colour */
	{
		AsmOp *pend[16];
		const char *pend_t[16];
		int n_pend = 0;

		for (i = 0; i < n_out; i++) {
			if (ops[i].form == 4) {
				/* T11-pre16 §3.10(d): STABLE + global
				 * binds skip write-back; scratch local
				 * binds store C-width into the shadow. */
				if (!ops[i].bind_stable && ops[i].shadow != -1) {
					long w = op_width(g, &ops[i], stmt);

					cg_e(g, asm_fmt(g, "%s %s, %ld(%%rbp)",
					    movop(w),
					    asm_reg_name(g, ops[i].reg, w,
						0, stmt),
					    ops[i].shadow));
				}
				continue;
			}
			if (ops[i].form != 0) {
				continue;
			}
			{
				const char *t = cg_t(g);
				long w = op_width(g, &ops[i], stmt);

				cg_e(g, asm_fmt(g, "%s %s, %s", movop(w),
				    asm_reg_name(g, ops[i].reg, w, 0, stmt),
				    t));
				pend[n_pend] = &ops[i];
				pend_t[n_pend] = t;
				n_pend++;
			}
		}
		{
			/* era _asm_scratch: live = output colours whose
			 * value is not yet saved; the current op's own
			 * colour is dead once its value is in pend_t. */
			const char *live[32];
			int n_live = 0;

			for (int q = 0; q < n_out && q < 32; q++) {
				if (ops[q].reg != 0) {
					live[n_live++] = ops[q].reg;
				}
			}
			for (i = 0; i < n_pend; i++) {
			AsmOp *o = pend[i];
			const BlccTy *ty = cg_expr_ty(g, o->node->kids[0]);
			int li;

			if (o->reg != 0) {
				for (li = 0; li < n_live; li++) {
					if (strcmp(live[li], o->reg) == 0) {
						live[li] = live[--n_live];
						break;
					}
				}
			}
			if (ty != 0) {
				cg_load(g, ty, pend_t[i], o->node);
			}
			if (o->mem != 0) {
				cg_expr_store(g, ty, o->mem, "%rax", o->node);
			} else if (o->aslot != -1) {
				static const char *const SCRATCH[] = {
					"rdx", "rcx", "rsi", "rdi",
					"r8", "r9", "r10", "r11"
				};
				const char *sc = 0;

				for (k = 0; k < 8 && sc == 0; k++) {
					int used = 0;

					for (li = 0; li < n_live; li++) {
						if (strcmp(live[li],
						    SCRATCH[k]) == 0) {
							used = 1;
						}
					}
					if (!used) {
						sc = SCRATCH[k];
					}
				}
				cg_e(g, asm_fmt(g, "movq %ld(%%rbp), %%%s",
				    o->aslot, sc));
				cg_expr_store(g, ty, asm_fmt(g, "(%%%s)", sc),
				    "%rax", o->node);
			} else {
				asm_err(g, o->node, "asm",
				    "output operand has no store target");
				return;
			}
			cg_unt(g, 1);
		}
		} /* live */
	}
	/* (7) T restore */
	for (i = 0; i < n_T; i++) {
		cg_e(g, asm_fmt(g, "movq %s, %%%s", tslot[i], T[i]));
	}
	/* (8) L9 belt: restore the CURRENT FUNCTION'S section
	 * (oracle asmgen.py: fn.section) — a hardcoded .text strands
	 * the tail of a section-attributed function into .text. */
	{
		const char *fsec = g->fd != 0 ? cg_attr_section(g->fd) : 0;

		cg_e(g, fsec != 0 ? asm_fmt(g, ".section %s", fsec) : ".text");
	}
	cg_e(g, ".align 16");
}
