/*
 * c/src/codegen_call.c — the VALUE face + the staged CALL of the
 * CODEGEN-TEXT row (DESIGN-v2 §3; MC 13792 phase 2 / card 13857, T6b).
 * Ports the scalar/integer-struct slice of expr_emitter.py: _CONV
 * (§2.2 re-intern), _load/_imm content laws, the _ex_ident local load,
 * _emit_addr, _truth, _fp_guard (§1 row 14), and _stage_call (956-1234:
 * temps into the frame, the hidden W-M pointer, the ONE GP ladder with
 * the W-L no-split boundary, the push block with the W-X pad parity,
 * the §2.14 variadic %al=0). The general expression emitter (binops,
 * indirect targets, splices, builtins) rides T7 — CENSUS:
 * .tmp/T6b-evidence.md. §4.9: no libc includes; arena strings.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* ---- era _stage_call (expr_emitter.py 956-1234) --------------------- */

#define CG_MAXARGS 24

void cg_call(BlccCodegen *g, BlccNode *call)
{
	static const char *rg[6] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8",
		"%r9" };
	BlccNode *callee = call->kids[0];
	BlccNode *fd;
	const BlccTy *ret, *dret;
	long np, nargs, i, slot_base, sret_sz = 0, sret_off = 0;
	int variadic, ik, hidden;
	char *slots[CG_MAXARGS + 2];           /* staged temp texts */
	long slotoff[CG_MAXARGS + 2];          /* their 8*temp_top offsets */
	long aw[CG_MAXARGS + 2];               /* GP words per ARG */
	int memst[CG_MAXARGS + 2];             /* MEMORY-class arg spans */
	long wn = 0;
	int nslots = 0;
	int plan[CG_MAXARGS + 2];              /* per slot: GP idx or -1 */
	long nreg = 0, gp = 0, k = 0, pad;
	int stacked = 0;

	if (callee->kind != BLCC_AST_IDENT) {
		cg_ice(g, "indirect call (T7)");
		return;
	}
	fd = cg_sig_get(g, callee->text);
	if (fd == 0) {
		/* T11-pre: builtin hint families (era _ex_call). */
		if (strcmp(callee->text, "__builtin_unreachable") == 0) {
			cg_imm(g, 0);
			return;
		}
		cg_ice(g, "call target (T7)"); /* builtin families: T7 */
		return;
	}
	ik = (int)((fd->imm >> 2) & 3);
	if (ik == 2 && cg_inl_splice(g, call, fd)) {
		return;
	}
	if (ik == 2 && cg_inl_splicable(g, fd) && !active_in_splice(g, fd)) {
		cg_ice(g, "inline splice (T7)");
		return;
	}
	/* ik == 2 but non-splicable: the TU emits a standalone copy
	 * (codegen_tu ik==2 leg) — the call takes the normal path. */
	/* ik 1 (inline) / 3 (extern-inline, gnu89): the TU emits the
	 * definition (ik 1) or compiles-and-drops it (ik 3, era
	 * _emit_func) — the call takes the normal path below. */
	variadic = (int)((fd->imm >> 1) & 1);
	np = (fd->imm & (1L << 4)) ? fd->n_kids - 2 : fd->n_kids - 1;
	nargs = call->n_kids - 1;
	if (!variadic && nargs != np) {
		cg_err(g, call, "sema", callee->text,
		    cg_fmt(g->c, "call to '%s' has %ld argument(s), the "
		        "declaration takes %ld (\xc2\xa7" "4)",
		        callee->text, nargs, np));
		return;
	}
	if (variadic && nargs < np) {
		cg_err(g, call, "sema", callee->text,
		    cg_fmt(g->c, "call to variadic '%s' passes %ld argument(s); "
		        "the declaration names %ld (\xc2\xa7" "2.14)",
		        callee->text, nargs, np));
		return;
	}
	for (i = np; i < nargs; i++) {
		/* §2.14 variadic extras must be scalar: era LOUD twins
		 * (the §1-row-14 storage law, the 8-byte-slot model) */
		int known;
		const BlccTy *sd = cg_scalar_ty(g, call->kids[1 + i], &known);

		if (known && sd != 0) {
			const BlccTy *dd = cg_decay(g, sd);

			if (cg_ty_is_fp(dd)) {
				cg_err(g, call, "sema", "float",
				    cg_fmt(g->c, "float/double variadic extra "
				        "argument at '%s' is not in the subset "
				        "(\xc2\xa7" "2.14)", callee->text));
				return;
			}
			if (dd->kind == BLCC_TY_STRUCT) {
				cg_err(g, call, "sema", "struct",
				    cg_fmt(g->c, "struct/union variadic extra "
				        "argument at '%s' breaks the "
				        "8-byte-slot model (\xc2\xa7" "2.14)",
				        callee->text));
				return;
			}
		}
	}
	ret = cg_conv_ty(g, fd->kids[0]);
	dret = cg_decay(g, ret);
	if (dret->kind == BLCC_TY_STRUCT) {
		if (cg_struct_has_fp(g, dret)) {
			cg_err(g, call, "sema", callee->text,
			    "an SSE-class 'struct' returned by value "
			    "(float/double member) is not in the GP-only "
			    "subset (\xc2\xa7" "1 row 14)");
			return;
		}
		sret_sz = cg_size(g, dret, call);
		if (g->fail) {
			return;
		}
		sret_off = cg_slot(g, ret, call); /* era _sret_pre */
	}
	if (nargs > CG_MAXARGS) {
		cg_ice(g, "many args (T7)");
		return;
	}
	hidden = sret_sz > 16 ? 1 : 0;
	slot_base = g->temp_top; /* era: THIS call's temps start above */
	if (hidden) {
		/* the W-M hidden pointer: FIRST temp, consumes %rdi, the
		 * ladder shifts and the pad law counts it */
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax", sret_off));
		slots[nslots] = (char *)cg_t(g);
		slotoff[nslots] = 8 * g->temp_top;
		nslots++;
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", slots[nslots - 1]));
		aw[wn] = 1;
		memst[wn++] = 0;
	}
	for (i = 0; i < nargs; i++) {
		BlccNode *a = call->kids[1 + i];
		const BlccTy *aty = 0;      /* the ARG's own (raw) type */
		const BlccTy *pty = 0;      /* the PARAM type when named */
		int named = i < np, known;
		int aw_i = 1, mem_i = 0;

		aty = cg_scalar_ty(g, a, &known);
		if (aty != 0 && blcc_ty_is_i128(cg_decay(g, aty))) {
			cg_err(g, a, "sema", "as a call argument",
			    "a 128-bit value passed as a call argument is not "
			    "in the subset (\xc2\xa7" "6 \xe2\x80\x94 System V "
			    "GPR-PAIR passing; LOUD-DIV twin leg, corpus "
			    "volume 0)");
			return;
		}
		if (named) {
			pty = cg_conv_ty(g, fd->kids[1 + i]->kids[0]);
			cg_fp_guard(g, aty, pty, a, cg_what(a));
			if (g->fail) {
				return;
			}
		}
		{
			const BlccTy *dd = named ? pty : aty;

			if (dd != 0) {
				dd = cg_decay(g, dd);
			}
			while (dd != 0 && dd->kind == BLCC_TY_QUAL) {
				dd = dd->inner; /* W-X door unwrap (l21) */
			}
			if (dd != 0 && dd->kind == BLCC_TY_STRUCT) {
				long asz = cg_size(g, dd, a);

				if (!named || cg_struct_has_fp(g, dd)) {
					cg_err(g, a, "sema", "call",
					    "'struct' passed by value is "
					    "'struct assignment' "
					    "(\xc2\xa7" "5) \xe2\x80\x94 pass a "
					    "pointer");
					return;
				}
				if (g->fail) {
					return;
				}
				cg_addr(g, a);
				if (g->fail) {
					return;
				}
				if (asz > 16) {
					/* the W-X MEMORY law: every word
					 * stacks, the ladder never touches
					 * them; tail bytes byte-exact */
					long al = blcc_ty_align(&g->tm, dd,
					    dd);
					long full = asz / 8, tailb = asz % 8;
					long wq, bb;

					if (al > 8) {
						cg_err(g, a, "sema", "call",
						    "'struct' passed by value "
						    "needs 16-byte stack "
						    "alignment \xe2\x80\x94 "
						    "not modelled (W-X "
						    "KEEP-law)");
						return;
					}
					aw_i = (int)(full + (tailb != 0 ? 1 : 0));
					mem_i = 1;
					for (wq = 0; wq < aw_i; wq++) {
						slots[nslots] = (char *)cg_t(g);
						slotoff[nslots] = 8 * g->temp_top;
						nslots++;
						if (wq < full) {
							cg_e(g, cg_fmt(g->c,
							    "movq %ld(%%rax), "
							    "%%rcx", 8 * wq));
							cg_e(g, cg_fmt(g->c,
							    "movq %%rcx, %s",
							    slots[nslots - 1]));
						} else {
							cg_e(g, cg_fmt(g->c,
							    "movq $0, %s",
							    slots[nslots - 1]));
							for (bb = 0; bb < tailb;
							    bb++) {
								cg_e(g, cg_fmt(g->c,
								    "movzbq "
								    "%ld(%%rax), "
								    "%%rcx",
								    full * 8 + bb));
								cg_e(g, cg_fmt(g->c,
								    "movb %%cl, "
								    "%ld(%%rsp)",
								    slotoff[nslots
								        - 1] + bb));
							}
						}
					}
					aw[wn] = aw_i;
					memst[wn++] = mem_i;
					continue;
				}
				/* INTEGER-class ≤16: the W-M pair arm (low
				 * word staged FIRST; one GP for ≤8) */
				slots[nslots] = (char *)cg_t(g);
				slotoff[nslots] = 8 * g->temp_top;
				nslots++;
				cg_e(g, "movq (%rax), %rcx");
				cg_e(g, cg_fmt(g->c, "movq %%rcx, %s",
				    slots[nslots - 1]));
				if (asz > 8) {
					slots[nslots] = (char *)cg_t(g);
					slotoff[nslots] = 8 * g->temp_top;
					nslots++;
					cg_e(g, "movq 8(%rax), %rcx");
					cg_e(g, cg_fmt(g->c, "movq %%rcx, %s",
					    slots[nslots - 1]));
					aw[wn] = 2;
				} else {
					aw[wn] = 1;
				}
				memst[wn++] = 0;
				continue;
			}
		}
		cg_val(g, a);
		if (g->fail) {
			return;
		}
		if (named) {
			cg_conv(g, pty, a);
			if (g->fail) {
				return;
			}
		}
		slots[nslots] = (char *)cg_t(g);
		slotoff[nslots] = 8 * g->temp_top;
		nslots++;
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", slots[nslots - 1]));
		aw[wn] = 1;
		memst[wn++] = 0;
	}
	/* THE NO-SPLIT BOUNDARY (era gp_plan): the first arg that does
	 * not fit wholly stacks — and it plus EVERY later arg; MEMORY
	 * args never ride GP and never flip the boundary. */
	for (i = 0; i < wn; i++) {
		long j;

		if (memst[i]) {
			for (j = 0; j < aw[i]; j++) {
				plan[nreg + j] = -1;
			}
			nreg += aw[i];
			continue;
		}
		if (stacked || nreg + aw[i] > 6) {
			stacked = 1;
			for (j = 0; j < aw[i]; j++) {
				plan[nreg + j] = -1;
			}
			nreg += aw[i];
			continue;
		}
		for (j = 0; j < aw[i]; j++) {
			plan[nreg + j] = (int)gp++;
		}
		nreg += aw[i];
	}
	for (i = 0; i < nslots; i++) {
		if (plan[i] < 0) {
			k++;
		}
	}
	if (nslots > 6 || k > 0) {
		long m;

		pad = (k & 1) ? 8 : 16;
		for (i = 0; i < nslots; i++) {
			if (plan[i] >= 0) {
				cg_e(g, cg_fmt(g->c, "movq %s, %s", slots[i],
				    rg[plan[i]]));
			}
		}
		cg_e(g, cg_fmt(g->c, "subq $%ld, %%rsp", pad));
		for (m = 0; m < k; m++) {
			/* REVERSE push order (era W-L: arg 7 ends LOWEST,
			 * right at the return address); the stacked-slot
			 * source addresses ride the +pad shift, and each
			 * push moves the frame down 8 more. */
			long want = k - 1 - m, idx = -1, t, seen = 0;

			for (t = 0; t < nslots; t++) {
				if (plan[t] < 0) {
					if (seen == want) {
						idx = t;
						break;
					}
					seen++;
				}
			}
			cg_e(g, cg_fmt(g->c, "pushq %ld(%%rsp)",
			    8 * (slot_base + idx + 1) + pad + 8 * m));
		}
		if (variadic) {
			cg_e(g, "xorl %eax, %eax");
		}
		cg_e(g, cg_fmt(g->c, "call %s", callee->text));
		cg_e(g, cg_fmt(g->c, "addq $%ld, %%rsp", pad + 8 * k));
		cg_unt(g, nslots);
	} else {
		for (i = 0; i < nslots; i++) {
			cg_e(g, cg_fmt(g->c, "movq %s, %s", slots[i],
			    rg[plan[i]]));
		}
		cg_unt(g, nslots);
		if (variadic) {
			cg_e(g, "xorl %eax, %eax");
		}
		cg_e(g, cg_fmt(g->c, "call %s", callee->text));
	}
	if (sret_sz != 0) {
		/* era _sret_post: the spill-to-slot carry, the expression
		 * answers with the result ADDRESS */
		if (sret_sz <= 16) {
			cg_e(g, cg_fmt(g->c, "movq %%rax, %ld(%%rbp)",
			    sret_off));
			if (sret_sz > 8) {
				cg_e(g, cg_fmt(g->c, "movq %%rdx, %ld(%%rbp)",
				    sret_off + 8));
			}
		}
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax", sret_off));
	}
}
