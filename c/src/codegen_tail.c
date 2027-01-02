/*
 * LINES reason (T6b): the label prepass and the control arms share the
 * per-function label state (lm/ldef/ldp/used) — one era seam.
 * c/src/codegen_tail.c — the label/jump face, the M6o fold law, the
 * runtime-control arms and the Return door of CODEGEN-TEXT (DESIGN-v2
 * §3; MC 13792 phase 2 / card 13857, T6b). Ports codegen_core.py
 * _collect_labels (382-501: the M2-C1 `.L<fn>_<name>_<k>` names, the
 * §2.5 flat scope, the M6h TU-level collision bump, the W-S group
 * scoping with its `_se_defs` inert-for-T6b map, the §2.4d depth
 * record), _label_ref (620-656), _fn_lref/_fold_unsafe/_fold_ok
 * (types/_fold_unsafe.py + codegen/fold_ok.py — the M6o label-
 * reference view), the sigs table (the era _collect/2800 entry), the
 * If/While/DoWhile/For runtime arms over the ported condition shapes,
 * and the Return door (2662-2695, the tail epilogue hand-off). The
 * general expression arms ride T7 — CENSUS: .tmp/T6b-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* ---- era _what (types/what.py): the §8 literal-naming face --------- */

const char *cg_what(BlccNode *n)
{
	switch (n->kind) {
	case BLCC_AST_IDENT:
		return n->text != 0 ? n->text : "construct";
	case BLCC_AST_BUILTIN_TYPE:
		return n->text != 0 ? n->text : "construct";
	case BLCC_AST_QUALIFIED:
		return n->n_kids >= 1 ? cg_what(n->kids[0]) : "construct";
	case BLCC_AST_PTR_TYPE:
		return "pointer";
	case BLCC_AST_ARRAY_TYPE:
		return "array";
	case BLCC_AST_FUNC_TYPE:
		return "function";
	case BLCC_AST_UNARY:
	case BLCC_AST_BINARY: {
		static char slot[4][64];
		static int rot;
		char *buf = slot[rot & 3];
		int i = 0;
		const char *src = n->text != 0 ? n->text : "";

		rot++;
		while (src[i] != 0 && i < 40) {
			buf[i] = src[i];
			i++;
		}
		buf[i++] = ' ';
		buf[i++] = 'e'; buf[i++] = 'x'; buf[i++] = 'p';
		buf[i++] = 'r'; buf[i++] = 'e'; buf[i++] = 's';
		buf[i++] = 's'; buf[i++] = 'i'; buf[i++] = 'o';
		buf[i++] = 'n'; buf[i] = 0;
		return buf;
	}
	case BLCC_AST_INIT_LIST:
		return "{";
	case BLCC_AST_STRUCT_TYPE: {
		static char slot[4][64];
		static int rot;
		char *buf = slot[rot & 3];
		int i = 0;
		const char *tag = n->text != 0 ? n->text : "";

		rot++;
		buf[0] = 's'; buf[1] = 't'; buf[2] = 'r'; buf[3] = 'u';
		buf[4] = 'c'; buf[5] = 't'; buf[6] = ' ';
		i = 7;
		while (tag[i - 7] != 0 && i < 60) {
			buf[i] = tag[i - 7];
			i++;
		}
		buf[i] = 0;
		return buf;
	}
	case BLCC_AST_INT_LIT:
		return "integer literal";
	case BLCC_AST_CHAR_LIT:
		return "char literal";
	case BLCC_AST_FLOAT_LIT:
		return "floating literal";
	case BLCC_AST_STR_LIT:
		return "string literal";
	case BLCC_AST_LABEL_ADDR:
		return "&&label";
	case BLCC_AST_STMT_EXPR:
		return "statement expression";
	case BLCC_AST_CALL:
		return "call expression";
	case BLCC_AST_CAST:
		return "cast expression";
	case BLCC_AST_SIZEOF:
		return "sizeof expression";
	case BLCC_AST_ALIGNOF:
		return "alignof expression";
	case BLCC_AST_COND:
		return "conditional expression";
	case BLCC_AST_COMMA:
		return "comma expression";
	default:
		return "construct";
	}
}

