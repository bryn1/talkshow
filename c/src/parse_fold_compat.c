/*
 * c/src/parse_fold_compat.c — compat_law.py (123): THE one type-identity law text + the _Generic assoc faces it serves (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
BlccNode *blcc_generic_match_light(BlccParser *p, const BlccNode *gen,
                                   BlccNode *cty);

extern int strcmp(const char *a, const char *b);

/* ---- compat_law.py (123): THE one type-identity law text ----------------- */

/* _split_q: the top-level qualifier set (bit set) + unqualified spine. */
unsigned pf_split_q(BlccNode *ty, BlccNode **spine)
{
	unsigned q = 0;

	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		if (ty->text != 0 && strcmp(ty->text, "const") == 0) {
			q |= 1;
		} else if (ty->text != 0
		    && strcmp(ty->text, "volatile") == 0) {
			q |= 2;
		} else {
			q |= 4;   /* restrict (and any future top qual) */
		}
		ty = ty->kids[0];
	}
	*spine = ty;
	return q;
}

/* _resolve_tyof: the TYPE_OF walk (the C tree mints no TypeOf node —
 * §4.9 do-not-use; the loop stands in the era shape, never fires). */
static BlccNode *resolve_tyof(BlccParser *p, BlccNode *ty)
{
	(void)p;
	while (ty != 0 && ty->kind == BLCC_AST_TYPE_OF) {
		BlccNode *m = blcc_tyof_resolved(ty);

		if (m != 0 && m != ty) {
			ty = m;
			continue;
		}
		ty = ty->kids[0];   /* era: typ slot, else materialize */
	}
	return ty;
}

int blcc_ty_eq_strict(BlccParser *p, BlccNode *a, BlccNode *b)
{
	unsigned qa, qb;
	int i;

	qa = pf_split_q(a, &a);
	qb = pf_split_q(b, &b);
	if (qa != qb) {
		return 0;
	}
	a = resolve_tyof(p, a);
	b = resolve_tyof(p, b);
	qa = pf_split_q(a, &a);
	qb = pf_split_q(b, &b);
	if (qa != qb) {
		return 0;
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_BUILTIN_TYPE
	    && b->kind == BLCC_AST_BUILTIN_TYPE) {
		return strcmp(a->text, b->text) == 0;   /* char vs schar */
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_PTR_TYPE
	    && b->kind == BLCC_AST_PTR_TYPE) {
		return blcc_ty_eq_strict(p, a->kids[0], b->kids[0]);
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_ARRAY_TYPE
	    && b->kind == BLCC_AST_ARRAY_TYPE) {
		long sa, sb;

		if (a->n_kids < 2 || a->kids[1] == 0 || b->n_kids < 2
		    || b->kids[1] == 0) {
			return 0;   /* era size None → False (fam/incomp) */
		}
		/* era parse host CRASHES here (no _fold_ice — disclosed):
		 * the C port folds both sizes through the full kernel
		 * and answers NOT-compatible when one cannot fold. */
		if (blcc_fold_truthy(p, a->kids[1], &sa) == 0
		    || blcc_fold_truthy(p, b->kids[1], &sb) == 0) {
			return 0;
		}
		return sa == sb
		    && blcc_ty_eq_strict(p, a->kids[0], b->kids[0]);
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_STRUCT_TYPE
	    && b->kind == BLCC_AST_STRUCT_TYPE) {
		return strcmp(a->text, b->text) == 0;   /* nominal by TAG */
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_FUNC_TYPE
	    && b->kind == BLCC_AST_FUNC_TYPE) {
		if ((a->imm & 1) != (b->imm & 1)
		    || a->n_kids != b->n_kids) {
			return 0;
		}
		if (blcc_ty_eq_strict(p, a->kids[0], b->kids[0]) == 0) {
			return 0;
		}
		for (i = 1; i < (int)a->n_kids; i++) {
			if (blcc_ty_eq_strict(p, a->kids[i],
			    b->kids[i]) == 0) {
				return 0;
			}
		}
		return 1;
	}
	return 0;
}

int blcc_types_compat(BlccParser *p, BlccNode *a, BlccNode *b)
{
	BlccNode *s;

	(void)pf_split_q(resolve_tyof(p, a), &s);
	a = s;
	(void)pf_split_q(resolve_tyof(p, b), &s);
	b = s;
	return blcc_ty_eq_strict(p, a, b);
}

/* The Generic node kids face: [control, ty0, expr0, …, default?]. */
static int generic_assoc_count(const BlccNode *g)
{
	int n = (int)g->n_kids - 1;

	return n % 2 == 0 ? n / 2 : (n - 1) / 2;
}

static BlccNode *generic_default(const BlccNode *g)
{
	int n = (int)g->n_kids - 1;

	return n % 2 == 1 ? g->kids[g->n_kids - 1] : 0;
}

int blcc_generic_dup_light(BlccParser *p, const BlccNode *gen)
{
	int n = generic_assoc_count(gen);
	int i, j;

	for (i = 0; i < n; i++) {
		for (j = i + 1; j < n; j++) {
			if (blcc_ty_eq_strict(p, gen->kids[1 + 2 * i],
			    gen->kids[1 + 2 * j])) {
				return 1;
			}
		}
	}
	return 0;
}

BlccNode *blcc_lvalue_convert_light(BlccParser *p, BlccNode *ty)
{
	BlccNode *s;

	ty = blcc_light_type_view(p, ty);
	(void)pf_split_q(ty, &s);
	ty = s;
	if (ty != 0 && ty->kind == BLCC_AST_ARRAY_TYPE) {
		BlccNode *pt = blcc_ast_new(p->c, BLCC_AST_PTR_TYPE,
		    ty->file, ty->line, ty->col);

		if (pt == 0) {
			return 0;
		}
		blcc_ast_add(p->c, pt, ty->kids[0]);
		return pt;
	}
	return ty;
}

BlccNode *blcc_generic_match_light(BlccParser *p, const BlccNode *gen,
                                   BlccNode *cty)
{
	int n = generic_assoc_count(gen);
	int i;

	for (i = 0; i < n; i++) {
		if (blcc_ty_eq_strict(p, cty, gen->kids[1 + 2 * i])) {
			return gen->kids[2 + 2 * i];
		}
	}
	return generic_default(gen);
}
