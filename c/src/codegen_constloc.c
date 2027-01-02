/*
 * c/src/codegen_constloc.c — the last-write constprop map (era
 * _const_loc, M4 W20 DCE-1 ROOT-3; C port, T11-pre69). Conservative
 * subset of the oracle law: a body carrying ANY re-entry surface
 * (goto / computed goto / label / label decl / label addr / asm stmt)
 * refuses tracking wholesale, as the oracle's first law did; forward-
 * goto joins and asm-name granularity are NOT ported (refusing is
 * sound, only less folding). Recorded values are re-interned through
 * the local's declared width/signedness (blcc_wrapw, the ONE wrap
 * law); any Cast in the recorded subtree refuses (the oracle's
 * W20b narrowing law). Every statement in a sequence forgets the names
 * its subtree writes before emission and forgets (or records, for a
 * plain store) after; a FOLDED IF reads only its surviving arm (era
 * _w20_deadarm_view), so a write in the deleted arm never erases the
 * recorded value and its post-forget is skipped.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern size_t strlen(const char *s);

static int has_cast(BlccNode *n)
{
	long i;
	if (n == 0) return 0;
	if (n->kind == BLCC_AST_CAST) return 1;
	for (i = 0; i < n->n_kids; i++) if (has_cast(n->kids[i])) return 1;
	return 0;
}

static void nt_add(BlccCodegen *g, const char *name)
{
	int i;
	if (name == 0) return;
	for (i = 0; i < g->n_nto; i++) if (!strcmp(g->clo_nt[i], name)) return;
	if (g->n_nto == g->cap_nto) {
		int nc = g->cap_nto ? g->cap_nto * 2 : 32;
		const char **nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		int j;
		for (j = 0; j < g->n_nto; j++) nv[j] = g->clo_nt[j];
		g->clo_nt = nv; g->cap_nto = nc;
	}
	g->clo_nt[g->n_nto++] = name;
}

static int nt_has(BlccCodegen *g, const char *name)
{
	int i;
	for (i = 0; i < g->n_nto; i++) if (!strcmp(g->clo_nt[i], name)) return 1;
	return 0;
}

static long clo_scan_order;
static void collect_idents(BlccCodegen *g, BlccNode *n)
{
	long i;
	if (n == 0) return;
	if (n->kind == BLCC_AST_IDENT) nt_add(g, n->text);
	for (i = 0; i < n->n_kids; i++) collect_idents(g, n->kids[i]);
}

static void scan_never(BlccCodegen *g, BlccNode *n)
{
	long i;
	if (n == 0) return;
	clo_scan_order++;
	switch (n->kind) {
	case BLCC_AST_GOTO: case BLCC_AST_COMPUTED_GOTO:
	case BLCC_AST_LABEL: case BLCC_AST_LABEL_DECL:
	case BLCC_AST_LABEL_ADDR: case BLCC_AST_ASM_STMT:
		g->constloc_on = 0; break;
	case BLCC_AST_UNARY:
		if (n->text && !strcmp(n->text, "&") && n->n_kids > 0
		    && n->kids[0]->kind == BLCC_AST_IDENT)
			nt_add(g, n->kids[0]->text);
		break;
	case BLCC_AST_VAR_DECL:
		if (cg_attr_has(n, "asm_bind")) nt_add(g, n->text);
		/* qualified type node: kids[0] is QUALIFIED with text */
		if (n->n_kids > 0 && n->kids[0]->kind == BLCC_AST_QUALIFIED
		    && n->kids[0]->text
		    && (!strcmp(n->kids[0]->text, "volatile")
		        || !strcmp(n->kids[0]->text, "restrict")))
			nt_add(g, n->text);
		break;
	default: break;
	}
	for (i = 0; i < n->n_kids; i++) scan_never(g, n->kids[i]);
}