/* ---- the sigs table (era self.sigs: first registration order, the
 * LAST registration for a name answers — file scope is declaration
 * order, a block-scope re-decl overwrites) -------------------------- */

void cg_sig_add(BlccCodegen *g, BlccNode *fd)
{
	int i;

	for (i = 0; i < g->n_sig; i++) {
		if (strcmp(g->sig_name[i], fd->text) == 0) {
			/* era funcs table keeps the DEFINITION: a later
			 * bodyless redeclaration (e.g. `static inline`
			 * then an extern prototype) must not hide the
			 * body from the inline pass / call law. */
			if ((g->sig_fd[i]->imm & (1L << 4)) != 0
			    && (fd->imm & (1L << 4)) == 0) {
				return;
			}
			g->sig_fd[i] = fd; /* era: last write wins */
			return;
		}
	}
	if (g->n_sig == g->cap_sig) {
		int nc = g->cap_sig ? g->cap_sig * 2 : 16;
		BlccNode **nf = blcc_arena_alloc(&g->c->arena,
		    sizeof(BlccNode *) * (size_t)nc);
		const char **nn = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		int k;

		if (nf == 0 || nn == 0) {
			return;
		}
		for (k = 0; k < g->n_sig; k++) {
			nf[k] = g->sig_fd[k];
			nn[k] = g->sig_name[k];
		}
		g->sig_fd = nf;
		g->sig_name = nn;
		g->cap_sig = nc;
	}
	g->sig_fd[g->n_sig] = fd;
	g->sig_name[g->n_sig] = fd->text;
	g->n_sig++;
	g->nc_gen++; /* T11-pre37: name memo */
}

BlccNode *cg_sig_get(BlccCodegen *g, const char *name)
{
	int i;
	long v;

	if (cg_nc_get(g, name, 1, &v))
		return (BlccNode *)v;
	for (i = 0; i < g->n_sig; i++) {
		if (strcmp(g->sig_name[i], name) == 0) {
			cg_nc_put(g, name, 1, (long)g->sig_fd[i]);
			return g->sig_fd[i];
		}
	}
	cg_nc_put(g, name, 1, 0);
	return 0;
}

/* ---- era label_ref_counts: the per-function NAME→use view ---------- */

static void fr_count(BlccCodegen *g, const char *name)
{
	int i;

	for (i = 0; i < g->n_fr; i++) {
		if (strcmp(g->fr_name[i], name) == 0) {
			g->fr_cnt[i]++;
			return;
		}
	}
	if (g->n_fr >= 64) {
		return; /* corpus law: label universes stay small (T7) */
	}
	g->fr_name[g->n_fr] = name;
	g->fr_cnt[g->n_fr] = 1;
	g->n_fr++;
}

/* era walk order is a field-stack; counts are order-free, so the
 * generic kids scan is the exact mirror (C has no AsmStmt nodes: the
 * parser never builds them — census). */
static void fr_walk(BlccCodegen *g, BlccNode *n)
{
	long i;

	if (n == 0) {
		return;
	}
	if (n->kind == BLCC_AST_GOTO || n->kind == BLCC_AST_LABEL_ADDR) {
		if (n->text != 0) {
			fr_count(g, n->text);
		}
	}
	for (i = 0; i < n->n_kids; i++) {
		fr_walk(g, n->kids[i]);
	}
}

void cg_fn_refs(BlccCodegen *g)
{
	g->n_fr = 0;
	fr_walk(g, g->fd->kids[g->fd->n_kids - 1]);
}

/* ---- era _collect_labels (382-501) --------------------------------- */

/* era `out` map: ROOT labels only (a group def rides the era _se_defs
 * overlay — inert for T6b: statement-expressions EMIT at T7). The
 * kcount universe and the M6h used-set are GLOBAL across scopes. */
