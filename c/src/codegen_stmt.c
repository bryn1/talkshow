/*
 * reason: ONE statement-dispatch face (era _stmt/_stmt_seq) — the
 * vardecl/static arms ride this file with the dispatch, not a second
 * home; >400 lines is that single dispatch, not a god file.
 * c/src/codegen_stmt.c — the STATEMENT face of CODEGEN-TEXT (DESIGN-v2
 * §3 CODEGEN-TEXT row; MC 13792 phase 2, T6a slice + T6b rewire, card
 * 13857). Ports era codegen_core.py _stmt/_stmt_seq: the compound
 * scope law (locals truncate, the frame NEVER rolls back), the W20d
 * dead-tail cut after an unconditional end (reachable-tail and
 * marker-stop laws), the LOUD break/continue doors, the §4 bare
 * return (sret LOUD twin), the label/jump/CASE-MARKER arms, and the
 * _stmt_vardecl (slot + aligned raise; sized-array completion) +
 * block-scope StructDecl law. The control arms, the folded-if door,
 * the return door and the switch ride codegen_tail.c / codegen_case.c;
 * the value face rides codegen_call.c. Every era line range (ported
 * AND deferred) is censused in .tmp/T6a-evidence.md +
 * .tmp/T6b-evidence.md.
 */
#include <stdio.h>
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"
#include <string.h>
#include "blcc/asm_int.h"

extern int strcmp(const char *a, const char *b);
extern size_t strlen(const char *s);
extern BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
    BlccNode *ty, BlccNode *fty, long val, const Tok *pos);

#define CG_LOUD_SRET \
	"return with no value in a struct-returning function (\xc2\xa7" "4)"
#define CG_LOUD_BREAK \
	"'break' outside a loop or switch (\xc2\xa7" "4)"
#define CG_LOUD_CONTINUE \
	"'continue' outside a loop (\xc2\xa7" "4)"

/* ---- the tail law faces (era _stmt_seq W20d + helpers) -------------- */

/* era _surface/_tail_reachable: a top-level marker (or one hiding in a
 * non-Switch subtree) keeps the tail alive. */
