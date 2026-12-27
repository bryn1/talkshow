/*
 * c/src/codegen_stmt.c — the STATEMENT face of CODEGEN-TEXT (DESIGN-v2
 * §3 CODEGEN-TEXT row; MC 13792 phase 2 / card 13844, T6a). Ports era
 * codegen_core.py _stmt/_stmt_seq for the no-expression slice: the
 * compound scope law (locals truncate, the frame NEVER rolls back),
 * the W20d dead-tail cut after an unconditional end (reachable-tail
 * and marker-stop laws), the LOUD break/continue doors, the §4 bare
 * return (sret LOUD twin), the constant-control folds (if/while/for
 * zero, the flat fold_unsafe refusal — full label-ref law is T6b),
 * _stmt_vardecl (slot + aligned raise; sized-array completion), and
 * the block-scope StructDecl (re)definition law. Every era line range
 * (ported AND deferred) is censused in .tmp/T6a-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"

extern int strcmp(const char *a, const char *b);

#define CG_LOUD_SRET \
	"return with no value in a struct-returning function (\xc2\xa7" "4)"
#define CG_LOUD_BREAK \
	"'break' outside a loop or switch (\xc2\xa7" "4)"
#define CG_LOUD_CONTINUE \
	"'continue' outside a loop (\xc2\xa7" "4)"

/* ---- the fold faces (era _asm_const + _fold_ok + the flat
 * _fold_unsafe refusal for fn_refs-less walks; census: the M6o label-
 * reference law belongs to the label face T6b) ------------------------ */

static int fold_bare_decl(BlccNode *n)
{
	return n != 0
	    && (n->kind == BLCC_AST_VAR_DECL || n->kind == BLCC_AST_STRUCT_DECL
	        || n->kind == BLCC_AST_ENUM_DECL
	        || n->kind == BLCC_AST_TYPEDEF_DECL);
}

static int fold_unsafe(BlccNode *n)
{
	long i;

	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_CASE || n->kind == BLCC_AST_CASE_RANGE
	    || n->kind == BLCC_AST_DEFAULT || n->kind == BLCC_AST_GOTO
	    || n->kind == BLCC_AST_LABEL || n->kind == BLCC_AST_LABEL_ADDR
	    || n->kind == BLCC_AST_LABEL_DECL
	    || n->kind == BLCC_AST_COMPUTED_GOTO
	    || n->kind == BLCC_AST_ASM_STMT || n->kind == BLCC_AST_SWITCH
	    || n->kind == BLCC_AST_STMT_EXPR) {
		return 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (fold_unsafe(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

/* era _asm_const over the driven shapes: the literal-0 / literal-nonzero
 * control folds; anything else is "no constant control" (T7 owns the
 * folding engine's constant-propagation surface). */
static int asm_const(BlccNode *n, long *k)
{
	if (n != 0 && n->kind == BLCC_AST_INT_LIT) {
		*k = (long)n->imm;
		return 1;
	}
	return 0;
}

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

/* era _ends_unconditional over the T6a-driven shapes. */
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
	    && asm_const(s->kids[0], &k)) {
		BlccNode *keep = k != 0 ? s->kids[1]
		    : (s->n_kids > 2 ? s->kids[2] : 0);
		BlccNode *drop = k != 0 ? (s->n_kids > 2 ? s->kids[2] : 0)
		    : s->kids[1];

		if (!fold_bare_decl(keep) && !fold_bare_decl(drop)
		    && !fold_unsafe(drop)) {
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

static void cg_stmt_vardecl(BlccCodegen *g, BlccNode *vd)
{
	BlccNode *tn = vd->kids[0];
	const BlccTy *ty;
	long al, off, sz;

	if (cg_attr_has(vd, "asm_bind") || cg_attr_has(vd, "asm")) {
		cg_ice(g, "asm-bound local (T7b)");
	}
	if (vd->imm & 1) {
		cg_ice(g, "static local (T6c)");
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
	cg_loc_bind(g, vd->text, off);
	if (vd->n_kids > 1) {
		sz = 0;
		(void)sz;
		cg_ice(g, "local initializer (T7)");
	}
}

/* ---- _stmt dispatch (era 2640-2800 T6a slice) ---------------------- */

void cg_stmt(BlccCodegen *g, BlccNode *n)
{
	long k;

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
		if (n->kids[0]->kind == BLCC_AST_INT_LIT) {
			return; /* dead constant expression */
		}
		cg_ice(g, "expression statement (T7)");
		return;
	case BLCC_AST_RETURN:
		if (n->n_kids > 0) {
			cg_ice(g, "return value (T7)");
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
	case BLCC_AST_VAR_DECL:
		cg_stmt_vardecl(g, n);
		return;
	case BLCC_AST_STRUCT_DECL:
		cg_reg_struct(g, n, 0);
		return;
	case BLCC_AST_LABEL_DECL:
	case BLCC_AST_FUNC_DECL:
	case BLCC_AST_ENUM_DECL:
	case BLCC_AST_TYPEDEF_DECL:
		return; /* era: registered, never emitted here */
	case BLCC_AST_IF:
		if (n->n_kids >= 2 && asm_const(n->kids[0], &k)) {
			BlccNode *keep = k != 0 ? n->kids[1]
			    : (n->n_kids > 2 ? n->kids[2] : 0);
			BlccNode *drop = k != 0
			    ? (n->n_kids > 2 ? n->kids[2] : 0) : n->kids[1];

			if (!fold_bare_decl(keep) && !fold_bare_decl(drop)
			    && !fold_unsafe(drop)) {
				if (keep != 0) {
					cg_stmt(g, keep);
				}
				return;
			}
		}
		cg_ice(g, "if with runtime control (T6b)");
		return;
	case BLCC_AST_WHILE:
		if (n->n_kids >= 2 && asm_const(n->kids[0], &k)) {
			BlccNode *body = n->kids[n->n_kids - 1];
			BlccNode *drop = 0;

			if (!fold_bare_decl(body) && !fold_unsafe(drop)) {
				if (k == 0) {
					return; /* whole loop vanishes */
				}
			}
		}
		cg_ice(g, "while with runtime control (T6b)");
		return;
	case BLCC_AST_FOR:
		if (n->n_kids == 1) {
			/* era _stmt_for at cond==None, step==None: three
			 * labels minted (for/fostep/endfor, that order),
			 * Ltop line, body, Lstep line, jmp Ltop, Lend
			 * line — no test, no step bytes. The loop stack
			 * carries (end, step): continue rides fostep. */
			const char *l_top, *l_step, *l_end;
			int save = g->n_loc;

			l_top = cg_label(g, "for");
			l_step = cg_label(g, "fostep");
			l_end = cg_label(g, "endfor");
			cg_line(g, cg_fmt(g->c, "%s:", l_top));
			if (g->n_loops >= 16) {
				cg_ice(g, "loop nesting > 16");
			}
			g->loops[g->n_loops].end = l_end;
			g->loops[g->n_loops].step = l_step;
			g->n_loops++;
			cg_stmt(g, n->kids[0]);
			g->n_loops--;
			if (g->fail) {
				return;
			}
			cg_line(g, cg_fmt(g->c, "%s:", l_step));
			cg_e(g, cg_fmt(g->c, "jmp %s", l_top));
			cg_line(g, cg_fmt(g->c, "%s:", l_end));
			g->n_loc = save;
			return;
		}
		cg_ice(g, "for shape (T6b)");
		return;
	default:
		cg_ice(g, "statement shape");
		return;
	}
}