static void lm_add(BlccCodegen *g, const char *name, const char *asm_,
    long depth)
{
	int i;

	for (i = 0; i < g->n_lm; i++) {
		if (strcmp(g->lm_name[i], name) == 0) {
			if (depth < g->lm_depth[i]) {
				g->lm_depth[i] = depth;
			}
			return;
		}
	}
	if (g->n_lm == g->cap_lm) {
		int nc = g->cap_lm ? g->cap_lm * 2 : 16;
		const char **nm = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		const char **ab = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		long *dp = blcc_arena_alloc(&g->c->arena,
		    sizeof(long) * (size_t)nc);
		int k;

		if (nm == 0 || ab == 0 || dp == 0) {
			return;
		}
		for (k = 0; k < g->n_lm; k++) {
			nm[k] = g->lm_name[k];
			ab[k] = g->lm_asm[k];
			dp[k] = g->lm_depth[k];
		}
		g->lm_name = nm;
		g->lm_asm = ab;
		g->lm_depth = dp;
		g->cap_lm = nc;
	}
	g->lm_name[g->n_lm] = name;
	g->lm_asm[g->n_lm] = asm_;
	g->lm_depth[g->n_lm] = depth;
	g->n_lm++;
}

/* era dups dict: keyed (scope, name) — a group may re-define a root
 * name and two groups may share one (W-S l11/l13); a repeat INSIDE one
 * scope LOUDs. */
static int ldef_dup(BlccCodegen *g, BlccNode *scope, const char *name)
{
	int i;

	for (i = 0; i < g->n_ld; i++) {
		if (g->ldef_sc[i] == scope && strcmp(g->ldef_nm[i], name) == 0) {
			return 1;
		}
	}
	return 0;
}

/* era kcount: next k for the name = max used k + 1 (the M6h collision
 * bump writes back into kcount, so the bumped base rides the NEXT
 * definition — the ldef vector carries every used k). */
static long ldef_next_k(BlccCodegen *g, const char *name)
{
	long best = -1;
	int i;

	for (i = 0; i < g->n_ld; i++) {
		if (strcmp(g->ldef_nm[i], name) == 0 && g->ldef_k[i] > best) {
			best = g->ldef_k[i];
		}
	}
	return best + 1;
}

/* era _lbl_depth: MIN definition depth per name, recorded for EVERY
 * definition (root and group). The §2.4d door in _label_ref consults
 * it; a name defined ONLY in groups never enters the root use map and
 * answers the era "used but not defined" LOUD first. */
static void depth_add(BlccCodegen *g, const char *name, long depth)
{
	int i;

	for (i = 0; i < g->n_ldp; i++) {
		if (strcmp(g->ldp_name[i], name) == 0) {
			if (depth < g->ldp_depth[i]) {
				g->ldp_depth[i] = depth;
			}
			return;
		}
	}
	if (g->n_ldp < 256) {
		g->ldp_name[g->n_ldp] = name;
		g->ldp_depth[g->n_ldp] = depth;
		g->n_ldp++;
	}
}

static long lm_depth_of(BlccCodegen *g, const char *name)
{
	int i;

	for (i = 0; i < g->n_ldp; i++) {
		if (strcmp(g->ldp_name[i], name) == 0) {
			return g->ldp_depth[i];
		}
	}
	return 0;
}

static void lbl_define(BlccCodegen *g, BlccNode *s, BlccNode *scope,
    long depth)
{
	long k;
	const char *asm_ = "";
	int i;

	if (g->n_ld >= 256) {
		cg_ice(g, "label universe > 256 (T7)");
		return;
	}
	for (k = ldef_next_k(g, s->text);; k++) {
		int used = 0;

		asm_ = cg_fmt(g->c, ".L%s_%s_%ld", g->fd->text, s->text, k);
		for (i = 0; i < g->n_lu; i++) {
			if (strcmp(g->lbl_used[i], asm_) == 0) {
				used = 1;
				break;
			}
		}
		if (!used) {
			break;
		}
	}
	cg_vec_add(g->c, &g->lbl_used, &g->n_lu, &g->cap_lu, asm_);
	g->ldef_sc[g->n_ld] = scope;
	g->ldef_nm[g->n_ld] = s->text;
	g->ldef_k[g->n_ld] = k;
	g->ldef_asm[g->n_ld] = asm_;
	g->n_ld++;
	depth_add(g, s->text, depth);
	if (scope == 0) {
		lm_add(g, s->text, asm_, depth);
	}
}

