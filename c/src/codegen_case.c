/*
 * LINES reason (T6b): the switch machinery is ONE era seam — the
 * marker map (cl), the mark flatten (mk) and both dispatch legs read
 * and write the SAME state; splitting would duplicate it beside the
 * era bytes (fleet law: replace, do not add beside).
 * c/src/codegen_case.c — the SWITCH machinery of CODEGEN-TEXT
 * (DESIGN-v2 §3; MC 13792 phase 2 / card 13857, T6b). Ports
 * codegen_core.py _stmt_switch (3175-3239: the §5 i128 door, the
 * swend label minted FIRST, the compare chain with the §1-row-4b
 * two-sided range test and the W-O constant-dispatch R4 law),
 * _switch_marks/_switch_bare_decl/_switch_const (3296-3447: the
 * identity-indexed marker map, the dead-arm chain descent that keeps
 * every minted label DEFINED-or-NEVER-REFERENCED, the tail walk that
 * defers the emit-later decision, the locals save/restore mirroring
 * era _switch_const's Compound door), _collect_cases (3448-3484: the
 * dup-default §4 LOUD, the transparent label-on-case law) and
 * _arm_terminates (2503+). CENSUS: .tmp/T6b-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* the marker→label map (era _case_lbl, id()-keyed; per-function: a
 * node pointer is only ever referenced inside the function that
 * minted it, and arena reuse across parse rows forbids TU life). */
const char *cg_case_lbl(BlccCodegen *g, BlccNode *marker)
{
	int i;

	for (i = 0; i < g->n_cl; i++) {
		if (g->cl_node[i] == marker) {
			return g->cl_lbl[i];
		}
	}
	cg_ice(g, "case label (T7)");
	return "";
}

static void cl_add(BlccCodegen *g, BlccNode *node, const char *lab)
{
	int i;

	if (g->n_cl >= 512) {
		return; /* corpus law: marker universes stay small (T7) */
	}
	for (i = 0; i < g->n_cl; i++) {
		if (g->cl_node[i] == node) {
			return;
		}
	}
	g->cl_node[g->n_cl] = node;
	g->cl_lbl[g->n_cl] = lab;
	g->n_cl++;
}

/* era _collect_cases: mint in SOURCE order (case/rng/deflt), descend
 * Compound bodies, If arms, loop bodies and the transparent
 * label-on-case (§2.5); a dup 'default' LOUDs (§4). */
static void collect_cases(BlccCodegen *g, BlccNode **stmts, int n,
    const char **deflt, int *nd, int *dfound)
{
	int i;

	for (i = 0; i < n && !g->fail; i++) {
		BlccNode *s = stmts[i];
		const char *lab;

		if (s->kind == BLCC_AST_CASE || s->kind == BLCC_AST_CASE_RANGE
		    || s->kind == BLCC_AST_DEFAULT) {
			if (s->kind == BLCC_AST_DEFAULT) {
				if (*dfound) {
					cg_err(g, s, "sema", "default",
					    "'default' appears more than once "
					    "in one switch (\xc2\xa7" "4)");
					return;
				}
				*dfound = 1;
				lab = cg_label(g, "deflt");
				deflt[(*nd++)] = lab;
			} else {
				lab = cg_label(g,
				    s->kind == BLCC_AST_CASE ? "case" : "rng");
			}
			cl_add(g, s, lab);
			if (s->n_kids > 0) {
				BlccNode *body =
				    s->kids[s->n_kids - 1];

				collect_cases(g, &body, 1, deflt, nd, dfound);
			}
			continue;
		}
		if (s->kind == BLCC_AST_COMPOUND) {
			collect_cases(g, s->kids, (int)s->n_kids, deflt, nd,
			    dfound);
		} else if (s->kind == BLCC_AST_IF) {
			BlccNode *then = s->kids[1];
			BlccNode *els = s->n_kids > 2 ? s->kids[2] : 0;

			collect_cases(g, &then, 1, deflt, nd, dfound);
			if (els != 0) {
				collect_cases(g, &els, 1, deflt, nd, dfound);
			}
		} else if (s->kind == BLCC_AST_WHILE || s->kind == BLCC_AST_DO_WHILE
		    || s->kind == BLCC_AST_FOR) {
			BlccNode *body = s->kids[s->n_kids - 1];

			collect_cases(g, &body, 1, deflt, nd, dfound);
		} else if (s->kind == BLCC_AST_LABEL && s->n_kids > 0) {
			BlccNode *inner = s->kids[0];

			collect_cases(g, &inner, 1, deflt, nd, dfound);
		}
	}
}

