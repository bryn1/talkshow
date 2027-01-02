/*
 * reason: ONE condition-fold concern (the fold_expr_d evaluator +
 * stub/constant_p doors) — >400 lines is that single evaluator, not
 * a god file; splitting it would duplicate the fold law (T11-pre61).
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
#include "blcc/parser_int.h"
#include "blcc/types.h"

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

/* Control-fold entry (cg_if / cg_while / cg_do / cg_for /
 * ends_unconditional): the oracle _asm_const delegates to
 * _fold_const — integer arithmetic, comparisons, sizeof/alignof,
 * enums, casts, ternaries and the __builtin_* folds. The C port
 * answered INT_LIT only, so `if (!(sizeof-chain))` assert guards
 * emitted a runtime test + __compiletime_assert call the oracle
 * folds away. Ride the already-ported parse-side fold kernel
 * (parse_fold_num.c, arm-for-arm) through g->fp, the same door
 * cg_conv_ty uses; INT_LIT fallback stands. Switch/builtin/asm
 * callers keep cg_asm_const (their marker imm / level doors were
 * ported against the INT_LIT law); the switch control door rides
 * this fold too (T11-pre66: switch(sizeof(...)) constant dispatch). */

static int is_type_node(BlccNode *n)
{
	return n != 0 && (n->kind == BLCC_AST_BUILTIN_TYPE
	    || n->kind == BLCC_AST_PTR_TYPE || n->kind == BLCC_AST_ARRAY_TYPE
	    || n->kind == BLCC_AST_STRUCT_TYPE || n->kind == BLCC_AST_FUNC_TYPE
	    || n->kind == BLCC_AST_QUALIFIED);
}

/* sizeof/alignof-aware fold for control conditions the parse kernel
 * cannot answer (sizeof of a deref/Select expression needs the
 * codegen type view). Arms mirror TypeMap._fold_const's shape;
 * anything unanswered returns 0 and the runtime path rides. */
static int fold_sizeof(BlccCodegen *g, BlccNode *n, long *k)
{
	long a, b;
	(void)a; (void)b;
	const BlccTy *ty;
	int is_type = is_type_node(n->n_kids > 0 ? n->kids[0] : 0);

	if (n->n_kids == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_STR_LIT) {
		*k = (long)n->len + 1;
		return 1;
	}
	if (n->kind == BLCC_AST_WSTR_LIT) {
		*k = 2 * ((long)n->len + 1);
		return 1;
	}
	ty = is_type ? cg_conv_ty(g, n->kids[0]) : cg_expr_ty(g, n->kids[0]);
	if (ty == 0) {
		return 0;
	}
	*k = n->kind == BLCC_AST_SIZEOF ? cg_size(g, ty, n)
	    : blcc_ty_align(&g->tm, ty, 0);
	return *k >= 0;
}

/* Effect-carrying subtree kinds the &&/|| constant-side identity may
 * not drop (era blcc/types/_fold_pure.py _FOLD_IMPURE). */
