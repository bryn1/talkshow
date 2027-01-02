/*
 * c/src/codegen_prologue.c — the prologue/epilogue emitter (era
 * _emit_func + frame law, T6a split, card 13844): the ONE GP ladder
 * with the W-L stack read-back, the §2.7 variadic save area, the W-M
 * hidden pointer, the §4.9 T3g i128 bump, the epilogue mint order, and
 * the head/frame laws (referenced-highwater, the temp area, the six
 * variadic spills). CENSUS: .tmp/T6a-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern size_t strlen(const char *s);
extern void sh_write(long fd, const void *buf, long n);
extern void sh_exit(long code);

/* ---- the prologue emitter (era _emit_func; the census row names the
 * line ranges) ------------------------------------------------------- */

void cg_emit_prologue(BlccCodegen *g); /* internal face (codegen_stmt
	* never calls it; declared here for the whole-file view) */

void cg_emit_prologue(BlccCodegen *g)
{
	static const char *rg[6] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8",
		"%r9" };
	BlccNode *fd = g->fd;
	BlccCtx *c = g->c;
	const BlccTy *ret, *dret;
	long gp, ss = 0, stacked = 0;
	int i, np;

	g->n_body = 0;
	g->disc = 0;
	g->disc_parent = 0;
	g->n_loc = 0;
	g->n_st = 0;               /* era fn.statics is per-function */
	g->frame = 0;
	g->n_asm_t = 0;
	g->temp_high = 0;
	g->n_loops = 0;
	g->hidden = 0;
	g->sret = 0;
	g->sret_sz = 0;
	ret = cg_conv_ty(g, fd->kids[0]);
	dret = cg_decay(g, ret);
	/* era 1232-1249: the size-class gates fire BEFORE any label is
	 * minted (a LOUD compile consumed no counter). */
	if (dret->kind == BLCC_TY_STRUCT && cg_struct_has_fp(g, dret)) {
		cg_err(g, fd, "asm", fd->text,
		    "an SSE-class 'struct' returned by value (float/double "
		    "member) is not in the GP-only subset (\xc2\xa7" "1 row 14)");
		return;
	}
	if (blcc_ty_is_i128(dret)) {
		cg_err(g, fd, "asm", fd->text,
		    "a 128-bit value returned by value is not in the subset "
		    "(\xc2\xa7" "6 \xe2\x80\x94 GPR-PAIR return; LOUD-DIV twin)");
		return;
	}
	np = (fd->imm & (1L << 4)) ? (int)fd->n_kids - 2 : (int)fd->n_kids - 1;
	for (i = 0; i < np; i++) {
		const BlccTy *pt = cg_decay(g,
		    cg_conv_ty(g, fd->kids[1 + i]->kids[0]));

		if (blcc_ty_is_i128(pt)) {
			cg_err(g, fd, "asm", fd->text,
			    "a 128-bit value passed as a parameter is not in "
			    "the subset (\xc2\xa7" "6 \xe2\x80\x94 GPR-PAIR passing)");
			return;
		}
	}
	g->ret_ty = ret;
	/* era 1184/1204: the label-reference view and the label pre-pass
	 * run BEFORE the epilogue mint (1250) — a dup-label LOUD
	 * consumes no counter and no epilogue. */
	g->temp_top = 0;
	g->n_fr = 0;
	g->n_lm = 0;
	g->n_ld = 0;
	g->n_se = 0;
	g->se_skip = 0;
	g->n_ldp = 0;
	g->n_cl = 0;
	g->fold_refused = 0;
	if (g->ldef_sc == 0) {
		g->ldef_sc = blcc_arena_alloc(&c->arena,
		    sizeof(BlccNode *) * 256);
		g->ldef_nm = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 256);
		g->ldef_k = blcc_arena_alloc(&c->arena, sizeof(long) * 256);
		g->ldef_asm = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 256);
		g->ldp_name = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 256);
		g->ldp_depth = blcc_arena_alloc(&c->arena,
		    sizeof(long) * 256);
		g->cl_node = blcc_arena_alloc(&c->arena,
		    sizeof(BlccNode *) * 512);
		g->cl_lbl = blcc_arena_alloc(&c->arena, sizeof(char *) * 512);
		g->mk = blcc_arena_alloc(&c->arena,
		    sizeof(BlccNode *) * 512);
		g->fr_name = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 64);
		g->fr_cnt = blcc_arena_alloc(&c->arena, sizeof(int) * 64);
		g->inl_from = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 32);
		g->inl_to = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 32);
		g->inl_active = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 32);
		g->inl_imm_name = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 32);
		g->inl_imm_val = blcc_arena_alloc(&c->arena,
		    sizeof(long) * 32);
		g->inl_lab_from = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 32);
		g->inl_lab_to = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * 32);
	}
	g->inl_n = 0;
	g->inl_active_n = 0;
	g->inl_imm_n = 0;
	g->inl_imm_lo = 0;
	g->inl_imm_hi = 0;
	g->inl_lab_n = 0;
	cg_fn_refs(g);
	cg_collect_labels(g);
	if (g->fail) {
		return;
	}
	g->epilogue = cg_label(g, cg_fmt(c, "ep_%s", fd->text));
	g->variadic = (int)((fd->imm >> 1) & 1);
	g->fn_named = np;
	g->var_save_on = 0;
	if (dret->kind == BLCC_TY_STRUCT) {
		g->sret = ret;
		g->sret_sz = cg_size(g, dret, fd);
		if (g->fail) {
			return;
		}
	}
	if (g->variadic) {
		/* 2.7: the register-save area rides the FIRST frame bump */
		g->frame += 48;
		g->var_save = -g->frame;
		g->var_save_on = 1;
	}
	if (g->sret != 0 && g->sret_sz > 16) {
		g->frame += 8;
		g->hidden = -g->frame;
		cg_e(g, cg_fmt(c, "movq %%rdi, %ld(%%rbp)", g->hidden));
	}
	gp = g->hidden != 0 ? 1 : 0;
	for (i = 0; i < np; i++) {
		BlccNode *wrap = fd->kids[1 + i];
		const BlccTy *ty = cg_conv_ty(g, wrap->kids[0]);
		const BlccTy *pty = cg_decay(g, ty);
		const BlccTy *bind_ty = ty;
		long wsz = 1, off, psz;

		/* Array parameters are stored decayed (a pointer value):
		 * bind the decayed type so IDENT loads by value, not
		 * leaqs the slot (era "param array already decayed"). */
		{
			const BlccTy *raw = ty;

			while (raw != 0 && raw->kind == BLCC_TY_QUAL) {
				raw = raw->inner;
			}
			if (raw != 0 && raw->kind == BLCC_TY_ARRAY) {
				bind_ty = pty;
			}
		}

		while (pty->kind == BLCC_TY_QUAL) {
			pty = pty->inner; /* era W-X: the door unwraps */
		}
		if (cg_ty_is_fp(pty)) {
			cg_err(g, fd, "asm", wrap->text != 0 ? wrap->text
			    : fd->text,
			    "'float'/'double' parameter is DEFERRED \xe2\x80\x94 "
			    "storage only (\xc2\xa7" "1 row 14; System V passes FP "
			    "in %xmm regs)");
			return;
		}
		if (pty->kind == BLCC_TY_STRUCT) {
			psz = cg_size(g, pty, wrap);
			if (g->fail) {
				return;
			}
			if (cg_struct_has_fp(g, pty)) {
				cg_err(g, fd, "asm", wrap->text != 0
				    ? wrap->text : fd->text,
				    "'struct' passed by value is 'struct "
				    "assignment' (\xc2\xa7" "5) \xe2\x80\x94 pass a pointer");
				return;
			}
			if (psz > 16) {
				long al = blcc_ty_align(&g->tm, pty, pty);
				long full, tailb, w;

				if (al > 8) {
					cg_err(g, fd, "asm", wrap->text != 0
					    ? wrap->text : fd->text,
					    "'struct' parameter needs 16-byte "
					    "stack alignment \xe2\x80\x94 not modelled "
					    "(W-X KEEP-law)");
					return;
				}
				off = cg_slot(g, ty, wrap);
				cg_loc_bind(g, wrap->text, off, bind_ty, wrap->kids[0]);
				full = psz / 8;
				tailb = psz % 8;
				for (w = 0; w < full; w++) {
					cg_e(g, cg_fmt(c, "movq %ld(%%rbp), "
					    "%%rax", 16 + 8 * (ss + w)));
					cg_e(g, cg_fmt(c, "movq %%rax, %ld("
					    "%%rbp)", off + 8 * w));
				}
				for (w = 0; w < tailb; w++) {
					cg_e(g, cg_fmt(c, "movzbq %ld(%%rbp), "
					    "%%rax", 16 + 8 * (ss + full) + w));
					cg_e(g, cg_fmt(c, "movb %%al, %ld("
					    "%%rbp)", off + full * 8 + w));
				}
				ss += full + (tailb != 0 ? 1 : 0);
				continue;
			}
			wsz = psz > 8 ? 2 : 1;
		}
		off = cg_slot(g, ty, wrap);
		cg_loc_bind(g, wrap->text, off, bind_ty, wrap->kids[0]);
		if (!stacked && gp + wsz <= 6) {
			cg_e(g, cg_fmt(c, "movq %s, %ld(%%rbp)", rg[gp], off));
			if (wsz == 2) {
				cg_e(g, cg_fmt(c, "movq %s, %ld(%%rbp)",
				    rg[gp + 1], off + 8));
			}
		} else {
			/* W-L no-split law: once stacked, everything stacks */
			stacked = 1;
			cg_e(g, cg_fmt(c, "movq %ld(%%rbp), %%rax", 16 + 8 * ss));
			cg_e(g, cg_fmt(c, "movq %%rax, %ld(%%rbp)", off));
			if (wsz == 2) {
				cg_e(g, cg_fmt(c, "movq %ld(%%rbp), %%rax",
				    16 + 8 * (ss + 1)));
				cg_e(g, cg_fmt(c, "movq %%rax, %ld(%%rbp)",
				    off + 8));
			}
			ss += wsz;
		}
		gp += wsz;
	}
	if (g->fail) {
		return;
	}
	cg_constloc_init(g, fd); /* T11-pre69: constprop map for the body */
	cg_stmt(g, fd->kids[fd->n_kids - 1]); /* the COMPOUND body */
	if (g->fail) {
		return;
	}
	cg_e(g, "movq $0, %rax");
	cg_line(g, cg_fmt(c, "%s:", g->epilogue));
	cg_e(g, "movq %rbp, %rsp");
	cg_e(g, "popq %rbp");
	cg_e(g, "ret");
}