void cg_constloc_init(BlccCodegen *g, BlccNode *fd)
{
	int i, j;
	g->constloc_on = 1;
	g->n_clo = 0; g->n_nto = 0;
	g->clo_nlbl = 0; g->clo_ngoto = 0;
	clo_scan_order = 0;
	if (fd != 0 && fd->n_kids > 0)
		scan_never(g, fd->kids[fd->n_kids - 1]);
	if (g->clo_nlbl > 0) {
		g->clo_lbl_bwd = blcc_arena_alloc(&g->c->arena,
		    sizeof(int) * (size_t)g->clo_nlbl);
		g->clo_jsnap = blcc_arena_alloc(&g->c->arena,
		    sizeof(int) * (size_t)g->clo_nlbl);
		g->clo_jent = blcc_arena_alloc(&g->c->arena,
		    sizeof(void *) * (size_t)g->clo_nlbl);
		g->clo_jent_n = blcc_arena_alloc(&g->c->arena,
		    sizeof(int) * (size_t)g->clo_nlbl);
		g->clo_jent_cap = blcc_arena_alloc(&g->c->arena,
		    sizeof(int) * (size_t)g->clo_nlbl);
		g->clo_jsnap_off = blcc_arena_alloc(&g->c->arena,
		    sizeof(int *) * (size_t)g->clo_nlbl);
		for (i = 0; i < g->clo_nlbl; i++) {
			g->clo_lbl_bwd[i] = 0; g->clo_jsnap[i] = 0;
			g->clo_jent[i] = 0; g->clo_jent_n[i] = 0;
			g->clo_jent_cap[i] = 0; g->clo_jsnap_off[i] = 0;
		}
		for (j = 0; j < g->clo_ngoto; j++) {
			for (i = 0; i < g->clo_nlbl; i++)
				if (!strcmp(g->clo_lbl[i], g->clo_goto_nm[j])
				    && g->clo_goto_ord[j] > g->clo_lbl_ord[i])
					g->clo_lbl_bwd[i] = 1;
		}
	}
}

static int clo_lbl_index(BlccCodegen *g, const char *name)
{
	int i;
	for (i = 0; i < g->clo_nlbl; i++)
		if (!strcmp(g->clo_lbl[i], name)) return i;
	return -1;
}

