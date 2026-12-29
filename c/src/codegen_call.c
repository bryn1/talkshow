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
 * reason: one staging block (era _stage_call) + indirect resolver +
 * dispatch must stay together — splitting the ladder from its tail
 * would duplicate the slot-base law (T11-pre5, MC 13792).
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);

/* ---- era _stage_call (expr_emitter.py 956-1234) --------------------- */

#define CG_MAXARGS 24

int cg_call_builtin(BlccCodegen *g, BlccNode *call, const char *name);

/* The ONE staging block (era _stage_call): args -> temps -> GP ladder
 * / push block, for named, undeclared-builtin and indirect calls. */
static void stage_call(BlccCodegen *g, BlccNode *call, BlccNode *ret_node,
    BlccNode **params, long np, int variadic, const char *call_arm,
    BlccNode *target, const char *ename)
{
	static const char *rg[6] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8",
		"%r9" };
	const BlccTy *ret, *dret;
	long nargs, i, slot_base, sret_sz = 0, sret_off = 0;
	int hidden;
	char *tgt_slot = 0;
	const char *tgt_reg = 0;
	char *slots[CG_MAXARGS + 2];           /* staged temp texts */
	long slotoff[CG_MAXARGS + 2];          /* their 8*temp_top offsets */
	long aw[CG_MAXARGS + 2];               /* GP words per ARG */
	int memst[CG_MAXARGS + 2];             /* MEMORY-class arg spans */
	long wn = 0;
	int nslots = 0;
	int plan[CG_MAXARGS + 2];              /* per slot: GP idx or -1 */
	long nreg = 0, gp = 0, k = 0, pad;
	int stacked = 0;

	nargs = call->n_kids - 1;
	if (!variadic && nargs != np) {
		cg_err(g, call, "sema", ename,
		    cg_fmt(g->c, "call to '%s' has %ld argument(s), the "
		        "declaration takes %ld (\xc2\xa7" "4)",
		        ename, nargs, np));
		return;
	}
	if (variadic && nargs < np) {
		cg_err(g, call, "sema", ename,
		    cg_fmt(g->c, "call to variadic '%s' passes %ld argument(s); "
		        "the declaration names %ld (\xc2\xa7" "2.14)",
		        ename, nargs, np));
		return;
	}
	for (i = np; i < nargs; i++) {
		int known;
		const BlccTy *sd = cg_scalar_ty(g, call->kids[1 + i], &known);

		if (known && sd != 0) {
			const BlccTy *dd = cg_decay(g, sd);

			if (cg_ty_is_fp(dd)) {
				cg_err(g, call, "sema", "float",
				    cg_fmt(g->c, "float/double variadic extra "
				        "argument at '%s' is not in the subset "
				        "(\xc2\xa7" "2.14)", ename));
				return;
			}
			if (dd->kind == BLCC_TY_STRUCT) {
				cg_err(g, call, "sema", "struct",
				    cg_fmt(g->c, "struct/union variadic extra "
				        "argument at '%s' breaks the "
				        "8-byte-slot model (\xc2\xa7" "2.14)",
				        ename));
				return;
			}
		}
	}
	ret = ret_node != 0 ? cg_conv_ty(g, ret_node) : 0;
	dret = ret != 0 ? cg_decay(g, ret) : 0;
	if (dret != 0 && dret->kind == BLCC_TY_STRUCT) {
		if (cg_struct_has_fp(g, dret)) {
			cg_err(g, call, "sema", ename,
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
	if (target != 0) {
		/* TARGET LAW: callee evaluated FIRST into a pool temp. */
		cg_expr(g, target);
		if (g->fail) {
			return;
		}
		tgt_slot = (char *)cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", tgt_slot));
		tgt_reg = call_arm + 1; /* "*%rax" -> "%rax" */
	}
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
		int named = params != 0 && i < np, known;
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
			pty = cg_conv_ty(g, params[i]->kids[0]);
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
		if (tgt_slot != 0) {
			cg_e(g, cg_fmt(g->c, "movq %ld(%%rsp), %s",
			    8 * slot_base + pad + 8 * k, tgt_reg));
		}
		if (variadic) {
			cg_e(g, "xorl %eax, %eax");
		}
		cg_e(g, cg_fmt(g->c, "call %s", call_arm));
		cg_e(g, cg_fmt(g->c, "addq $%ld, %%rsp", pad + 8 * k));
		cg_unt(g, nslots + (tgt_slot != 0 ? 1 : 0));
	} else {
		for (i = 0; i < nslots; i++) {
			cg_e(g, cg_fmt(g->c, "movq %s, %s", slots[i],
			    rg[plan[i]]));
		}
		cg_unt(g, nslots);
		if (variadic) {
			cg_e(g, "xorl %eax, %eax");
		}
		if (tgt_slot != 0) {
			cg_e(g, cg_fmt(g->c, "movq %s, %s", tgt_slot, tgt_reg));
			cg_unt(g, 1);
		}
		cg_e(g, cg_fmt(g->c, "call %s", call_arm));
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

/* ---- indirect call (era _ex_call_ind, expr_emitter.py 1235-1330) ------ */

/* Unwrap QUALIFIED; if PTR, unwrap its pointee too. Answers FUNC_TYPE. */
static BlccNode *unwrap_func(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		ty = ty->kids[0];
	}
	if (ty != 0 && ty->kind == BLCC_AST_PTR_TYPE) {
		ty = ty->kids[0];
		while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
			ty = ty->kids[0];
		}
	}
	return ty != 0 && ty->kind == BLCC_AST_FUNC_TYPE ? ty : 0;
}

/* The AST type node of an expression, for the callable doors the
 * BlccTy view cannot carry (FUNC params ride the AST node only). */
static BlccNode *expr_type_node(BlccCodegen *g, BlccNode *n)
{
	int gi;

	switch (n->kind) {
	case BLCC_AST_CAST:
		return n->n_kids > 0 ? n->kids[0] : 0;
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);

		if (l != 0 && l->aty != 0) {
			return (BlccNode *)l->aty;
		}
		gi = df_gl_find(g, n->text);
		if (gi >= 0 && g->gl_node[gi]->n_kids > 0) {
			return g->gl_node[gi]->kids[0];
		}
		return 0;
	}
	case BLCC_AST_UNARY: {
		BlccNode *in;

		if (strcmp(n->text, "*") == 0 && n->n_kids > 0) {
			in = expr_type_node(g, n->kids[0]);
			while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
				in = in->kids[0];
			}
			return in != 0 && in->kind == BLCC_AST_PTR_TYPE
			    ? in->kids[0] : 0;
		}
		return n->n_kids > 0 ? expr_type_node(g, n->kids[0]) : 0;
	}
	case BLCC_AST_INDEX: {
		BlccNode *in;

		if (n->n_kids == 0) {
			return 0;
		}
		in = expr_type_node(g, n->kids[0]);
		while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
			in = in->kids[0];
		}
		if (in != 0 && in->kind == BLCC_AST_ARRAY_TYPE) {
			return in->kids[0];
		}
		if (in != 0 && in->kind == BLCC_AST_PTR_TYPE) {
			return in->kids[0];
		}
		return 0;
	}
	case BLCC_AST_SELECT: {
		const BlccTy *bt = cg_expr_ty(g, n->kids[0]);
		BlccSD *sd;
		int i;

		while (bt != 0 && (bt->kind == BLCC_TY_QUAL
		    || bt->kind == BLCC_TY_PTR)) {
			bt = bt->inner;
		}
		if (bt == 0 || bt->kind != BLCC_TY_STRUCT) {
			return 0;
		}
		sd = cg_sd_find(g, bt->tag);
		if (sd == 0 || sd->node == 0) {
			return 0;
		}
		for (i = 0; i < sd->n; i++) {
			if (sd->ms[i].name != 0
			    && strcmp(sd->ms[i].name, n->text) == 0) {
				return sd->node->kids[i]->kids[0];
			}
		}
		return 0;
	}
	case BLCC_AST_COND:
		return n->n_kids >= 2 ? expr_type_node(g, n->kids[1]) : 0;
	case BLCC_AST_COMMA:
		return n->n_kids > 1 ? expr_type_node(g, n->kids[1]) : 0;
	default:
		return 0;
	}
}