/* the frame law + the head splice (era 1423-1472); appends head+body
 * into dst (the block lines). */
void cg_finish_func(BlccCodegen *g, char ***dst, int *dn, int *dcap)
{
	long ref = rbp_highwater(g->body, g->n_body);
	long ta, f1, f2, fr;
	BlccCtx *c = g->c;
	BlccNode *fd = g->fd;
	int i;

	if (g->var_save_on && -g->var_save > ref) {
		ref = -g->var_save;
	}
	ta = 8 * (g->temp_high + 1); /* expression temps: 8 on this slice */
	f1 = (g->frame + ta + 15) & ~15L;
	f2 = (ref + ta + 15) & ~15L;
	fr = f1 > f2 ? f1 : f2;
	if (!(fd->imm & 1)) {
		if (cg_attr_has(fd, "weak")) {
			cg_vec_add(c, dst, dn, dcap,
			    cg_fmt(c, "    .weak %s", fd->text));
		} else {
			cg_vec_add(c, dst, dn, dcap,
			    cg_fmt(c, "    .globl %s", fd->text));
		}
	}
	cg_vec_add(c, dst, dn, dcap, cg_fmt(c, "%s:", fd->text));
	cg_vec_add(c, dst, dn, dcap,
	    cg_fmt(c, "    .type %s,@function", fd->text));
	cg_vec_add(c, dst, dn, dcap, "    pushq %rbp");
	cg_vec_add(c, dst, dn, dcap, "    movq %rsp, %rbp");
	if (fr != 0) {
		cg_vec_add(c, dst, dn, dcap,
		    cg_fmt(c, "    subq $%ld, %%rsp", fr));
	}
	if (g->var_save_on) {
		static const char *rv[6] = { "%rdi", "%rsi", "%rdx", "%rcx",
			"%r8", "%r9" };

		for (i = 0; i < 6; i++) {
			cg_vec_add(c, dst, dn, dcap, cg_fmt(c, "    movq %s, "
			    "%ld(%%rbp)", rv[i], g->var_save + 8 * i));
		}
	}
	for (i = 0; i < g->n_body; i++) {
		cg_vec_add(c, dst, dn, dcap, g->body[i]);
	}
}