static int fold_impure(BlccNode *n)
{
	long i;

	switch (n->kind) {
	case BLCC_AST_CALL:
	case BLCC_AST_ASSIGN:
	case BLCC_AST_ASSIGN_OP:
	case BLCC_AST_INCDEC:
	case BLCC_AST_ASM_STMT:
	case BLCC_AST_STMT_EXPR:
	case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_COMPOUND_LIT:
		return 1;
	default:
		break;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (fold_impure(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

static int fold_has_ident(BlccNode *n, const char *name)
{
	long i;

	if (n->kind == BLCC_AST_IDENT && n->text != 0
	    && strcmp(n->text, name) == 0) {
		return 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (fold_has_ident(n->kids[i], name)) {
			return 1;
		}
	}
	return 0;
}

static int fold_expr_d(BlccCodegen *g, BlccNode *n, long *k, int depth)
{
	long a, b;
	(void)a; (void)b;

	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_INT_LIT) {
		*k = (long)n->imm;
		return 1;
	}
	if (n->kind == BLCC_AST_CHAR_LIT) {
		*k = n->imm > 127 ? (long)n->imm - 256 : (long)n->imm;
		return 1;
	}
	if (n->kind == BLCC_AST_IDENT && g->fp != 0) {
		BlccSym *sym = blcc_lookup(g->fp, n->text);

		if (sym != 0 && sym->kind == BLCC_SYM_ENUM) {
			*k = sym->val;
			return 1;
		}
		/* T11-pre84: the splice-time imm map (era _inl_imm) — a
		 * spliced param bound to a folded caller arg answers the
		 * SAME constant inside the body (and inside a nested
		 * splice's arg, which sees the enclosing splice's map).
		 * The map is bounded to the ACTIVE splice: Python's
		 * _inl_imm is replaced per splice and restored on exit. */
		if (n->text != 0) {
			long i;
			for (i = g->inl_imm_hi - 1; i >= g->inl_imm_lo; i--)
				if (g->inl_imm_name[i] != 0
				    && strcmp(g->inl_imm_name[i], n->text) == 0) {
					*k = g->inl_imm_val[i];
					return 1;
				}
		}
		/* T11-pre69: last-write constprop for locals. */
		if (n->text != 0 && cg_constloc_lookup(g, n->text, k))
			return 1;
		/* T11-pre78-r2: a spliced param folds under its renamed
		 * binding (g->inl_from -> g->inl_to). */
		if (n->text != 0) {
			long i;
			for (i = 0; i < g->inl_n; i++)
				if (strcmp(g->inl_from[i], n->text) == 0
				    && cg_constloc_lookup(g, g->inl_to[i], k))
					return 1;
		}
		return 0;
	}
	if (n->kind == BLCC_AST_SIZEOF || n->kind == BLCC_AST_ALIGNOF) {
		return fold_sizeof(g, n, k);
	}
	if (n->kind == BLCC_AST_CAST && n->n_kids > 0) {
		/* CAST kids: [type, operand] — fold the operand (last kid).
		 * kids[0] is the type node; folding it always missed, so
		 * __builtin_expect(...)-wrapped conditions (Cast(long, a))
		 * never reached the const-stub CALL arm. */
		return fold_expr_d(g, n->kids[n->n_kids - 1], k, depth);
	}
	if (n->kind == BLCC_AST_COND && n->n_kids >= 3) {
		if (!fold_expr_d(g, n->kids[0], &a, depth)) {
			return 0;
		}
		return fold_expr_d(g, a != 0 ? n->kids[1] : n->kids[2], k, depth);
	}
	if (n->kind == BLCC_AST_UNARY && n->n_kids > 0
	    && fold_expr_d(g, n->kids[0], &a, depth)) {
		if (strcmp(n->text, "-") == 0) { *k = -a; return 1; }
		if (strcmp(n->text, "+") == 0) { *k = a; return 1; }
		if (strcmp(n->text, "!") == 0) { *k = a == 0; return 1; }
		if (strcmp(n->text, "~") == 0) { *k = ~a; return 1; }
		return 0;
	}
	/* M4 W20d D-E2b: __builtin_constant_p(x) answers 1 when this
	 * fold can answer x as a constant, 0 when it cannot (the same
	 * question the fold asks itself; a runtime operand answering 0
	 * matches the shipped posture, never a guess of 1). */
	if (n->kind == BLCC_AST_CALL && n->n_kids == 2
	    && n->kids[0]->kind == BLCC_AST_IDENT
	    && strcmp(n->kids[0]->text, "__builtin_constant_p") == 0) {
		*k = fold_expr_d(g, n->kids[1], &a, depth) ? 1 : 0;
		return 1;
	}
	/* M4 W19 CL-5 const-stub CALL fold (era TypeMap._fold_const): a
	 * TU-static fn whose whole body is one `return <closed const>;`
	 * folds to that constant. Guards mirror the oracle: static,
	 * has-body, no weak/asm_bind, depth cap, and no param name
	 * shadowing an enum in the returned expression (oracle
	 * _pnames law: only a param the fold could resolve as an
	 * enum constant is dangerous — a param passed to a nested
	 * closed stub folds through that stub's own return). */
	if (n->kind == BLCC_AST_CALL && n->n_kids >= 1
	    && n->kids[0]->kind == BLCC_AST_IDENT && depth < 6) {
		BlccNode *fd = 0, *scan;
		BlccNode *body, *ret;
		long np, i;

		/* cg_sig_get returns the FIRST entry (a prototype has no
		 * body); scan for the body-bearing definition, the
		 * Python funcs-dict last-wins posture. */
		for (i = 0; i < g->n_sig; i++) {
			if (strcmp(g->sig_name[i], n->kids[0]->text) == 0
			    && (g->sig_fd[i]->imm & (1L << 4))) {
				fd = g->sig_fd[i];
				break;
			}
		}
		(void)scan;
		if (fd != 0 && (fd->imm & 1) && (fd->imm & (1L << 4))
		    && !cg_attr_has(fd, "weak") && !cg_attr_has(fd, "asm_bind")) {
			np = fd->n_kids - 2;
			body = fd->kids[fd->n_kids - 1];
			if (np >= 0 && body->kind == BLCC_AST_COMPOUND
			    && body->n_kids == 1
			    && body->kids[0]->kind == BLCC_AST_RETURN
			    && body->kids[0]->n_kids == 1) {
				ret = body->kids[0]->kids[0];
				for (i = 0; i < np; i++) {
					if (fd->kids[1 + i]->text != 0
					    && fold_has_ident(ret,
						fd->kids[1 + i]->text)) {
						/* Dangerous only when the fold
						 * could resolve the param as
						 * an enum constant. */
						BlccSym *sym = g->fp != 0
						    ? blcc_lookup(g->fp,
							    fd->kids[1 + i]->text)
						    : 0;
						if (sym != 0
						    && sym->kind == BLCC_SYM_ENUM)
							return 0;
					}
				}
				return fold_expr_d(g, ret, k, depth + 1);
			}
		}
		return 0;
	}
	if (n->kind == BLCC_AST_BINARY && n->n_kids >= 2
	    && (strcmp(n->text, "&&") == 0 || strcmp(n->text, "||") == 0)) {
		/* M4 W20b D3b short-circuit constant-side identity: a
		 * folded left side answers without folding the right
		 * (Python returns on the left fold alone); a folded
		 * right side answers only when the left is pure. */
		{
			int has_l = fold_expr_d(g, n->kids[0], &a, depth);
			int has_r = fold_expr_d(g, n->kids[1], &b, depth);

			if (has_l && strcmp(n->text, "&&") == 0 && a == 0) {
				*k = 0; return 1;
			}
			if (has_l && strcmp(n->text, "||") == 0 && a != 0) {
				*k = 1; return 1;
			}
			if (has_r && !fold_impure(n->kids[0])) {
				if (strcmp(n->text, "&&") == 0 && b == 0) {
					*k = 0; return 1;
				}
				if (strcmp(n->text, "||") == 0 && b != 0) {
					*k = 1; return 1;
				}
			}
			if (has_l && has_r) {
				*k = strcmp(n->text, "&&") == 0
				    ? (a != 0 && b != 0) : (a != 0 || b != 0);
				return 1;
			}
		}
		return 0;
	}
	if (n->kind == BLCC_AST_BINARY && n->n_kids >= 2
	    && fold_expr_d(g, n->kids[0], &a, depth)
	    && fold_expr_d(g, n->kids[1], &b, depth)) {
		if (!strcmp(n->text, "+")) { *k = a + b; return 1; }
		if (!strcmp(n->text, "-")) { *k = a - b; return 1; }
		if (!strcmp(n->text, "*")) { *k = a * b; return 1; }
		if (!strcmp(n->text, "/")) { if (!b) return 0; *k = a / b; return 1; }
		if (!strcmp(n->text, "%")) { if (!b) return 0; *k = a % b; return 1; }
		if (!strcmp(n->text, "<<")) { *k = a << b; return 1; }
		if (!strcmp(n->text, ">>")) { *k = a >> b; return 1; }
		if (!strcmp(n->text, "&")) { *k = a & b; return 1; }
		if (!strcmp(n->text, "|")) { *k = a | b; return 1; }
		if (!strcmp(n->text, "^")) { *k = a ^ b; return 1; }
		if (!strcmp(n->text, "==")) { *k = a == b; return 1; }
		if (!strcmp(n->text, "!=")) { *k = a != b; return 1; }
		if (!strcmp(n->text, "<")) { *k = a < b; return 1; }
		if (!strcmp(n->text, "<=")) { *k = a <= b; return 1; }
		if (!strcmp(n->text, ">")) { *k = a > b; return 1; }
		if (!strcmp(n->text, ">=")) { *k = a >= b; return 1; }
		if (!strcmp(n->text, "&&")) { *k = a != 0 && b != 0; return 1; }
		if (!strcmp(n->text, "||")) { *k = a != 0 || b != 0; return 1; }
	}
	return 0;
}

static int fold_expr(BlccCodegen *g, BlccNode *n, long *k)
{
	return fold_expr_d(g, n, k, 0);
}

int cg_asm_const_fold(BlccCodegen *g, BlccNode *n, long *k)
{
	if (n == 0) {
		return 0;
	}
	if (g != 0 && g->fp != 0 && blcc_fold_truthy(g->fp, n, k)) {
		return 1;
	}
	if (g != 0 && fold_expr(g, n, k)) {
		return 1;
	}
	return cg_asm_const(n, k);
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