static void lbl_walk(BlccCodegen *g, BlccNode *n, long depth,
                     BlccNode *scope)
{
	long i;

	if (n == 0) {
		return;
	}
	if (n->kind == BLCC_AST_LABEL) {
		if (ldef_dup(g, scope, n->text)) {
			if (g->lbl_quiet) {
				if (n->n_kids > 0) {
					lbl_walk(g, n->kids[0], depth, scope);
				}
				return;
			}
			cg_err(g, n, "sema", n->text,
			    cg_fmt(g->c, "duplicate label '%s' in one function "
			        "(\xc2\xa7" "2.5 \xe2\x80\x94 flat function-wide "
			        "namespace)", n->text));
			return;
		}
		lbl_define(g, n, scope, depth);
		if (g->fail) {
			return;
		}
		lbl_walk(g, n->kids[0], depth, scope);
		return;
	}
	if (n->kind == BLCC_AST_STMT_EXPR) {
		/* a group owns a scope: children walk one level deeper,
		 * in the group's OWN scope (W-S/M4 W-U) */
		for (i = 0; i < n->n_kids; i++) {
			lbl_walk(g, n->kids[i], depth + 1, n);
		}
		return;
	}
	for (i = 0; i < n->n_kids; i++) {
		lbl_walk(g, n->kids[i], depth, scope);
	}
}

/* Append (no reset) the labels of `body` at base depth: spliced
 * callee bodies register their defs here so cg_label_ref resolves
 * &&refs inside the splice (era _inl_scoped law). Duplicate mints
 * (asm-goto targets, repeat splices) are quiet — already minted. */
void cg_walk_labels(BlccCodegen *g, BlccNode *body, long base_depth)
{
	long i;
	int saved_quiet = g->lbl_quiet;

	g->lbl_quiet = 1;
	for (i = 0; i < body->n_kids; i++) {
		lbl_walk(g, body->kids[i], base_depth, 0);
	}
	g->lbl_quiet = saved_quiet;
}

void cg_collect_labels(BlccCodegen *g)
{
	g->n_lm = 0;
	g->n_ld = 0;
	cg_walk_labels(g, g->fd->kids[g->fd->n_kids - 1], 0);
}

/* era _se_run overlay: push/pop the active statement-expression
 * group so cg_label_ref resolves group-local definitions first.
 * era _se_run also saves/restores fn.locals: a group's locals die
 * at its boundary (the same scope law as a Compound block), so a
 * later lookup of a shadowed name must find the outer binding. */
void cg_se_enter(BlccCodegen *g, BlccNode *n)
{
	if (g->n_se < 16) {
		g->se_loc[g->n_se] = g->n_loc;
		g->se_stack[g->n_se++] = n;
	} else {
		g->se_skip++;
	}
}

void cg_se_leave(BlccCodegen *g)
{
	if (g->se_skip > 0) {
		g->se_skip--;
	} else if (g->n_se > 0) {
		g->n_se--;
		g->n_loc = g->se_loc[g->n_se]; /* scope: names die, slots STAY */
	}
}

/* era _label_ref (620-656): innermost active group first (its own
 * definition, via the ldef vector), then the root map; the §2.4d
 * jump-INTO reject keys on min definition depth vs current depth. */
const char *cg_label_ref(BlccCodegen *g, BlccNode *at, const char *name)
{
	int i, s;

	/* W-R per-site mint: a spliced asm-goto label resolves to its
	 * fresh .L name here — one hook for the Label definition, the
	 * asm-goto label list and every %l[] escape (clone law: never
	 * rename one face alone). Flat depth 0, identity-registered. */
	for (i = 0; i < g->inl_lab_n; i++) {
		if (strcmp(g->inl_lab_from[i], name) == 0) {
			return g->inl_lab_to[i];
		}
	}

	for (s = g->n_se - 1; s >= 0; s--) {
		for (i = 0; i < g->n_ld; i++) {
			if (g->ldef_sc[i] == g->se_stack[s] &&
			    strcmp(g->ldef_nm[i], name) == 0) {
				if (lm_depth_of(g, name) > g->n_se) {
					cg_err(g, at, "sema", name,
					    "jump INTO a statement-expression is "
					    "rejected (\xc2\xa7" "2.4d \xe2\x80\x94 "
					    "mirror of the gcc error)");
				}
				return g->ldef_asm[i];
			}
		}
	}

	for (i = 0; i < g->n_lm; i++) {
		if (strcmp(g->lm_name[i], name) == 0) {
			if (lm_depth_of(g, name) > g->n_se) {
				cg_err(g, at, "sema", name,
				    "jump INTO a statement-expression is "
				    "rejected (\xc2\xa7" "2.4d \xe2\x80\x94 "
				    "mirror of the gcc error)");
			}
			return g->lm_asm[i];
		}
	}
	cg_err(g, at, "sema", name,
	    cg_fmt(g->c, "label '%s' used but not defined (\xc2\xa7" "2.5)",
	        name));
	return "";
}