/* era _switch_marks: the same flatten; a marker under If/loop body
 * raises the fallback (the dispatch returns to the compare chain). */
static int switch_marks(BlccCodegen *g, BlccNode **stmts, int n, int *fall)
{
	int i;

	for (i = 0; i < n; i++) {
		BlccNode *s = stmts[i];

		if (s->kind == BLCC_AST_CASE || s->kind == BLCC_AST_CASE_RANGE
		    || s->kind == BLCC_AST_DEFAULT) {
			if (g->n_mk >= 512) {
				return 0;
			}
			g->mk[g->n_mk++] = s;
			if (s->n_kids > 0) {
				BlccNode *body = s->kids[s->n_kids - 1];

				if (!switch_marks(g, &body, 1, fall)) {
					return 0;
				}
			}
			continue;
		}
		if (s->kind == BLCC_AST_COMPOUND) {
			if (!switch_marks(g, s->kids, (int)s->n_kids, fall)) {
				return 0;
			}
		} else if (s->kind == BLCC_AST_LABEL && s->n_kids > 0) {
			BlccNode *inner = s->kids[0];

			if (!switch_marks(g, &inner, 1, fall)) {
				return 0;
			}
		} else if (s->kind == BLCC_AST_IF) {
			int pre = g->n_mk;
			BlccNode *then = s->kids[1];
			BlccNode *els = s->n_kids > 2 ? s->kids[2] : 0;

			if (!switch_marks(g, &then, 1, fall)) {
				return 0;
			}
			if (els != 0 && !switch_marks(g, &els, 1, fall)) {
				return 0;
			}
			if (g->n_mk > pre) {
				*fall = 1;
				return 0;
			}
		} else if (s->kind == BLCC_AST_WHILE || s->kind == BLCC_AST_DO_WHILE
		    || s->kind == BLCC_AST_FOR) {
			int pre = g->n_mk;
			BlccNode *body = s->kids[s->n_kids - 1];

			if (!switch_marks(g, &body, 1, fall)) {
				return 0;
			}
			if (g->n_mk > pre) {
				*fall = 1;
				return 0;
			}
		}
	}
	return 1;
}

/* era _switch_bare_decl: a BARE VarDecl in a SKIPPED arm keeps its
 * name in function-visible scope — a live reference could dangle. */
static int switch_bare_decl(BlccCodegen *g, long sel)
{
	long i;

	for (i = 0; sel >= 0 && i < sel; i++) {
		BlccNode *s = g->mk[i];

		if (s->n_kids > 0
		    && s->kids[s->n_kids - 1]->kind == BLCC_AST_VAR_DECL) {
			return 1;
		}
	}
	return 0;
}

/* era _arm_terminates: provably NO fall-through (conservative side:
 * undetermined keeps the cascade). */
static int arm_terminates(BlccNode *node)
{
	if (node == 0) {
		return 0;
	}
	if (node->kind == BLCC_AST_BREAK || node->kind == BLCC_AST_RETURN
	    || node->kind == BLCC_AST_GOTO) {
		return 1;
	}
	if (node->kind == BLCC_AST_COMPOUND
	    && node->n_kids > 0) {
		return arm_terminates(node->kids[node->n_kids - 1]);
	}
	if (node->kind == BLCC_AST_LABEL && node->n_kids > 0) {
		return arm_terminates(node->kids[0]);
	}
	return 0;
}

/* era dead_markers + _switch_const walk over SHARED dispatch state:
 * a dead arm stays dead (label AND body unreferenced), but its marker
 * CHAIN is still there — the selected arm may live inside it (W5
 * identity law), so a marker inside the chain rides the FULL walk. */
typedef struct SwCtx {
	BlccCodegen *g;
	long sel;
	const char *l_end;
	int jmped;
	int past;
	int emit_later;        /* -1: decision pending (era None) */
	BlccNode *tail;
} SwCtx;

static void sw_walk(SwCtx *c, BlccNode **stmts, int n);