void cg_constloc_on_goto(BlccCodegen *g, BlccNode *n)
{
	int li, i, j, start;
	if (!g->constloc_on || n->text == 0) return;
	li = clo_lbl_index(g, n->text);
	if (li < 0) return;
	/* forward only: goto order < label order */
	for (j = 0; j < g->clo_ngoto; j++)
		if (g->clo_goto[j] == n && g->clo_goto_ord[j] < g->clo_lbl_ord[li])
			break;
	if (j == g->clo_ngoto) return; /* backward: carries nothing */
	start = g->clo_jent_n[li];
	if (start + g->n_clo > g->clo_jent_cap[li]) {
		int nc = g->clo_jent_cap[li] ? g->clo_jent_cap[li] * 2 : 32;
		while (start + g->n_clo > nc) nc *= 2;
		{
			BlccCloEnt *nv =
			    blcc_arena_alloc(&g->c->arena,
				sizeof(BlccCloEnt) * (size_t)nc);
			int k;
			for (k = 0; k < start; k++) nv[k] = g->clo_jent[li][k];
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
	li = clo_lbl_index(g, n->text);
	if (li < 0) return;
	if (g->clo_lbl_bwd[li]) { /* backward-edge head: forget all (bw law) */
		g->n_clo = 0; return;
	}
	if (g->clo_jsnap[li] == 0) return;
	/* keep a name only if every snapshot and the fall-through agree */
	for (i = g->n_clo - 1; i >= 0; i--) {
		const char *nm = g->clo_name[i]; long v = g->clo_val[i];
		bad = 0;
		/* snapshots are contiguous runs; without offsets we check
		 * membership: require nm=v in at least one run per snap.
		 * Simplest sound check: nm must appear with v in the
		 * entry set of EACH snapshot — recompute via counts:
		 * use total occurrences >= nsnaps with all values v. */
		{
			int cnt = 0, other = 0, m;
			for (m = 0; m < g->clo_jent_n[li]; m++)
				if (!strcmp(g->clo_jent[li][m].nm, nm)) {
					cnt++;
					if (g->clo_jent[li][m].v != v) other = 1;
				}
			if (other || cnt < g->clo_jsnap[li]) bad = 1;
		}
		if (bad) {
			for (k = i; k + 1 < g->n_clo; k++) {
				g->clo_name[k] = g->clo_name[k + 1];
				g->clo_val[k] = g->clo_val[k + 1];
			}
			g->n_clo--;
		}
	}
}

int cg_constloc_lookup(BlccCodegen *g, const char *name, long *k)
{
	int i;
	if (!g->constloc_on || nt_has(g, name)) return 0;
	for (i = 0; i < g->n_clo; i++)
		if (!strcmp(g->clo_name[i], name)) { *k = g->clo_val[i]; return 1; }
	return 0;
}

static void cl_forget_name(BlccCodegen *g, const char *name)
{
	int i, j;
	for (i = 0; i < g->n_clo; i++)
		if (!strcmp(g->clo_name[i], name)) {
			for (j = i; j + 1 < g->n_clo; j++) {
				g->clo_name[j] = g->clo_name[j + 1];
				g->clo_val[j] = g->clo_val[j + 1];
			}
			g->n_clo--;
			return;
		}
}

void cg_constloc_forget_written(BlccCodegen *g, BlccNode *n)
{
	long i;
	if (!g->constloc_on || n == 0) return;
	switch (n->kind) {
	case BLCC_AST_ASSIGN: case BLCC_AST_ASSIGN_OP:
		if (n->n_kids > 0 && n->kids[0]->kind == BLCC_AST_IDENT)
			cl_forget_name(g, n->kids[0]->text);
		break;
	case BLCC_AST_INCDEC:
		if (n->n_kids > 0 && n->kids[0]->kind == BLCC_AST_IDENT)
			cl_forget_name(g, n->kids[0]->text);
		break;
	case BLCC_AST_UNARY:
		if (n->text && !strcmp(n->text, "&") && n->n_kids > 0
		    && n->kids[0]->kind == BLCC_AST_IDENT)
			cl_forget_name(g, n->kids[0]->text);
		break;
	case BLCC_AST_VAR_DECL:
		cl_forget_name(g, n->text); break;
	default: break;
	}
	for (i = 0; i < n->n_kids; i++)
		cg_constloc_forget_written(g, n->kids[i]);
}

static void cl_record(BlccCodegen *g, const char *name, long val,
    BlccNode *at)
{
	const BlccLoc *loc = cg_loc_find(g, name);
	long sz, wbits;
	int sgn, i;
	(void)at;
	if (!g->constloc_on || nt_has(g, name) || loc == 0) return;
	sz = cg_size(g, cg_decay(g, loc->ty), at);
	if (sz <= 0) return;
	wbits = 8 * (int)sz;
	if (wbits > 64) wbits = 64;
	sgn = !blcc_ty_is_unsigned(cg_decay(g, loc->ty));
	val = (long)blcc_wrapw((BlccI128)val, wbits, sgn);
	for (i = 0; i < g->n_clo; i++)
		if (!strcmp(g->clo_name[i], name)) { g->clo_val[i] = val; return; }
	if (g->n_clo == g->cap_clo) {
		int nc = g->cap_clo ? g->cap_clo * 2 : 32;
		const char **nn = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		long *vv = blcc_arena_alloc(&g->c->arena,
		    sizeof(long) * (size_t)nc);
		for (i = 0; i < g->n_clo; i++) { nn[i] = g->clo_name[i]; vv[i] = g->clo_val[i]; }
		g->clo_name = nn; g->clo_val = vv; g->cap_clo = nc;
	}
	g->clo_name[g->n_clo] = name; g->clo_val[g->n_clo++] = val;
}

/* T11-pre78-r2: seed a spliced param's constant caller arg under its
 * renamed binding, so fold_expr_d sees the constant the oracle
 * substituted at the splice site. Caller (cg_inl_splice) restores
 * n_clo on splice exit, so the seed never leaks into the caller. */
void cg_constloc_seed(BlccCodegen *g, const char *name, long val, BlccNode *at)
{
	cl_record(g, name, val, at);
}

/* era _w20_deadarm_view: an IF whose condition folds at the ONE
 * dead-branch entry executes only its surviving arm, so the pre-forget
 * must not read the deleted arm's writes; the post-forget is skipped
 * for the same reason (the surviving arm's records ride). A fold that
 * refuses returns the whole statement, keeping the shipped forget. */
static int clo_folded_if(BlccCodegen *g, BlccNode *n, BlccNode **keep)
{
	long k;
	BlccNode *kp, *dr;
	if (n->kind != BLCC_AST_IF || n->n_kids < 2) return 0;
	if (!cg_asm_const_fold(g, n->kids[0], &k)) return 0;
	kp = k != 0 ? n->kids[1] : (n->n_kids > 2 ? n->kids[2] : 0);
	dr = k != 0 ? (n->n_kids > 2 ? n->kids[2] : 0) : n->kids[1];
	if (!cg_fold_ok(g, kp, dr)) return 0;
	*keep = kp;
	return 1;
}

static int clo_cond(BlccNode *n)
{
	return n->kind == BLCC_AST_IF || n->kind == BLCC_AST_WHILE
	    || n->kind == BLCC_AST_DO_WHILE || n->kind == BLCC_AST_FOR
	    || n->kind == BLCC_AST_SWITCH;
}

/* The bracket runs at SEQUENCE positions only (era _stmt_seq), so a
 * bare single-statement arm (cg_if keep / loop body) is emitted without
 * pre/post, exactly as the oracle's _stmt(arm) call does. */
void cg_constloc_before(BlccCodegen *g, BlccNode *n)
{
	BlccNode *keep;
	if (!g->constloc_on) return;
	if (clo_folded_if(g, n, &keep))
		cg_constloc_forget_written(g, keep != 0 ? keep : n->kids[0]);
	else
		cg_constloc_forget_written(g, n);
}

void cg_constloc_after(BlccCodegen *g, BlccNode *n)
{
	BlccNode *keep;
	if (!g->constloc_on) return;
	if (clo_cond(n)) {
		if (clo_folded_if(g, n, &keep)) return;
		cg_constloc_forget_written(g, n);
		return;
	}
	cg_constloc_record(g, n);
}

void cg_constloc_record(BlccCodegen *g, BlccNode *n)
{
	long v;
	if (!g->constloc_on || n == 0) return;
	if (n->kind == BLCC_AST_VAR_DECL) {
		if (n->n_kids > 1 && n->text && n->text[0] != '\0'
		    && !has_cast(n->kids[1])
		    && cg_asm_const_fold(g, n->kids[1], &v))
			cl_record(g, n->text, v, n);
		return;
	}
	if (n->kind != BLCC_AST_EXPR_STMT || n->n_kids == 0) return;
	{
		BlccNode *e = n->kids[0];
		if (e->kind == BLCC_AST_ASSIGN && e->n_kids >= 2
		    && e->kids[0]->kind == BLCC_AST_IDENT
		    && !has_cast(e->kids[1]) && cg_asm_const_fold(g, e->kids[1], &v))
			cl_record(g, e->kids[0]->text, v, e);
		else if (e->kind == BLCC_AST_ASSIGN_OP && e->n_kids >= 2
		    && e->kids[0]->kind == BLCC_AST_IDENT && e->text
		    && strlen(e->text) >= 2 && e->text[strlen(e->text) - 1] == '='
		    && !has_cast(e->kids[1]) && cg_asm_const_fold(g, e->kids[1], &v)) {
			long cur;
			const char *op = e->text;
			long nv;
			if (!cg_constloc_lookup(g, e->kids[0]->text, &cur)) return;
			if (!strcmp(op, "+=")) nv = cur + v;
			else if (!strcmp(op, "-=")) nv = cur - v;
			else if (!strcmp(op, "*=")) nv = cur * v;
			else if (!strcmp(op, "/=")) { if (!v) return; nv = cur / v; }
			else if (!strcmp(op, "%=")) { if (!v) return; nv = cur % v; }
			else if (!strcmp(op, "&=")) nv = cur & v;
			else if (!strcmp(op, "|=")) nv = cur | v;
			else if (!strcmp(op, "^=")) nv = cur ^ v;
			else if (!strcmp(op, "<<=")) nv = cur << v;
			else if (!strcmp(op, ">>=")) nv = cur >> v;
			else return;
			cl_record(g, e->kids[0]->text, nv, e);
		}
	}
}
