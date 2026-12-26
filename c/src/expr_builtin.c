/*
 * c/src/expr_builtin.c — the §2 builtin-call intercepts + the save/restore fold windows (expr_parser.py:424-506, 703-727, 773-803) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *ep_node_tok(BlccExpr *e, int kind, const Tok *t);
int ep_vec_push(BlccExpr *e, NodeVec *a, BlccNode *nd);
BlccNode *ep_parse_binary(BlccExpr *e, int min_prec);
BlccNode *ep_fold_offsetof(BlccExpr *e, const Tok *t,
                               const char *name);
BlccNode *ep_fold_gnu_builtin(BlccExpr *e, const Tok *t,
                                  const char *name, const NodeVec *args);
Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text);
Tok *blcc_ts_expect_id(BlccExpr *e, const char *phase);
Tok *blcc_ts_peek(BlccTS *s, int k);
int blcc_ts_accept_punct(BlccTS *s, const char *text);

extern int strcmp(const char *a, const char *b);

/* Every __builtin_types_compatible_p argument is a TYPE (§2.12): the
 * unregistered-identifier arm is the §8 LOUD (a TYPE, not an
 * expression — the kernel's types.h:317 wall). */
int ep_parse_type_args(BlccExpr *e, const Tok *open, NodeVec *out)
{
	const BlccExprHooks *h = e->h;
	Tok *d;

	if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
		return 0;
	}
	for (;;) {
		BlccNode *ty;

		d = blcc_ts_peek(&e->s, 0);
		if (!(d->kind == BLCC_TOK_KW
		      || (d->kind == BLCC_TOK_ID
		          && h->is_typename(h->ud, d->text)))) {
			LOUDN("sema", open, d->text,
				"'__builtin_types_compatible_p' takes TYPE arguments (§2.12)");
		}
		ty = h->parse_type(h->ud);
		if (ty == 0 || ep_vec_push(e, out, ty) == 0) {
			return 0;
		}
		if (!blcc_ts_accept_punct(&e->s, ",")) {
			break;
		}
	}
	return blcc_ts_expect_punct(e, "parse", ")") != 0;
}

/* ---- the §2 builtin-call intercepts + the fold windows (424-506) -------- */

/* one chain slot: arena copy-doubling past the inline-8 seed; the old
 * block stays owned by the arena (never freed). */
static int off_push(BlccExpr *e, BlccOffItem **chain, BlccOffItem **grow,
                    int *cap, int *n, BlccOffItem it)
{
	if (*n == *cap) {
		BlccOffItem *ng = blcc_arena_alloc(&e->c->arena,
		    (size_t)*cap * 2 * sizeof(*ng));
		int i;

		if (ng == 0) {
			return 0;                           /* §4.1 */
		}
		for (i = 0; i < *n; i++) {
			ng[i] = (*chain)[i];
		}
		*grow = ng;
		*chain = ng;
		*cap *= 2;
	}
	(*chain)[(*n)++] = it;
	return 1;
}

BlccNode *ep_fold_offsetof(BlccExpr *e, const Tok *t,
                               const char *name)
{
	const BlccExprHooks *h = e->h;
	BlccOffItem items[8];
	BlccOffItem *grow = 0;                          /* >8-item chains */
	BlccOffItem *chain = items;
	int n = 0, cap = 8;
	BlccNode *ty, *out;
	Tok *d;

	if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
		return 0;
	}
	d = blcc_ts_peek(&e->s, 0);
	if (!(d->kind == BLCC_TOK_KW
	      || (d->kind == BLCC_TOK_ID && h->is_typename(h->ud, d->text)))) {
		LOUDN("sema", t, d->text,
			"'__builtin_offsetof' first argument is a TYPE (§2.13)");
	}
	ty = h->parse_type(h->ud);
	if (ty == 0) {
		return 0;
	}
	if (blcc_ts_expect_punct(e, "parse", ",") == 0) {
		return 0;
	}
	for (;;) {
		Tok *idt = blcc_ts_expect_id(e, "parse");
		BlccOffItem it;

		if (idt == 0) {
			return 0;
		}
		/* the era chain: a member step (the name) FIRST, then ONE
		 * index step per subscript. The resolver walks them in
		 * order, so `a[1]` advances `cur` onto `a`'s ArrayType
		 * BEFORE the index arm tests it — a single collapsed item
		 * lost the member and made the index see a non-array. */
		it.name = idt->text;
		it.val = 0;
		it.dyn = 0;
		if (!off_push(e, &chain, &grow, &cap, &n, it)) {
			return 0;
		}
		while (blcc_ts_accept_punct(&e->s, "[")) {
			/* era min-precedence 1: a bare ',' inside the
			 * subscript stays THE FOLD WALL (M4 W-J) — this
			 * walk stops at the comma by construction. */
			BlccNode *idx = ep_parse_binary(e, 1);
			long fv;

			if (idx == 0) {
				return 0;
			}
			if (blcc_ts_expect_punct(e, "parse", "]") == 0) {
				return 0;
			}
			it.name = 0;
			it.val = 0;
			it.dyn = 0;
			if (h->fold_truthy != 0 && h->fold_truthy(h->ud, idx, &fv)) {
				it.val = fv;
			} else {
				it.dyn = idx;                   /* ("dyn", i) */
			}
			if (!off_push(e, &chain, &grow, &cap, &n, it)) {
				return 0;
			}
		}
		if (!blcc_ts_accept_punct(&e->s, ".")) {
			break;
		}
	}
	if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
		return 0;
	}
	if (h->fold_offset == 0) {
		/* The layout table is absent — the era bare-unit face. */
		LOUDN("sema", t, name, "__builtin_offsetof is unavailable (§2.13)");
	}
	out = h->fold_offset(h->ud, ty, chain, n, t);
	return out;
}

BlccNode *ep_fold_gnu_builtin(BlccExpr *e, const Tok *t,
                                  const char *name, const NodeVec *args)
{
	const BlccExprHooks *h = e->h;
	long ctrl;

	if (strcmp(name, "__builtin_expect") == 0) {
		BlccNode *nd, *typ;

		if (args->n != 2) {
			LOUDN("sema", t, "__builtin_expect",
				"'__builtin_expect' takes exactly 2 arguments (§2.4e)");
		}
		/* §2.4e: FOLDS to the CAST shape `(__builtin_expect)(a,b)`
		 * — blcc's answer is Cast(long, a) (gcc folds the same). */
		nd = ep_node_tok(e, BLCC_AST_CAST, t);
		typ = ep_node_tok(e, BLCC_AST_BUILTIN_TYPE, t);
		typ->text = "long";
		blcc_ast_add(e->c, nd, typ);
		blcc_ast_add(e->c, nd, args->v[0]);
		return nd;
	}
	if (args->n != 3) {
		LOUDN("sema", t, name,
			"'__builtin_choose_expr' takes exactly 3 arguments (§2.6)");
	}
	if (h->fold_truthy == 0
	    || !h->fold_truthy(h->ud, args->v[0], &ctrl)) {
		LOUDN("sema", t, "__builtin_choose_expr",
			"'__builtin_choose_expr' control is not a compile-time constant expression (§2.6)");
	}
	e->choose_folded = 1;     /* §2.11×§2.6 seam: bcp DEFERS behind us */
	return args->v[ctrl != 0 ? 1 : 2];
}