static void sw_dead(SwCtx *c, BlccNode **stmts, int n)
{
	int i;

	for (i = 0; i < n && !c->g->fail; i++) {
		BlccNode *s = stmts[i];

		if (s->kind == BLCC_AST_CASE || s->kind == BLCC_AST_CASE_RANGE
		    || s->kind == BLCC_AST_DEFAULT) {
			sw_walk(c, &s, 1);
			continue;
		}
		if (s->kind == BLCC_AST_COMPOUND) {
			sw_dead(c, s->kids, (int)s->n_kids);
		} else if (s->kind == BLCC_AST_LABEL && s->n_kids > 0) {
			BlccNode *inner = s->kids[0];

			sw_dead(c, &inner, 1);
		}
	}
}

static void sw_walk(SwCtx *c, BlccNode **stmts, int n)
{
	BlccCodegen *g = c->g;
	int i;

	for (i = 0; i < n && !g->fail; i++) {
		BlccNode *s = stmts[i];
		long j;

		if (s->kind == BLCC_AST_CASE || s->kind == BLCC_AST_CASE_RANGE
		    || s->kind == BLCC_AST_DEFAULT) {
			long idx = -1;

			for (j = 0; j < g->n_mk; j++) {
				if (g->mk[j] == s) {
					idx = j;
					break;
				}
			}
			if (!c->jmped) {
				c->jmped = 1;
				cg_e(g, cg_fmt(g->c, "jmp %s", c->sel < 0
				    ? c->l_end
				    : cg_case_lbl(g, g->mk[c->sel])));
			}
			if (c->sel < 0 || idx < c->sel) {
				if (c->sel >= 0 && s->n_kids > 0) {
					BlccNode *body =
					    s->kids[s->n_kids - 1];

					sw_dead(c, &body, 1);
				}
				continue; /* dead arm: label AND body */
			}
			if (idx == c->sel) {
				c->past = 1;
				c->emit_later = -1; /* the tail walk decides */
			} else if (c->emit_later == -1) {
				c->emit_later = !arm_terminates(c->tail);
				if (!c->emit_later) {
					continue; /* unreachable past a
					             * terminating match */
				}
			} else if (!c->emit_later) {
				continue; /* decided: later arms stay dead */
			}
			cg_line(g, cg_fmt(g->c, "%s:", cg_case_lbl(g, s)));
			if (s->n_kids > 0) {
				BlccNode *body = s->kids[s->n_kids - 1];

				sw_walk(c, &body, 1);
			}
			continue;
		}
		if (c->past && c->emit_later == -1) {
			c->tail = s; /* region tail, execution order */
		}
		if (s->kind == BLCC_AST_COMPOUND) {
			int save = g->n_loc;

			sw_walk(c, s->kids, (int)s->n_kids);
			g->n_loc = save;
			continue;
		}
		if (s->kind == BLCC_AST_LABEL) {
			cg_line(g, cg_fmt(g->c, "%s:",
			    cg_label_ref(g, s, s->text)));
			if (s->n_kids > 0) {
				BlccNode *inner = s->kids[0];

				sw_walk(c, &inner, 1);
			}
			continue;
		}
		cg_stmt(g, s);
	}
}