static int surf(BlccNode *n)
{
	long i;

	if (n->kind == BLCC_AST_LABEL || n->kind == BLCC_AST_LABEL_ADDR
	    || n->kind == BLCC_AST_LABEL_DECL
	    || n->kind == BLCC_AST_COMPUTED_GOTO
	    || n->kind == BLCC_AST_CASE || n->kind == BLCC_AST_CASE_RANGE
	    || n->kind == BLCC_AST_DEFAULT) {
		return 1;
	}
	if (n->kind == BLCC_AST_SWITCH) {
		return 0; /* self-contained: the chain rode it */
	}
	for (i = 0; i < n->n_kids; i++) {
		if (surf(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

static int tail_reachable(BlccNode **t, int n)
{
	int i;

	for (i = 0; i < n; i++) {
		if (surf(t[i])) {
			return 1;
		}
	}
	return 0;
}

static int is_marker(BlccNode *n)
{
	return n->kind == BLCC_AST_LABEL || n->kind == BLCC_AST_CASE
	    || n->kind == BLCC_AST_CASE_RANGE || n->kind == BLCC_AST_DEFAULT;
}

/* era _dead_run_to_marker: the dead RUN stops at (and keeps) the first
 * top-level marker; 0 = nothing may be cut. */
static int dead_run_to_marker(BlccNode **t, int n)
{
	int k;

	for (k = 0; k < n; k++) {
		if (is_marker(t[k])) {
			return k;
		}
		if (surf(t[k])) {
			return -1;
		}
	}
	return -1; /* era returns None: no marker to cut before = the
	            * shipped UNMOVED posture (codegen_core.py:1508) */
}

/* era _ends_unconditional (2497-2546) over the T6b-driven shapes. */
static int ends_unconditional(BlccCodegen *g, BlccNode *s)
{
	long k;

	if (s->kind == BLCC_AST_RETURN || s->kind == BLCC_AST_GOTO) {
		return 1;
	}
	if (s->kind == BLCC_AST_BREAK) {
		return g->n_loops != 0;
	}
	if (s->kind == BLCC_AST_CONTINUE) {
		return g->n_loops != 0
		    && g->loops[g->n_loops - 1].step != 0;
	}
	if (s->kind == BLCC_AST_COMPOUND) {
		return s->n_kids > 0
		    && ends_unconditional(g, s->kids[s->n_kids - 1]);
	}
	if (s->kind == BLCC_AST_CASE || s->kind == BLCC_AST_CASE_RANGE
	    || s->kind == BLCC_AST_DEFAULT) {
		return s->n_kids > 0
		    && ends_unconditional(g, s->kids[s->n_kids - 1]);
	}
	if (s->kind == BLCC_AST_IF && s->n_kids >= 2
	    && cg_asm_const_fold(g, s->kids[0], &k)) {
		BlccNode *keep = k != 0 ? s->kids[1]
		    : (s->n_kids > 2 ? s->kids[2] : 0);
		BlccNode *drop = k != 0 ? (s->n_kids > 2 ? s->kids[2] : 0)
		    : s->kids[1];

		if (cg_fold_ok(g, keep, drop)) {
			return keep != 0 && ends_unconditional(g, keep);
		}
		return 0;
	}
	return 0;
}

void cg_stmt_seq(BlccCodegen *g, BlccNode **stmts, int n)
{
	int i = 0;

	while (i < n) {
		int cut;

		cg_stmt(g, stmts[i]);
		if (g->fail) {
			return;
		}
		i++;
		if (!ends_unconditional(g, stmts[i - 1])) {
			continue;
		}
		if (!tail_reachable(&stmts[i], n - i)) {
			return; /* era: the REST of the sequence is
			         * unreachable — emit NOTHING (CL-6) */
		}
		cut = dead_run_to_marker(&stmts[i], n - i);
		if (cut > 0) {
			i += cut; /* drop the run BEFORE the marker; the
			           * marker (and anything after) survives */
		}
	}
}

/* ---- _stmt_vardecl (era 2840+): slot + aligned raise + the sized-
 * array completion; statics/inits/casts ride the T6c/T7 census. ------ */

static void cg_init_local(BlccCodegen *g, const BlccTy *ty, long off,
                              BlccNode *init, BlccNode *vd);

static void cg_stmt_vardecl(BlccCodegen *g, BlccNode *vd)
{
	BlccNode *tn = vd->kids[0];
	const BlccTy *ty;
	long al, off;

	/* T11-pre16 (§3.10): a register-asm local gets a shadow slot
	 * plus a reg fact on its loc binding; reads/writes ride the
	 * shadow for scratch binds and the register for stable binds.
	 * A bare asm() suffix without asm_bind stays loud. */
	const char *bind_reg = 0;
	int bind_stable = 0;

	if (cg_attr_has(vd, "asm")) {
		cg_ice(g, "asm-bound local (T7b)");
	}
	if (cg_attr_has(vd, "asm_bind")) {
		const char *raw = cg_attr_str(vd, "asm_bind");
		char phys[16];

		if (raw != 0 && raw[0] == '"') { /* STR token text is quoted */
			raw++;
			/* trim the closing quote for the error path */
			char *end = strchr(raw, '"');
			if (end != 0) {
				*end = 0;
			}
		}
		if (raw == 0 || !asm_norm_clobber(g, vd, raw, phys,
		    sizeof phys)) {
			return;
		}
		if (strcmp(phys, "memory") == 0 || strcmp(phys, "cc") == 0) {
			cg_err(g, vd, "asm", raw,
			    "register-bind asm(\"\") must name exactly "
			    "one register (§3.10)");
			return;
		}
		bind_stable = strcmp(phys, "rbx") == 0
		    || strcmp(phys, "r12") == 0 || strcmp(phys, "r13") == 0
		    || strcmp(phys, "r14") == 0 || strcmp(phys, "r15") == 0
		    || strcmp(phys, "rsp") == 0 || strcmp(phys, "rbp") == 0;
		if (vd->n_kids > 1 && (strcmp(phys, "rsp") == 0
		    || strcmp(phys, "rbp") == 0)) {
			cg_err(g, vd, "asm", raw,
			    "initializing a variable bound to the frame "
			    "register (N2 loud)");
			return;
		}
		bind_reg = cg_fmt(g->c, "%s", phys);
	}
	ty = cg_conv_ty(g, tn);
	if (ty->kind == BLCC_TY_ARRAY && ty->arrkind == BLCC_ARR_INCOMPLETE
	    && vd->n_kids > 1) {
		/* era _sized_array_decl: the initializer COMPLETES a
		 * []-declared local (string: bytes + NUL; list: count). */
		BlccNode *init = vd->kids[1];
		long cnt = 0;

		if (init->kind == BLCC_AST_STR_LIT) {
			cnt = (long)init->len + 1;
		} else if (init->kind == BLCC_AST_INIT_LIST) {
			cnt = init->n_kids;
		} else {
			cg_ice(g, "unsized array init");
		}
		ty = blcc_ty_array(g->c, ty->inner, cnt, BLCC_ARR_OK,
		    g->path, tn->line, tn->col);
	}
	if (vd->imm & 1) {
		/* §1c (MC 12486): a function-scope `static` local gets NO
		 * frame slot and NO runtime init — a TU-level data object
		 * named "{name}.{static_n}" carries it (the data layer's
		 * .rodata/.bss/.data law, emitted after the globals). */
		const char *sym = cg_fmt(g->c, "%s.%ld", vd->text,
		    (long)g->static_n++);
		BlccNode *syn = blcc_ast_new(g->c, BLCC_AST_VAR_DECL, 0,
		    vd->line, vd->col);

		syn->text = sym;
		syn->len = strlen(sym);
		/* imm bit 2: function-scope static local — the oracle's
		 * _is_const_obj never sees the declarator-level const, so
		 * these ride .data (not .rodata) via emit_global. */
		syn->imm = 1 | (1L << 2);
		syn->attrs = vd->attrs;  /* section/aligned placement law */
		syn->n_attrs = vd->n_attrs;
		blcc_ast_add(g->c, syn, tn);
		if (vd->n_kids > 1) {
			blcc_ast_add(g->c, syn, vd->kids[1]);
		}
		if (g->n_sto == g->cap_sto) {
			int nc = g->cap_sto ? g->cap_sto * 2 : 16;
			BlccNode **nv = blcc_arena_alloc(&g->c->arena,
			    sizeof(BlccNode *) * (size_t)nc);
			long *gv = blcc_arena_alloc(&g->c->arena,
			    sizeof(long) * (size_t)nc);
			int i;

			if (nv == 0 || gv == 0) {
				return;
			}
			for (i = 0; i < g->n_sto; i++) {
				nv[i] = g->st_obj[i];
				gv[i] = g->sto_grp ? g->sto_grp[i] : 0;
			}
			g->st_obj = nv;
			g->sto_grp = gv;
			g->cap_sto = nc;
			g->cap_sto_grp = nc;
		}
		g->st_obj[g->n_sto] = syn;
		g->sto_grp[g->n_sto] = g->df_grp;
		g->n_sto++;
		cg_static_bind(g, vd->text, sym, ty, tn);
		return;
	}
	al = cg_attr_aligned(vd);
	if (al > 8) {
		/* era 2858-2864: raise the frame to an al-boundary, then
		 * step BACK by the rounded size so _slot lands aligned. */
		long r8 = cg_size(g, ty, vd);
		long f = (g->frame + 7) & ~7L;

		if (r8 < 8) {
			r8 = 8;
		} else if (r8 > 8) {
			r8 = (r8 + 7) & ~7L;
		}
		g->frame = (f + al - 1) / al * al - r8;
	}
	off = cg_slot(g, ty, vd);
	if (g->fail) {
		return;
	}
	cg_loc_bind(g, vd->text, off, ty, vd->kids[0]);
	if (bind_reg != 0) {
		g->loc[g->n_loc - 1].reg = bind_reg;
	}
	if (vd->n_kids > 1) {
		cg_init_local(g, ty, off, vd->kids[1], vd);
		if (bind_stable && !g->fail) {
			cg_e(g, cg_fmt(g->c, "movq %%rax, %%%s", bind_reg));
		}
	}
}

/* T11-pre gap 4: local initializers (era _stmt_vardecl tail):
 * scalar expr -> emit + store; string -> byte stores; InitList ->
 * flat element stores (nested lists recurse). Struct/compound
 * element copies stay ICE (the _copy_block door). */
/* era _zero_local: rep stosb zero of a frame span. */
void cg_zero_local(BlccCodegen *g, long off, long nbytes)
{
	if (nbytes <= 0) {
		return;
	}
	cg_e(g, cg_fmt(g->c, "movq $%ld, %%rcx", nbytes));
	cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rdi", off));
	cg_e(g, "xorl %eax, %eax");
	cg_e(g, "cld");
	cg_e(g, "rep stosb");
}

void cg_init_local_at(BlccCodegen *g, const BlccTy *ty, long off,
                          BlccNode *init, BlccNode *vd)
{
	/* Peel QUAL (`const struct P` array elements arrive qualified;
	 * the struct/array doors below key on the bare kind — the
	 * era _untype law). */
	while (ty != 0 && ty->kind == BLCC_TY_QUAL) {
		ty = ty->inner;
	}
	if (init->kind == BLCC_AST_INIT_LIST && ty->kind == BLCC_TY_STRUCT) {
		/* era _init_local struct walk: positional slots (the
		 * parser resolves designators); gaps / unsupplied
		 * members zero, bitfields LOUD. */
		BlccTyLayout out;
		long placed = 0;
		int i;

		if (blcc_ty_layout(&g->tm, ty, 0, &out) != 0) {
			return;
		}
		if (ty->is_union) {
			cg_zero_local(g, off, cg_size(g, ty, vd));
			for (i = 0; i < out.n_slots; i++) {
				if (i < (int)init->n_kids
				    && init->kids[i]->kind != BLCC_AST_ZERO_FILL) {
					const BlccTy *mt = cg_sd_member(g,
					    cg_sd_find(g, ty->tag),
					    out.slots[i].name);
					if (mt == 0 && out.slots[i].name == 0) {
						BlccSD *sd = cg_sd_find(g, ty->tag);
						int j;
						for (j = 0; sd != 0 && j < sd->n; j++) {
							if (sd->ms[j].name == 0) {
								mt = sd->ms[j].ty;
								break;
							}
						}
					}
					if (out.slots[i].is_bit || mt == 0) {
						cg_ice(g, "union member init");
						return;
					}
					cg_init_local_at(g, mt, off,
					    init->kids[i], vd);
				}
			}
			return;
		}
		for (i = 0; i < out.n_slots; i++) {
			if (out.slots[i].off > placed) {
				cg_zero_local(g, off + placed,
				    out.slots[i].off - placed);
			}
			if (i < (int)init->n_kids
			    && init->kids[i]->kind != BLCC_AST_ZERO_FILL) {
				if (out.slots[i].is_bit) {
					const BlccTyBit *bd = &out.slots[i].bit;
					const BlccTy *ut;
					int bid = blcc_ty_builtin_id(bd->unit_name);
					if (bid < 0 || bd->width <= 0
					    || bd->width > 64) {
						cg_ice(g, "bitfield member init");
						return;
					}
					ut = blcc_ty_builtin(g->c, bid,
					    g->path, vd->line, vd->col);
					/* The RMW below reads the unit word; gap/
					 * ZERO_FILL zeroing never covers the unit
					 * word itself (gap stops at the slot's
					 * byte offset). Zero it once, on first
					 * use of the unit. */
					if (bd->unit_byte >= placed) {
						cg_zero_local(g,
						    off + bd->unit_byte,
						    cg_size(g, ut, vd));
					}
					cg_expr(g, init->kids[i]);
					if (64 - bd->width) {
						cg_e(g, cg_fmt(g->c, "shlq $%d, %%rax",
						    64 - bd->width));
						cg_e(g, cg_fmt(g->c, "shrq $%d, %%rax",
						    64 - bd->width));
					}
					if (bd->bit) {
						cg_e(g, cg_fmt(g->c, "shlq $%d, %%rax",
						    bd->bit));
					}
					{
						long long keep;
						cg_e(g, "movq %rax, %rcx");
						cg_load(g, ut,
						    cg_fmt(g->c, "%ld(%%rbp)",
						        off + bd->unit_byte), vd);
						keep = (long long)(~((bd->width >= 64
						    ? ~0ULL
						    : ((1ULL << bd->width) - 1))
						    << bd->bit));
						if (keep >= (1LL << 63)) {
							keep -= (1LL << 64);
						}
						if (keep >= -(1LL << 31)
						    && keep < (1LL << 31)) {
							cg_e(g, cg_fmt(g->c,
							    "andq $%lld, %%rax",
							    keep));
						} else {
							cg_e(g, cg_fmt(g->c,
							    "movabsq $%lld, %%rsi",
							    keep));
							cg_e(g, "andq %rsi, %rax");
						}
						cg_e(g, "orq %rcx, %rax");
						cg_expr_store(g, ut,
						    cg_fmt(g->c, "%ld(%%rbp)",
						        off + bd->unit_byte),
						    "%rax", vd);
					}
					placed = bd->unit_byte + cg_size(g, ut, vd);
					continue;
				}
				{
					const BlccTy *mt = cg_sd_member(g,
					    cg_sd_find(g, ty->tag),
					    out.slots[i].name);
					if (mt == 0 && out.slots[i].name == 0) {
						/* anonymous nested member: the
						 * first unnamed sd member. */
						BlccSD *sd = cg_sd_find(g, ty->tag);
						int j;
						for (j = 0; sd != 0 && j < sd->n; j++) {
							if (sd->ms[j].name == 0) {
								mt = sd->ms[j].ty;
								break;
							}
						}
					}
					if (mt == 0) {
						cg_ice(g, "bitfield member init");
						return;
					}
					cg_init_local_at(g, mt,
					    off + out.slots[i].off,
					    init->kids[i], vd);
				}
			} else {
				cg_zero_local(g, off + out.slots[i].off,
				    out.slots[i].bytes);
			}
			placed = out.slots[i].off + out.slots[i].bytes;
		}
		/* No trailing pad zero: era _init_local zeroed only gaps
		 * before supplied slots; the compound-literal door
		 * already zeroed the whole object first. */
		return;
	}
	if (init->kind == BLCC_AST_INIT_LIST) {
		const BlccTy *el, *bt = ty;
		long esz, i;

		while (bt != 0 && bt->kind == BLCC_TY_QUAL) {
			bt = bt->inner;
		}
		if (bt != 0 && bt->kind != BLCC_TY_ARRAY) {
			/* era _scalar_brace (data.py _scalar_brace):
			 * collapse repeatedly to the first item while
			 * the list is non-empty and non-designated;
			 * what is still an InitList (empty, designated)
			 * stays ICE. A ZERO_FILL collapse is a no-op
			 * (_init_item ZeroFill door). */
			BlccNode *v = init;
			int has_desig;

			while (v->kind == BLCC_AST_INIT_LIST
			    && v->n_kids >= 1) {
				has_desig = 0;
				for (i = 0; i < v->n_kids; i++) {
					if (v->kids[i]->kind
					    == BLCC_AST_DESIG) {
						has_desig = 1;
						break;
					}
				}
				if (has_desig) {
					break;
				}
				v = v->kids[0];
			}
			if (v->kind == BLCC_AST_INIT_LIST) {
				cg_ice(g, "local initializer (T7)");
				return;
			}
			if (v->kind == BLCC_AST_ZERO_FILL) {
				return;
			}
			init = v;
		} else {
			el = bt->inner;
			esz = cg_size(g, el, vd);
			for (i = 0; i < init->n_kids; i++) {
				cg_init_local_at(g, el, off + i * esz,
				    init->kids[i], vd);
			}
			/* era _init_local/_fill_plan: unsupplied tail is
			 * ZERO (rep stosb), never stale frame bytes — the
			 * `= {}` / partial-list zero run. */
			if (bt->arrkind == BLCC_ARR_OK && bt->len > 0) {
				long supplied = init->n_kids < bt->len
				    ? (long)init->n_kids * esz
				    : bt->len * esz;
				long total = cg_size(g, bt, vd);
				if (total > supplied) {
					cg_zero_local(g, off + supplied,
					    total - supplied);
				}
			}
			return;
		}
	}
	if (init->kind == BLCC_AST_STR_LIT && ty->kind == BLCC_TY_ARRAY) {
		long i, n = (long)init->len;

		for (i = 0; i < n; i++) {
			cg_e(g, cg_fmt(g->c, "movq $%d, %%rax",
			    (unsigned char)init->text[i]));
			cg_e(g, cg_fmt(g->c, "movb %%al, %ld(%%rbp)",
			    off + i));
		}
		cg_e(g, cg_fmt(g->c, "movq $0, %%rax"));
		cg_e(g, cg_fmt(g->c, "movb %%al, %ld(%%rbp)", off + n));
		return;
	}
	if (ty->kind == BLCC_TY_STRUCT && cg_size(g, ty, vd) > 8
	    && init->kind != BLCC_AST_INIT_LIST) {
		/* era _init_item W12: aggregate source by address. */
		cg_ex_addr(g, init);
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rdi", off));
		cg_e(g, "movq %rax, %rsi");
		cg_copy_block(g, cg_size(g, ty, vd));
		return;
	}
	cg_expr(g, init);
	cg_expr_store(g, cg_decay(g, ty),
	    cg_fmt(g->c, "%ld(%%rbp)", off), "%rax", vd);
}

static void cg_init_local(BlccCodegen *g, const BlccTy *ty, long off,
                              BlccNode *init, BlccNode *vd)
{
	const BlccTy *u = ty;
	const char *t;

	while (u != 0 && u->kind == BLCC_TY_QUAL)
		u = u->inner;
	if (u != 0 && u->kind == BLCC_TY_STRUCT
	    && init->kind != BLCC_AST_INIT_LIST) {
		/* era _stmt_vardecl struct arm (W-H): source address
		 * staged to a temp, destination via %rax -> %rdi,
		 * bytes through the ONE block copy. */
		cg_ex_addr(g, init);
		t = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
		cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax", off));
		cg_e(g, "movq %rax, %rdi");
		cg_e(g, cg_fmt(g->c, "movq %s, %%rsi", t));
		cg_copy_block(g, cg_size(g, u, vd));
		cg_unt(g, 1);
		return;
	}
	cg_init_local_at(g, ty, off, init, vd);
}

/* ---- _stmt dispatch (era 2640-2810, the T6a+T6b driven slice) ------ */

static void cg_stmt_body(BlccCodegen *g, BlccNode *n)
{
	switch (n->kind) {
	case BLCC_AST_COMPOUND: {
		int save = g->n_loc;

		cg_stmt_seq(g, n->kids, (int)n->n_kids);
		g->n_loc = save; /* scope: names die, slots STAY */
		return;
	}
	case BLCC_AST_EXPR_STMT:
		if (n->n_kids == 0) {
			return; /* bare ';' */
		}
		if (n->kids[0]->kind == BLCC_AST_CALL) {
			if (cg_w20c_discard(g, n->kids[0])) {
				return; /* W20c D-A2: a discarded evaluation
				         * that touches nothing DOES NOT RUN
				         * (era 2307-2368); the copy dies at
				         * the fixpoint that already ships */
			}
			cg_call(g, n->kids[0]); /* the value dies (W11) */
			return;
		}
		/* era _stmt ExprStmt: ANY expression rides the value face
		 * with the result discarded — an INT literal answers the bare
		 * `movq` (era _ex_int_lit never re-interns), a unary minus
		 * answers movq+negq+narrow_int (§4: int negation wraps in
		 * 32 bits). Shapes outside the value subset ICE (T7). */
		cg_val(g, n->kids[0]);
		return;
	case BLCC_AST_RETURN:
		if (n->n_kids > 0) {
			cg_return(g, n);
			return;
		}
		if (g->sret != 0) {
			cg_err(g, n, "sema", "return", CG_LOUD_SRET);
			return;
		}
		cg_e(g, "movq $0, %rax");
		cg_e(g, cg_fmt(g->c, "jmp %s", g->epilogue));
		return;
	case BLCC_AST_BREAK:
		if (g->n_loops == 0) {
			cg_err(g, n, "sema", "break", CG_LOUD_BREAK);
			return;
		}
		cg_e(g, cg_fmt(g->c, "jmp %s", g->loops[g->n_loops - 1].end));
		return;
	case BLCC_AST_CONTINUE:
		if (g->n_loops == 0 || g->loops[g->n_loops - 1].step == 0) {
			cg_err(g, n, "sema", "continue", CG_LOUD_CONTINUE);
			return;
		}
		cg_e(g, cg_fmt(g->c, "jmp %s",
		    g->loops[g->n_loops - 1].step));
		return;
	case BLCC_AST_LABEL:
		cg_line(g, cg_fmt(g->c, "%s:", cg_label_ref(g, n, n->text)));
		if (n->n_kids > 0) {
			cg_stmt(g, n->kids[0]);
		}
		return;
	case BLCC_AST_GOTO:
		if (n->text == 0) {
			cg_ice(g, "computed goto (T7)");
			return;
		}
		/* era _w20d snapshot/join law: a dead-GOTO bookkeeping
		 * face with NO emitted bytes (the fold engine rides it
		 * through the label views above) — inert here. */
		cg_e(g, cg_fmt(g->c, "jmp %s", cg_label_ref(g, n, n->text)));
		return;
	case BLCC_AST_CASE:
	case BLCC_AST_CASE_RANGE:
	case BLCC_AST_DEFAULT:
		/* the shipped _stmt_seq leg of the compare-chain
		 * (codegen_core 2706-2709): the minted label, then the
		 * arm statement (fall-through rides the straight line). */
		cg_line(g, cg_fmt(g->c, "%s:", cg_case_lbl(g, n)));
		if (n->n_kids > 0) {
			cg_stmt(g, n->kids[n->n_kids - 1]);
		}
		return;
	case BLCC_AST_VAR_DECL:
		cg_stmt_vardecl(g, n);
		return;
	case BLCC_AST_FUNC_DECL:
		/* era 2790-2800: a block-scope declaration lands the
		 * name in the sigs table; a block-scope DEFINITION
		 * never reaches _stmt (the parse arm rejects it). */
		cg_sig_add(g, n);
		return;
	case BLCC_AST_STRUCT_DECL:
		cg_reg_struct(g, n, 0);
		return;
	case BLCC_AST_LABEL_DECL:
	case BLCC_AST_TYPEDEF_DECL:
		return; /* era: registered, never emitted here */
	case BLCC_AST_ENUM_DECL:
		/* T11-pre: local enum constants ride the fold shell
		 * (era _collect scope) so cg_expr/cg_expr_ty resolve
		 * them; file-scope enums are defined in the TU pass. */
		{
			int j;

			for (j = 0; j < (int)n->n_kids; j++) {
				blcc_define(g->fp, n->kids[j]->text,
				    BLCC_SYM_ENUM, 0, 0,
				    (long)n->kids[j]->imm, 0);
			}
		}
		return;
	case BLCC_AST_IF:
		cg_if(g, n);
		return;
	case BLCC_AST_WHILE:
		cg_while(g, n);
		return;
	case BLCC_AST_DO_WHILE:
		cg_do(g, n);
		return;
	case BLCC_AST_FOR:
		cg_for(g, n);
		return;
	case BLCC_AST_ASM_STMT:
		cg_stmt_asm(g, n);
		return;
	case BLCC_AST_SWITCH:
		cg_stmt_switch(g, n);
		return;
	default:
		cg_err(g, n, "sema", cg_what(n), "cannot emit statement");
		return;
	}
}

/* T11-pre69 constprop bracket (era _w20_pre/_w20_post at _stmt):
 * conditional constructs forget what they may write, before and
 * after; plain stores record their constant through the ONE fold. */
void cg_stmt(BlccCodegen *g, BlccNode *n)
{
	int cond = n->kind == BLCC_AST_IF || n->kind == BLCC_AST_WHILE
	    || n->kind == BLCC_AST_DO_WHILE || n->kind == BLCC_AST_FOR
	    || n->kind == BLCC_AST_SWITCH;
	if (n->kind == BLCC_AST_GOTO)
		cg_constloc_on_goto(g, n);
	if (n->kind == BLCC_AST_LABEL)
		cg_constloc_on_label(g, n);
	if (cond)
		cg_constloc_forget_written(g, n);
	cg_stmt_body(g, n);
	if (cond)
		cg_constloc_forget_written(g, n);
	else
		cg_constloc_record(g, n);
}