/* ---- the runtime-control arms over the ported condition shapes ----- */

/* era _stmt If arm: the fold door, then the shipped runtime test. */
void cg_if(BlccCodegen *g, BlccNode *n)
{
	long k;

	if (n->n_kids >= 2 && cg_asm_const_fold(g, n->kids[0], &k)) {
		BlccNode *keep = k != 0 ? n->kids[1]
		    : (n->n_kids > 2 ? n->kids[2] : 0);
		BlccNode *drop = k != 0 ? (n->n_kids > 2 ? n->kids[2] : 0)
		    : n->kids[1];

		if (cg_fold_ok(g, keep, drop)) {
			if (keep != 0) {
				cg_stmt(g, keep);
			}
			return;
		}
	}
	{
		const char *l_else = cg_label(g, "else");
		const char *l_end = cg_label(g, "endif");

		cg_val(g, n->kids[0]);
		cg_truth(g, n->kids[0]);
		cg_e(g, cg_fmt(g->c, "je %s", l_else));
		cg_stmt(g, n->kids[1]);
		cg_e(g, cg_fmt(g->c, "jmp %s", l_end));
		cg_line(g, cg_fmt(g->c, "%s:", l_else));
		if (n->n_kids > 2) {
			cg_stmt(g, n->kids[2]);
		}
		cg_line(g, cg_fmt(g->c, "%s:", l_end));
	}
}

/* era _stmt While arm + _emit of the loop (2622-2639). */
void cg_while(BlccCodegen *g, BlccNode *n)
{
	long k;
	const char *l_top, *l_end;

	if (n->n_kids >= 2 && cg_asm_const_fold(g, n->kids[0], &k) && k == 0
	    && !cg_fold_unsafe(g, n->kids[n->n_kids - 1])) {
		return; /* the whole loop vanishes (row f17) */
	}
	l_top = cg_label(g, "while");
	l_end = cg_label(g, "endwhile");
	cg_line(g, cg_fmt(g->c, "%s:", l_top));
	cg_val(g, n->kids[0]);
	cg_truth(g, n->kids[0]);
	cg_e(g, cg_fmt(g->c, "je %s", l_end));
	if (g->n_loops >= 16) {
		cg_ice(g, "loop nesting > 16");
		return;
	}
	g->loops[g->n_loops].end = l_end;
	g->loops[g->n_loops].step = l_top;
	g->n_loops++;
	cg_stmt(g, n->kids[n->n_kids - 1]);
	g->n_loops--;
	if (g->fail) {
		return;
	}
	cg_e(g, cg_fmt(g->c, "jmp %s", l_top));
	cg_line(g, cg_fmt(g->c, "%s:", l_end));
}

/* era _stmt DoWhile arm (2640-2651): the body runs, then the test. */
void cg_do(BlccCodegen *g, BlccNode *n)
{
	const char *l_top = cg_label(g, "do");
	const char *l_cond = cg_label(g, "docond");
	const char *l_end = cg_label(g, "enddo");

	cg_line(g, cg_fmt(g->c, "%s:", l_top));
	if (g->n_loops >= 16) {
		cg_ice(g, "loop nesting > 16");
		return;
	}
	g->loops[g->n_loops].end = l_end;
	g->loops[g->n_loops].step = l_cond;
	g->n_loops++;
	/* era kids: body, cond */
	cg_stmt(g, n->kids[0]);
	g->n_loops--;
	if (g->fail) {
		return;
	}
	cg_line(g, cg_fmt(g->c, "%s:", l_cond));
	cg_val(g, n->kids[1]);
	cg_truth(g, n->kids[1]);
	cg_e(g, cg_fmt(g->c, "jne %s", l_top));
	cg_line(g, cg_fmt(g->c, "%s:", l_end));
}