/* era _stmt_switch (3175-3239). */
void cg_stmt_switch(BlccCodegen *g, BlccNode *sw)
{
	/* THE FLATTENED SHAPE (product note in DESIGN-v2 §3 FOR row and
	 * the T6b evidence): the C parser hangs the switch arms DIRECTLY
	 * under the SWITCH node ([control, arm, arm, ...]) — there is NO
	 * body-Compound wrapper the era ast.Switch.body list has. The
	 * ser/dump contracts show no SWITCH body face, so the shape was
	 * invisible to them (same class as the FOR clause mask). */
	BlccNode **arms = &sw->kids[1];
	int n_arms = (int)sw->n_kids - 1;
	BlccNode *ctl = sw->kids[0];
	const char *l_end = cg_label(g, "swend");
	const char *deflt[8];
	int nd = 0, dfound = 0;
	long konst, sel = -1, i;
	int known;
	const BlccTy *cty = cg_scalar_ty(g, ctl, &known);

	if (known && cty != 0 && blcc_ty_is_i128(cg_decay(g, cty))) {
		cg_err(g, ctl, "sema", "switch",
		    "a 128-bit 'switch' control value is not in the subset "
		    "(\xc2\xa7" "5)");
		return;
	}
	if (g->n_loops >= 16) {
		cg_ice(g, "switch nesting > 16");
		return;
	}
	g->loops[g->n_loops].end = l_end;
	g->loops[g->n_loops].step = g->n_loops > 0
	    ? g->loops[g->n_loops - 1].step : 0;
	g->n_loops++;
	collect_cases(g, arms, n_arms, deflt, &nd, &dfound);
	if (g->fail) {
		return;
	}
	if (cg_asm_const_fold(g, ctl, &konst)) {
		int fall = 0;

		g->n_mk = 0;
		if (switch_marks(g, arms, n_arms, &fall) && !fall) {
			for (i = 0; i < g->n_mk; i++) {
				BlccNode *m = g->mk[i];

				if (m->kind == BLCC_AST_CASE
				    && m->imm == konst) {
					sel = i;
					break;
				}
				if (m->kind == BLCC_AST_CASE_RANGE
				    && m->imm <= konst
				    && konst <= m->kids[0]->imm) {
					sel = i;
					break;
				}
			}
			if (sel == -1) {
				for (i = 0; i < g->n_mk; i++) {
					if (g->mk[i]->kind
					    == BLCC_AST_DEFAULT) {
						sel = i;
						break;
					}
				}
			}
			if (!switch_bare_decl(g, sel)) {
				SwCtx c;

				c.g = g;
				c.sel = sel;
				c.l_end = l_end;
				c.jmped = 0;
				c.past = 0;
				c.emit_later = 1;
				c.tail = 0;
				sw_walk(&c, arms, n_arms);
				if (!c.jmped) {
					cg_e(g, cg_fmt(g->c, "jmp %s", l_end));
				}
				g->n_loops--;
				if (g->fail) {
					return;
				}
				cg_line(g, cg_fmt(g->c, "%s:", l_end));
				return;
			}
		}
	}
	/* the shipped compare chain (byte-identical runtime leg).
	 * The marker map is populated ONLY on the constant-switch path
	 * above; a non-constant control (or a constant control whose
	 * marks fell back) reaches here with n_mk stale/empty and the
	 * chain silently vanishes. Re-flatten fresh — switch_marks
	 * records nested markers too, and `fall` only gates the
	 * constant-dispatch door, not the chain. */
	g->n_mk = 0;
	{
		int fall = 0;

		(void)switch_marks(g, arms, n_arms, &fall);
	}
	cg_val(g, ctl);
	if (g->fail) {
		return;
	}
	for (i = 0; i < g->n_mk; i++) {
		BlccNode *m = g->mk[i];
		const char *lab = cg_case_lbl(g, m);

		if (m->kind == BLCC_AST_CASE_RANGE) {
			const char *skip = cg_label(g, "rgskip");
			long b[2];
			const char *cc[2];
			int t;

			b[0] = m->imm;
			b[1] = m->kids[0]->imm;
			cc[0] = "jl";
			cc[1] = "jle";
			for (t = 0; t < 2; t++) {
				if (b[t] >= -2147483648L && b[t] < 2147483648L) {
					cg_e(g, cg_fmt(g->c, "cmpq $%ld, %%rax",
					    b[t]));
				} else {
					cg_e(g, cg_fmt(g->c,
					    "movabsq $%ld, %%rcx", b[t]));
					cg_e(g, "cmpq %rcx, %rax");
				}
				cg_e(g, cg_fmt(g->c, "%s %s", cc[t],
				    t == 0 ? skip : lab));
			}
			cg_line(g, cg_fmt(g->c, "%s:", skip));
			continue;
		}
		if (m->kind == BLCC_AST_DEFAULT) {
			continue;
		}
		if (m->imm >= -2147483648L && m->imm < 2147483648L) {
			cg_e(g, cg_fmt(g->c, "cmpq $%ld, %%rax", m->imm));
		} else {
			cg_e(g, cg_fmt(g->c, "movabsq $%ld, %%rcx", m->imm));
			cg_e(g, "cmpq %rcx, %rax");
		}
		cg_e(g, cg_fmt(g->c, "je %s", lab));
	}
	cg_e(g, dfound ? cg_fmt(g->c, "jmp %s", deflt[0])
	              : cg_fmt(g->c, "jmp %s", l_end));
	for (i = 0; i < n_arms && !g->fail; i++) {
		cg_stmt(g, arms[i]);
	}
	g->n_loops--;
	if (g->fail) {
		return;
	}
	cg_line(g, cg_fmt(g->c, "%s:", l_end));
}
