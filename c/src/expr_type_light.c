/*
 * reason: the light type mirror walk plus its T11-pre37 memo table
 * (the walk arms and the cache share the one node->type law);
 * split scheduled: memo helpers to a parser_int sibling.
 * c/src/expr_type_light.c — the light type-of-expression mirror walk (parser_core.py:1164-1683; None-safe, the §2.12 safe direction: never a guessed type) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccNode *ep_mint_bty(BlccParser *p, const BlccNode *at,
                          const char *nm);
BlccNode *ep_mint_ptr(BlccParser *p, const BlccNode *at, BlccNode *inner);
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty);
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty);
BlccNode *ep_arith_ty_light(BlccParser *p, const BlccNode *node,
                                BlccNode *left, BlccNode *right);
BlccNode *ep_fn_decay_light(BlccParser *p, const BlccNode *node,
                                BlccNode *ty);
BlccNode *ep_call_target_ret(BlccParser *p, BlccNode *ty);
BlccNode *ep_walk_field_type(BlccParser *p, const char *tag,
                                 const char *field);
int ep_light_null_ptr_const(BlccParser *p, const BlccNode *node);
const char *ep_light_ptr_key(BlccParser *p, BlccNode *ty);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode *blcc_unqual(BlccNode *ty);
int blcc_fold_truthy128(BlccParser *p, const BlccNode *n,
                        __uint128_t *bits, int *sgn);
int blcc_generic_dup_light(BlccParser *p, const BlccNode *gen);
BlccNode *blcc_lvalue_convert_light(BlccParser *p, BlccNode *ty);
BlccNode *blcc_generic_match_light(BlccParser *p, const BlccNode *gen,
                                   BlccNode *cty);

extern int strcmp(const char *a, const char *b);

/* T11-pre83: cast-site TYPE_OF captured resolution (see parser_int.h). */
BlccNode *blcc_tyof_resolved(const BlccNode *n)
{
	return (BlccNode *)(unsigned long)(((U128)n->imm) >> 1);
}
void blcc_tyof_set_resolved(BlccNode *n, BlccNode *ty)
{
	n->imm = (I128)((((U128)(unsigned long)ty) << 1)
	    | (((U128)n->imm) & 1));
}

/* ======================================================================
 * THE LIGHT TYPE MIRROR — the C home of the era
 * blcc/parser/parser_core.py:1164-1683 face (M8 T5e; DESIGN-v2 §3
 * PARSER-SEMA row). The engine's full typing law stays where it is;
 * this mirror answers ONLY what §5 struct checks and the parse-side
 * constant fold (c/src/parse_fold.c) need, arm for arm, None-safe the
 * whole way (the §2.12 safe direction: never a guessed type).
 * §4.9: the TYPE_OF spellings never materialize in this tree (§4.9
 * do-not-use), so the era's TypeOf arms are UNREACHED here — the walk
 * arms stand in the era shape; disclosed (evidence ledger).
 * ==================================================================== */

/* expr_type (parser_core.py:1164): the light type-of-expression.
 * Memoized (T11-pre37): the fold re-types the same subexpression
 * through several promo/cmp passes, and on deeply nested constant
 * expressions that re-walk is quadratic in nesting depth, minting a
 * fresh type node per visit. The cache keys on the (stable) node
 * pointer plus the scope-table epoch + light_sizeof gate; recursion
 * goes through the wrapper, so shared subtrees hit once. */
static BlccNode *blcc_expr_type_light_slow(BlccParser *p,
    const BlccNode *node);

BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node)
{
	BlccNode *r;
	struct BlccTyCache *c;
	unsigned long h;
	long i;

	if (node == 0)
		return 0;
	if (p->lt_cache == 0) {
		p->lt_cap = 8192;
		p->lt_cache = blcc_arena_alloc(&p->c->arena,
		    sizeof(*p->lt_cache) * (size_t)p->lt_cap);
		if (p->lt_cache == 0)
			return blcc_expr_type_light_slow(p, node);
	}
	h = ((unsigned long)(const char *)node >> 4) & (unsigned long)(p->lt_cap - 1);
	for (i = 0; i < p->lt_cap; i++) {
		c = &p->lt_cache[(h + (unsigned long)i) & (unsigned long)(p->lt_cap - 1)];
		if (!c->used)
			break;
		if (c->key == node && c->epoch == p->lt_epoch
		    && c->ls == p->light_sizeof)
			return (BlccNode *)c->val;
	}
	if (i == p->lt_cap) {
		/* Full: grow and rehash (T11-pre37 — a fixed cap
		 * silently stopped memoizing on the 704 KB lines,
		 * whose ASTs exceed any small table). */
		struct BlccTyCache *nc;
		long ncaps, j;
		if (p->lt_cap >= (1L << 20))
			return blcc_expr_type_light_slow(p, node);
		ncaps = p->lt_cap * 2;
		nc = blcc_arena_alloc(&p->c->arena,
		    sizeof(*nc) * (size_t)ncaps);
		if (nc == 0)
			return blcc_expr_type_light_slow(p, node);
		for (j = 0; j < p->lt_cap; j++) {
			struct BlccTyCache *e = &p->lt_cache[j];
			unsigned long hh;
			long k;
			if (!e->used)
				continue;
			hh = ((unsigned long)(const char *)e->key >> 4)
			    & (unsigned long)(ncaps - 1);
			for (k = 0; k < ncaps; k++) {
				struct BlccTyCache *d = &nc[(hh + (unsigned long)k)
				    & (unsigned long)(ncaps - 1)];
				if (!d->used) {
					d->key = e->key;
					d->val = e->val;
					d->epoch = e->epoch;
					d->ls = e->ls;
					d->used = 1;
					break;
				}
			}
		}
		p->lt_cache = nc;
		p->lt_cap = ncaps;
		return blcc_expr_type_light(p, node);
	}
	r = blcc_expr_type_light_slow(p, node);
	c->key = node;
	c->val = r;
	c->epoch = p->lt_epoch;
	c->ls = p->light_sizeof;
	c->used = 1;
	return r;
}

