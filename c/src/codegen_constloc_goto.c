/*
 * c/src/codegen_constloc_goto.c — the constprop re-entry law for plain
 * goto/label bodies (era _w20d_survey + _w20d_snapshot/_w20d_join/
 * _w20d_bw_forget, M4 W20d D-E1 / W21c FIX-7; C port T11-pre86).
 *
 * A body whose only re-entry surface is plain Label/Goto pairs keeps the
 * last-write map: a forward goto snapshots the live map as an entry edge
 * of its label, the label joins the fall-through and every snapshot (a
 * value survives only when all edges agree), and a backward goto forgets
 * every name its [label, goto] span writes at the label head. Computed
 * goto, label address, label decl, asm goto, and duplicate or unresolved
 * labels refuse the whole body (tracking off).
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

static int lbl_index(BlccCodegen *g, const char *name)
{
	int i;
	for (i = 0; i < g->clo_nlbl; i++)
		if (!strcmp(g->clo_lbl[i], name)) return i;
	return -1;
}

static int lbl_add(BlccCodegen *g, const char *name, long ord)
{
	int i;
	if (name == 0 || lbl_index(g, name) >= 0) return 0; /* duplicate */
	if (g->clo_nlbl == g->clo_caplbl) {
		int nc = g->clo_caplbl ? g->clo_caplbl * 2 : 8;
		const char **nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		long *no = blcc_arena_alloc(&g->c->arena,
		    sizeof(long) * (size_t)nc);
		for (i = 0; i < g->clo_nlbl; i++) {
			nv[i] = g->clo_lbl[i];
			no[i] = g->clo_lbl_ord[i];
		}
		g->clo_lbl = nv; g->clo_lbl_ord = no; g->clo_caplbl = nc;
	}
	g->clo_lbl[g->clo_nlbl] = name;
	g->clo_lbl_ord[g->clo_nlbl] = ord;
	g->clo_nlbl++;
	return 1;
}

static void goto_add(BlccCodegen *g, BlccNode *n, const char *name, long ord)
{
	int i;
	if (g->clo_ngoto == g->clo_capgoto) {
		int nc = g->clo_capgoto ? g->clo_capgoto * 2 : 8;
		BlccNode **nn = blcc_arena_alloc(&g->c->arena,
		    sizeof(BlccNode *) * (size_t)nc);
		const char **nm = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		long *no = blcc_arena_alloc(&g->c->arena,
		    sizeof(long) * (size_t)nc);
		for (i = 0; i < g->clo_ngoto; i++) {
			nn[i] = g->clo_goto[i];
			nm[i] = g->clo_goto_nm[i];
			no[i] = g->clo_goto_ord[i];
		}
		g->clo_goto = nn; g->clo_goto_nm = nm;
		g->clo_goto_ord = no; g->clo_capgoto = nc;
	}
	g->clo_goto[g->clo_ngoto] = n;
	g->clo_goto_nm[g->clo_ngoto] = name;
	g->clo_goto_ord[g->clo_ngoto] = ord;
	g->clo_ngoto++;
}

static void bw_add(BlccCodegen *g, int li, const char *nm)
{
	int i;
	for (i = 0; i < g->clo_bw_n[li]; i++)
		if (!strcmp(g->clo_bw[li][i], nm)) return;
	if (g->clo_bw_n[li] == g->clo_bw_cap[li]) {
		int nc = g->clo_bw_cap[li] ? g->clo_bw_cap[li] * 2 : 8;
		const char **nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		for (i = 0; i < g->clo_bw_n[li]; i++) nv[i] = g->clo_bw[li][i];
		g->clo_bw[li] = nv; g->clo_bw_cap[li] = nc;
	}
	g->clo_bw[li][g->clo_bw_n[li]++] = nm;
}

static long seq_counter;
static int survey_bad;

static void survey_walk(BlccCodegen *g, BlccNode *n)
{
	long i;
	if (n == 0 || survey_bad) return;
	seq_counter++;
	switch (n->kind) {
	case BLCC_AST_COMPUTED_GOTO: case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_LABEL_DECL:
		survey_bad = 1; return;
	case BLCC_AST_ASM_STMT:
		if (n->imm & 2) { survey_bad = 1; return; }
		break;
	case BLCC_AST_LABEL:
		if (!lbl_add(g, n->text, seq_counter)) survey_bad = 1;
		break;
	case BLCC_AST_GOTO:
		goto_add(g, n, n->text, seq_counter);
		break;
	default: break;
	}
	for (i = 0; i < n->n_kids; i++) survey_walk(g, n->kids[i]);
}

/* Second pass: collect the names each backward edge's [label, goto]
 * region writes. Unioning the direct writes of every node in the span is
 * the era _w20_written union over the region (one write law). */
