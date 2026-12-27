/*
 * c/src/codegen_fold.c — the M6o CONDITION-FOLD faces of CODEGEN-TEXT
 * (MC 13792 phase 2 / card 13857, T6b): _asm_const, the precise
 * _fold_unsafe walk and fold_ok (era types/_fold_unsafe.py +
 * codegen/fold_ok.py; split from codegen_tail.c — the fold question
 * is its own seam, the control-flow arms ride tail). The W20c effect-
 * free door is the NEIGHBOR seam in codegen_w20c.c. CENSUS:
 * .tmp/T6b-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* ---- the M6o fold law (types/_fold_unsafe.py + codegen/fold_ok.py) - */

int cg_asm_const(BlccNode *n, long *k)
{
	if (n != 0 && n->kind == BLCC_AST_INT_LIT) {
		*k = (long)n->imm;
		return 1;
	}
	return 0;
}

int cg_fold_bare(BlccNode *n)
{
	return n != 0
	    && (n->kind == BLCC_AST_VAR_DECL || n->kind == BLCC_AST_STRUCT_DECL
	        || n->kind == BLCC_AST_ENUM_DECL
	        || n->kind == BLCC_AST_TYPEDEF_DECL);
}

/* the DROP walk: the flat refusals, the Switch skip, the precise
 * label bookkeeping against the fn view (g->fr). */
static void drop_walk(BlccCodegen *g, BlccNode *cur, BlccNode **defined,
    int *ndef, BlccNode **inside, int *nins)
{
	int i;

	if (cur->kind == BLCC_AST_CASE || cur->kind == BLCC_AST_CASE_RANGE
	    || cur->kind == BLCC_AST_DEFAULT) {
		g->fold_refused = 1; /* CL-7: chain minted outside */
		return;
	}
	if (cur->kind == BLCC_AST_SWITCH) {
		return; /* self-contained: drops with its chain */
	}
	if (cur->kind == BLCC_AST_STRUCT_DECL || cur->kind == BLCC_AST_ENUM_DECL
	    || cur->kind == BLCC_AST_TYPEDEF_DECL
	    || cur->kind == BLCC_AST_COMPUTED_GOTO) {
		g->fold_refused = 1; /* the flat list (M6o KEPT) */
		return;
	}
	if (cur->kind == BLCC_AST_LABEL || cur->kind == BLCC_AST_LABEL_ADDR) {
		if (*ndef + *nins < 64) {
			if (cur->kind == BLCC_AST_LABEL) {
				defined[(*ndef)++] = cur;
			} else {
				inside[(*nins)++] = cur;
			}
		} else {
			g->fold_refused = 1; /* corpus law: never silent */
		}
	} else if (cur->kind == BLCC_AST_LABEL_DECL) {
		for (i = 0; i < cur->n_kids; i++) { /* __label__ names */
			if (*ndef < 64) {
				defined[(*ndef)++] = cur->kids[i];
			} else {
				g->fold_refused = 1;
			}
		}
	} else if (cur->kind == BLCC_AST_GOTO) {
		if (*nins < 64) {
			inside[(*nins)++] = cur;
		} else {
			g->fold_refused = 1;
		}
	}
	for (i = 0; i < cur->n_kids; i++) {
		drop_walk(g, cur->kids[i], defined, ndef, inside, nins);
	}
}

int cg_fold_unsafe(BlccCodegen *g, BlccNode *drop)
{
	BlccNode *defined[64], *inside[64];
	int ndef = 0, nins = 0, i, j;

	if (drop == 0) {
		return 0;
	}
	g->fold_refused = 0;
	drop_walk(g, drop, defined, &ndef, inside, &nins);
	for (i = 0; i < ndef && !g->fold_refused; i++) {
		const char *nm = defined[i]->text;
		int refs = 0, own = 0, dup = 0;

		for (j = 0; j < i; j++) {
			if (strcmp(defined[j]->text, nm) == 0) {
				dup = 1; /* era set(defined): once each */
				break;
			}
		}
		if (dup) {
			continue;
		}
		for (j = 0; j < g->n_fr; j++) {
			if (strcmp(g->fr_name[j], nm) == 0) {
				refs = g->fr_cnt[j];
				break;
			}
		}
		for (j = 0; j < nins; j++) {
			if (strcmp(inside[j]->text, nm) == 0) {
				own++;
			}
		}
		if (refs > own) {
			return 1; /* a LIVE user exists outside the drop */
		}
	}
	return g->fold_refused;
}

/* era _fold_ok: the If-fold door over the precise law. */
int cg_fold_ok(BlccCodegen *g, BlccNode *keep, BlccNode *drop)
{
	if (cg_fold_bare(keep) || cg_fold_bare(drop)) {
		return 0;
	}
	return !cg_fold_unsafe(g, drop);
}