static BlccNode *func_type_of(BlccCodegen *g, BlccNode *n)
{
	BlccNode *ty = expr_type_node(g, n);

	return ty != 0 ? unwrap_func(ty) : 0;
}

static void cg_call_indirect(BlccCodegen *g, BlccNode *call, BlccNode *callee)
{
	BlccNode *ft = func_type_of(g, callee);
	BlccNode *ce = callee;
	int variadic;
	long np;

	if (ft == 0) {
		cg_ice(g, "indirect call (T7)");
		return;
	}
	/* (*fp)(x) IS fp(x): strip * arms whose type is a bare FuncType. */
	while (ce->kind == BLCC_AST_UNARY && strcmp(ce->text, "*") == 0
	    && ce->n_kids > 0) {
		BlccNode *in = expr_type_node(g, ce->kids[0]);

		while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
			in = in->kids[0];
		}
		if (in == 0 || in->kind != BLCC_AST_FUNC_TYPE) {
			break;
		}
		ce = ce->kids[0];
	}
	variadic = (int)(ft->imm & 1);
	np = ft->n_kids - 1;
	stage_call(g, call, ft->kids[0], &ft->kids[1], np, variadic,
	    variadic ? "*%r10" : "*%rax", ce, "function pointer");
}

/* ---- cg_call: named / undeclared-builtin / indirect dispatch --------- */