static void survey_bw_walk(BlccCodegen *g, BlccNode *n)
{
	long i;
	int j;
	if (n == 0) return;
	seq_counter++;
	for (j = 0; j < g->clo_ngoto; j++) {
		int li = lbl_index(g, g->clo_goto_nm[j]);
		const char *nm;
		if (li < 0) continue;
		if (g->clo_goto_ord[j] > g->clo_lbl_ord[li]
		    && seq_counter > g->clo_lbl_ord[li]
		    && seq_counter <= g->clo_goto_ord[j]) {
			nm = cg_constloc_write_name(n);
			if (nm != 0) bw_add(g, li, nm);
		}
	}
	for (i = 0; i < n->n_kids; i++) survey_bw_walk(g, n->kids[i]);
}

int cg_constloc_survey(BlccCodegen *g, BlccNode *body)
{
	int i, j;
	if (body == 0) return 0;
	seq_counter = 0;
	survey_bad = 0;
	survey_walk(g, body);
	if (survey_bad || g->clo_nlbl == 0) return 0;
	for (j = 0; j < g->clo_ngoto; j++)
		if (lbl_index(g, g->clo_goto_nm[j]) < 0) return 0;
	g->clo_bw = blcc_arena_alloc(&g->c->arena,
	    sizeof(char **) * (size_t)g->clo_nlbl);
	g->clo_bw_n = blcc_arena_alloc(&g->c->arena,
	    sizeof(int) * (size_t)g->clo_nlbl);
	g->clo_bw_cap = blcc_arena_alloc(&g->c->arena,
	    sizeof(int) * (size_t)g->clo_nlbl);
	for (i = 0; i < g->clo_nlbl; i++) {
		g->clo_bw[i] = 0; g->clo_bw_n[i] = 0; g->clo_bw_cap[i] = 0;
	}
	seq_counter = 0;
	survey_bw_walk(g, body);
	return 1;
}

void cg_constloc_on_goto(BlccCodegen *g, BlccNode *n)
{
	int li, i, j, start;
	if (!g->constloc_on || n->text == 0) return;
	li = lbl_index(g, n->text);
	if (li < 0) return;
	/* forward only: goto order < label order */
	for (j = 0; j < g->clo_ngoto; j++)
		if (g->clo_goto[j] == n
		    && g->clo_goto_ord[j] < g->clo_lbl_ord[li])
			break;
	if (j == g->clo_ngoto) return; /* backward: carries nothing */
	start = g->clo_jent_n[li];
	if (start + g->n_clo > g->clo_jent_cap[li]) {
		int nc = g->clo_jent_cap[li] ? g->clo_jent_cap[li] * 2 : 32;
		while (start + g->n_clo > nc) nc *= 2;
		{
			BlccCloEnt *nv = blcc_arena_alloc(&g->c->arena,
			    sizeof(BlccCloEnt) * (size_t)nc);
			int k;
			for (k = 0; k < start; k++)
				nv[k] = g->clo_jent[li][k];
			g->clo_jent[li] = nv; g->clo_jent_cap[li] = nc;
		}
	}
	for (i = 0; i < g->n_clo; i++) {
		g->clo_jent[li][start + i].nm = g->clo_name[i];
		g->clo_jent[li][start + i].v = g->clo_val[i];
	}
	g->clo_jent_n[li] = start + g->n_clo;
	g->clo_jsnap[li]++;
}

void cg_constloc_on_label(BlccCodegen *g, BlccNode *n)
{
	int li, i, k, bad;
	if (!g->constloc_on || n->text == 0) return;
	li = lbl_index(g, n->text);
	if (li < 0) return;
	/* join: a name survives only when the fall-through and every
	 * forward-goto snapshot agree on its value */
	if (g->clo_jsnap[li] > 0) {
		for (i = g->n_clo - 1; i >= 0; i--) {
			const char *nm = g->clo_name[i];
			long v = g->clo_val[i];
			int cnt = 0, other = 0, m;

			bad = 0;
			for (m = 0; m < g->clo_jent_n[li]; m++)
				if (!strcmp(g->clo_jent[li][m].nm, nm)) {
					cnt++;
					if (g->clo_jent[li][m].v != v)
						other = 1;
				}
			if (other || cnt < g->clo_jsnap[li]) bad = 1;
			if (bad) {
				for (k = i; k + 1 < g->n_clo; k++) {
					g->clo_name[k] = g->clo_name[k + 1];
					g->clo_val[k] = g->clo_val[k + 1];
				}
				g->n_clo--;
			}
		}
	}
	/* backward-edge head: forget every name the [label, goto] span
	 * writes (era _w20d_bw_forget) */
	for (i = 0; i < g->clo_bw_n[li]; i++)
		cg_constloc_forget_name(g, g->clo_bw[li][i]);
}