static BlccNode *blcc_expr_type_light_slow(BlccParser *p, const BlccNode *node)
{
	BlccNode *ty, *ot;
	BlccSym *sym;

	if (node == 0) {
		return 0;
	}
	if (node->kind == BLCC_AST_TYPE_OF && node->n_kids > 0) {
		/* T11-pre gap 1: nested typeof(expr) — the operand's
		 * type, typed never evaluated. A cast-site TYPE_OF may
		 * carry the parse-time resolution (T11-pre83). */
		ty = blcc_tyof_resolved(node);
		if (ty == 0) {
			ty = blcc_expr_type_light(p, node->kids[0]);
		}
		if ((node->imm & 1) != 0 && ty != 0) {
			/* __auto_type (T11-pre29): value conversion —
			 * top quals drop, arrays decay to pointers. */
			ty = blcc_unqual(ty);
			if (ty->kind == BLCC_AST_ARRAY_TYPE) {
				ty = ep_mint_ptr(p, node, blcc_unqual(ty->kids[0]));
			}
		}
		return ty;
	}
	if ((node->kind == BLCC_AST_SIZEOF || node->kind == BLCC_AST_ALIGNOF)
	    && p->light_sizeof) {
		/* T11-pre29: sizeof/alignof answer the LP64 size type
		 * (expr_codegen.c SIZEOF face); the operand is typed
		 * never evaluated. Gated: fold callers keep None. */
		return ep_mint_bty(p, node, "unsigned long");
	}
	if (node->kind == BLCC_AST_INT_LIT) {
		/* M4 W-Z: the mirror TYPES literals — the itype the
		 * lexer pinned (the signed-64 itype spelling is the
		 * T5d-pinned face). */
		if (node->text == 0) {
			return 0;
		}
		return ep_mint_bty(p, node, node->text);
	}
	if (node->kind == BLCC_AST_CHAR_LIT) {
		return ep_mint_bty(p, node, "int");
	}
	if (node->kind == BLCC_AST_INCDEC) {
		return blcc_expr_type_light(p, node->kids[0]);
	}
	if (node->kind == BLCC_AST_UNARY && node->text != 0
	    && node->n_kids == 1
	    && (strcmp(node->text, "+") == 0
	        || strcmp(node->text, "-") == 0
	        || strcmp(node->text, "~") == 0
	        || strcmp(node->text, "!") == 0)) {
		/* M6l {DOOR-11} ADDITIVE arm: `!` is int; +/-/~
		 * answer the PROMOTED operand — only builtin
		 * operands (a pointer operand is not valid C
		 * anyway); untypeable stays None. */
		ty = blcc_expr_type_light(p, node->kids[0]);
		if (ty == 0) {
			return 0;
		}
		ty = blcc_unqual(ty);
		if (strcmp(node->text, "!") == 0) {
			return ep_mint_bty(p, node, "int");
		}
		if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
			return blcc_promote_light(p, ty);
		}
		return 0;
	}
	if (node->kind == BLCC_AST_COND) {
		/* §6.5.15p5 typing the __is_constexpr crowd rides. A
		 * test the fold cannot resolve answers None. */
		__uint128_t bits;
		int sgn, zero;
		BlccNode *chosen, *other;

		if (blcc_fold_truthy128(p, node->kids[0], &bits, &sgn) == 0) {
			/* T11-pre29: un-foldable test (the min/max
			 * choose-chain) — type both arms and answer
			 * their common type; both arms must type. */
			BlccNode *ta, *tb;

			if (node->n_kids == 2) {
				/* GNU a ?: b — the value arm is kid 0. */
				return blcc_expr_type_light(p, node->kids[0]);
			}
			ta = blcc_expr_type_light(p, node->kids[1]);
			tb = blcc_expr_type_light(p, node->kids[2]);
			if (ta == 0 || tb == 0) {
				return 0;
			}
			ta = blcc_unqual(ta);
			tb = blcc_unqual(tb);
			if (ta->kind == BLCC_AST_BUILTIN_TYPE
			    && tb->kind == BLCC_AST_BUILTIN_TYPE) {
				const char *nm;
				BlccNode *la = blcc_promote_light(p, ta);
				BlccNode *lb = blcc_promote_light(p, tb);

				if (la->text != 0 && lb->text != 0
				    && blcc_uac_name_light(la->text,
				        lb->text, &nm)) {
					return ep_mint_bty(p, node, nm);
				}
				return 0;
			}
			if (ta->kind == BLCC_AST_PTR_TYPE
			    && tb->kind == BLCC_AST_PTR_TYPE) {
				const char *ka = ep_light_ptr_key(p, ta);
				const char *kb = ep_light_ptr_key(p, tb);

				if (ka != 0 && strcmp(ka, kb) == 0) {
					return ta;
				}
				return ep_mint_ptr(p, node,
				    ep_mint_bty(p, node, "void"));
			}
			if (ta->kind == tb->kind) {
				return ta;
			}
			return 0;
		}
		zero = bits == 0;
		if (node->n_kids == 2) {
			chosen = zero ? node->kids[1] : node->kids[0];
			other = zero ? 0 : node->kids[1];
		} else {
			chosen = zero ? node->kids[2] : node->kids[1];
			other = zero ? node->kids[1] : node->kids[2];
		}
		ty = blcc_expr_type_light(p, chosen);
		if (ty == 0) {
			return 0;
		}
		if (other == 0) {
			return ty;
		}
		ot = blcc_expr_type_light(p, other);
		if (ot == 0) {
			return ty;
		}
		ty = blcc_unqual(ty);
		ot = blcc_unqual(ot);
		if (ty->kind == BLCC_AST_PTR_TYPE && ot->kind == BLCC_AST_PTR_TYPE) {
			if (ep_light_null_ptr_const(p, chosen)) {
				return ot;
			}
			if (ep_light_null_ptr_const(p, other)) {
				return ty;
			}
			{
				const char *ka = ep_light_ptr_key(p, ty);
				const char *kb = ep_light_ptr_key(p, ot);

				if (ka != 0 && strcmp(ka, kb) == 0) {
					return ty;
				}
			}
			return ep_mint_ptr(p, node, ep_mint_bty(p, node, "void"));
		}
		return ty;
	}
	if (node->kind == BLCC_AST_GENERIC) {
		/* W10: the selection LAW is the shared compat face
		 * (parse_fold.c) — the mirror adds NO LOUD face: dup,
		 * un-typeable control or no-match answers None (the
		 * §8 gate sentences stay UNMOVED). */
		BlccNode *cty, *sel;

		if (blcc_generic_dup_light(p, node)) {
			return 0;
		}
		cty = blcc_expr_type_light(p, node->kids[0]);
		if (cty == 0) {
			return 0;
		}
		sel = blcc_generic_match_light(p, node,
		    blcc_lvalue_convert_light(p, cty));
		if (sel == 0) {
			return 0;
		}
		return blcc_expr_type_light(p, sel);
	}
	if (node->kind == BLCC_AST_IDENT) {
		sym = blcc_lookup(p, node->text);
		if (sym != 0 && sym->kind == BLCC_SYM_VAR) {
			if (sym->ty != 0 && sym->ty->kind == BLCC_AST_TYPE_OF
			    && (sym->ty->imm & 1) != 0 && sym->ty->n_kids > 0) {
				/* T11-pre29: lazy __auto_type — materialize
				 * through this mirror with value
				 * conversion (parser_core.py Ident arm). */
				ty = blcc_expr_type_light(p, sym->ty->kids[0]);
				if (ty == 0) {
					return 0;
				}
				ty = blcc_unqual(ty);
				if (ty->kind == BLCC_AST_ARRAY_TYPE) {
					return ep_mint_ptr(p, node,
					    blcc_unqual(ty->kids[0]));
				}
				return ty;
			}
			return blcc_unqual(sym->ty);
		}
		return 0;   /* fn/enum carry no expression TYPE here */
	}
	if (node->kind == BLCC_AST_CAST && node->n_kids == 2) {
		/* W3: the value of a cast is its TYPE; W10: the cast
		 * TYPE materializes through the light view. */
		return blcc_light_type_view(p, node->kids[0]);
	}
	if (node->kind == BLCC_AST_INDEX) {
		ty = blcc_expr_type_light(p, node->kids[0]);
		if (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
			ty = blcc_unqual(ty);
		}
		if (ty != 0 && (ty->kind == BLCC_AST_ARRAY_TYPE
		    || ty->kind == BLCC_AST_PTR_TYPE)) {
			return blcc_unqual(ty->kids[0]);
		}
		return 0;
	}
	if (node->kind == BLCC_AST_BINARY && node->n_kids == 2) {
		BlccNode *left = blcc_expr_type_light(p, node->kids[0]);
		BlccNode *right = blcc_expr_type_light(p, node->kids[1]);
		int is_ptr, is_ptr_r;

		if (node->text != 0
		    && (strcmp(node->text, "+") == 0
		        || strcmp(node->text, "-") == 0)) {
			is_ptr = left != 0
			    && left->kind == BLCC_AST_PTR_TYPE;
			is_ptr_r = right != 0
			    && right->kind == BLCC_AST_PTR_TYPE;
			if (is_ptr && !is_ptr_r) {
				return blcc_unqual(left);
			}
			if (strcmp(node->text, "+") == 0 && is_ptr_r && !is_ptr) {
				return blcc_unqual(right);
			}
			/* W17b: a FUNCTION base enters the same ptr
			 * test through the shipped decay view. */
			left = ep_fn_decay_light(p, node->kids[0], left);
			right = ep_fn_decay_light(p, node->kids[1], right);
			is_ptr = left != 0
			    && left->kind == BLCC_AST_PTR_TYPE;
			is_ptr_r = right != 0
			    && right->kind == BLCC_AST_PTR_TYPE;
			if (is_ptr && !is_ptr_r) {
				return blcc_unqual(left);
			}
			if (strcmp(node->text, "+") == 0 && is_ptr_r && !is_ptr) {
				return blcc_unqual(right);
			}
		}
		return ep_arith_ty_light(p, node, left, right);
	}
	if (node->kind == BLCC_AST_SELECT) {
		ty = blcc_expr_type_light(p, node->kids[0]);
		if (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
			ty = blcc_unqual(ty);
		}
		if (node->imm != 0 && ty != 0
		    && ty->kind == BLCC_AST_PTR_TYPE) {
			ty = blcc_unqual(ty->kids[0]);
		}
		if (ty != 0 && ty->kind == BLCC_AST_STRUCT_TYPE) {
			return ep_walk_field_type(p, ty->text, node->text);
		}
		return 0;
	}
	if (node->kind == BLCC_AST_CALL && node->n_kids >= 1) {
		/* W-AA: the NAMED fn rides the symbol return; every
		 * other callee DELEGATES to ep_call_target_ret — one
		 * home, never a restated decay law. */
		if (node->kids[0]->kind == BLCC_AST_IDENT) {
			sym = blcc_lookup(p, node->kids[0]->text);
			if (sym != 0 && sym->kind == BLCC_SYM_FN) {
				return sym->ty;
			}
		}
		return ep_call_target_ret(p,
		    blcc_expr_type_light(p, node->kids[0]));
	}
	if (node->kind == BLCC_AST_UNARY && node->text != 0
	    && strcmp(node->text, "*") == 0 && node->n_kids == 1) {
		ty = blcc_expr_type_light(p, node->kids[0]);
		if (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
			ty = blcc_unqual(ty);
		}
		if (ty != 0 && (ty->kind == BLCC_AST_PTR_TYPE
		    || ty->kind == BLCC_AST_ARRAY_TYPE)) {
			return blcc_light_type_view(p, ty->kids[0]);
		}
		return 0;
	}
	if (node->kind == BLCC_AST_STMT_EXPR) {
		/* W-AF {T1}: the group's type IS its LAST value; a
		 * value referring to group-locals answers None
		 * naturally (this mirror looks variables up in the
		 * OUTER scope only). */
		if ((node->imm & 1) != 0 && node->n_kids >= 1) {
			return blcc_expr_type_light(p,
			    node->kids[node->n_kids - 1]);
		}
		return 0;
	}
	if (node->kind == BLCC_AST_UNARY && node->text != 0
	    && strcmp(node->text, "&") == 0 && node->n_kids == 1) {
		/* W3 S22: ADDRESS-OF builds the pointer view;
		 * M6e {DOOR-4}: `&f` of a function designator
		 * points at the FuncType itself. */
		ty = blcc_expr_type_light(p, node->kids[0]);
		if (ty == 0 && node->kids[0]->kind == BLCC_AST_IDENT) {
			sym = blcc_lookup(p, node->kids[0]->text);
			if (sym != 0 && sym->kind == BLCC_SYM_FN
			    && sym->fty != 0
			    && sym->fty->kind == BLCC_AST_FUNC_TYPE) {
				ty = sym->fty;
			}
		}
		if (ty != 0) {
			return ep_mint_ptr(p, node, ty);
		}
		return 0;
	}
	return 0;
}