/* era _stmt_for (2804-2840) + the init-free zero-fold door (2655-2660).
 * C kids: [init?, cond?, step?, body]; the presence mask rides FOR
 * ->imm (parser_stmt_control.c), naming the slots when clauses are
 * empty. */
void cg_for(BlccCodegen *g, BlccNode *n)
{
	BlccNode *init = 0, *cond = 0, *step = 0, *body;
	int pres = (int)n->imm & 7;
	long idx = 0;
	const char *l_top, *l_step, *l_end;
	int save = g->n_loc;
	long k;

	body = n->kids[n->n_kids - 1];
	if (pres & 1) {
		init = n->kids[idx++];
	}
	if (pres & 2) {
		cond = n->kids[idx++];
	}
	if (pres & 4) {
		step = n->kids[idx++];
	}
	if (idx != n->n_kids - 1) {
		cg_ice(g, "for clauses (T7)");
		return;
	}
	if (init == 0 && cond != 0 && cg_asm_const_fold(g, cond, &k) && k == 0
	    && !cg_fold_unsafe(g, body)) {
		return; /* the init-free zero-fold (row f18) */
	}
	if (init != 0) {
		cg_stmt(g, init);
	}
	l_top = cg_label(g, "for");
	l_step = cg_label(g, "fostep");
	l_end = cg_label(g, "endfor");
	cg_line(g, cg_fmt(g->c, "%s:", l_top));
	if (cond != 0) {
		g->disc = 0;
		cg_val(g, cond);
		cg_truth(g, cond);
		cg_e(g, cg_fmt(g->c, "je %s", l_end));
	}
	if (g->n_loops >= 16) {
		cg_ice(g, "loop nesting > 16");
		return;
	}
	g->loops[g->n_loops].end = l_end;
	g->loops[g->n_loops].step = l_step;
	g->n_loops++;
	cg_stmt(g, body);
	g->n_loops--;
	if (g->fail) {
		return;
	}
	cg_line(g, cg_fmt(g->c, "%s:", l_step));
	if (step != 0) {
		/* era _stmt_for (2820/2834): init and step are discard
		 * contexts — arm the ONE ask for the step expression. */
		g->disc = 1;
		cg_val(g, step); /* the value dies (W11) */
	}
	cg_e(g, cg_fmt(g->c, "jmp %s", l_top));
	cg_line(g, cg_fmt(g->c, "%s:", l_end));
	g->n_loc = save;
}

/* ---- the Return door (era 2662-2695, the tail epilogue hand-off) -- */

void cg_return(BlccCodegen *g, BlccNode *n)
{
	BlccNode *v = n->kids[0];

	if (g->sret != 0) {
		cg_addr(g, v);
		if (g->fail) {
			return;
		}
		if (g->sret_sz <= 8) {
			cg_e(g, "movq (%rax), %rax");
		} else if (g->sret_sz <= 16) {
			cg_e(g, "movq (%rax), %rcx");
			cg_e(g, "movq 8(%rax), %rdx");
			cg_e(g, "movq %rcx, %rax");
		} else {
			/* >16: block-copy the value onto the hidden
			 * pointer (%rdi at entry), then %rax = that
			 * pointer — the oracle's _copy_block door. */
			cg_e(g, "movq %rax, %rsi");
			cg_e(g, cg_fmt(g->c, "movq %ld(%%rbp), %%rdi", g->hidden));
			cg_copy_block(g, g->sret_sz);
			if (g->fail) {
				return;
			}
			cg_e(g, cg_fmt(g->c, "movq %ld(%%rbp), %%rax", g->hidden));
		}
	} else {
		int known;
		const BlccTy *vty = cg_scalar_ty(g, v, &known);

		/* the era door guards AT the RETURN node (`what or
		 * _what(at)`): position and found NAME both ride the
		 * statement, era `construct`. */
		cg_fp_guard(g, known ? vty : 0, g->ret_ty, n,
			    cg_what(n));
		if (g->fail) {
			return;
		}
		cg_val(g, v);
		if (g->fail) {
			return;
		}
		cg_conv(g, g->ret_ty, n); /* §2.2: the result wraps (§4) */
		if (g->fail) {
			return;
		}
	}
	cg_e(g, cg_fmt(g->c, "jmp %s", g->epilogue));
}