static const struct { const char *name; long arity; const char *sym; }
BUILTIN_CALLS[] = {
	{ "_sys_write", 3, "_sys_write" },
	{ "_sys_exit", 1, "_sys_exit" },
	{ "_sys_open", 2, "_sys_open" },
	{ "_sys_read", 3, "_sys_read" },
	{ "strlen", 1, "strlen" },
	{ "strcmp", 2, "strcmp" },
	{ "__builtin_strcmp", 2, "strcmp" },
};

void cg_call(BlccCodegen *g, BlccNode *call)
{
	BlccNode *callee = call->kids[0];
	BlccNode *fd;
	int ik, variadic;
	long np;
	size_t i;

	if (callee->kind != BLCC_AST_IDENT) {
		cg_call_indirect(g, call, callee);
		return;
	}
	fd = cg_sig_get(g, callee->text);
	if (fd == 0) {
		if (cg_call_builtin(g, call, callee->text)) {
			return;
		}
		for (i = 0; i < sizeof(BUILTIN_CALLS) / sizeof(BUILTIN_CALLS[0]);
		    i++) {
			if (strcmp(callee->text, BUILTIN_CALLS[i].name) == 0) {
				stage_call(g, call, 0, 0, BUILTIN_CALLS[i].arity,
				    0, BUILTIN_CALLS[i].sym, 0, callee->text);
				return;
			}
		}
		if (strncmp(callee->text, "__builtin", 9) != 0) {
			/* §2 R1: fn-ptr VARIABLE */
			cg_call_indirect(g, call, callee);
			return;
		}
		cg_ice(g, "call target (T7)");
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
	variadic = (int)((fd->imm >> 1) & 1);
	np = (fd->imm & (1L << 4)) ? fd->n_kids - 2 : fd->n_kids - 1;
	stage_call(g, call, fd->kids[0], &fd->kids[1], np, variadic,
	    callee->text, 0, callee->text);
}
