/*
 * c/src/parser_decl_cast.c — parse_type: the CAST/sizeof TYPE face (no sink — the layout class keeps its LOUD wall; quals TAKEN + WRAPPED) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"

/* row token faces (macro text copied verbatim from parser_stmt.c). */
#define AT_TS(s, txt) blcc_ts_at_punct(&(s)->s, txt)
#define NEXT() blcc_ts_next(&p->s)
#define PEEK() blcc_ts_peek(&p->s, 0)
#define PEEKK(k) blcc_ts_peek(&p->s, k)
#define PEEK1() blcc_ts_peek(&p->s, 1)
#define AT_P(txt) blcc_ts_at_punct(&p->s, txt)
#define ACC_P(txt) blcc_ts_accept_punct(&p->s, txt)
#define IS_KW(t, s) ((t)->kind == BLCC_TOK_KW && strcmp((t)->text, s) == 0)
#define AT_KW(s) IS_KW(PEEK(), s)


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
Tok *pd_expect_punct(BlccParser *p, const char *text);
BlccNode *pd_xexpr(BlccParser *p);
void pd_take_qualifiers(BlccParser *p, QualPair *out, int *n);
int blcc_at_attr(BlccParser *p);
int blcc_at_extension(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int void_array_judge(BlccParser *p, const Tok *at, BlccNode *el);
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);
int pd_declarator_walk(BlccParser *p, const char *ctx,
                           BlccAttrSink *sink, const char **name,
                           void *ops_v);
BlccNode *pd_fold_ops(BlccParser *p, BlccNode *base, void *ops_v,
                          int fam_only, const char *ctx);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

/* era parse_type (the CAST/sizeof TYPE face: no sink — the layout class
 * keeps its LOUD wall; quals are TAKEN + WRAPPED in this context). */
static void *ops_dummy(void *x) { return x; }

/* T11-pre83: a cast keeps a BARE expression typeof(expr) as TYPE_OF (the
 * golden oracle's lazy node — the cast-site wrap keys on the spelled
 * type); any typeof nested inside a pointer/array/qualified wrapper is
 * materialized eagerly as before so every other consumer sees the
 * concrete type. */
static BlccNode *pd_materialize_tyof(BlccParser *p, BlccNode *ty)
{
	long i;

	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_TYPE_OF) {
		BlccNode *resolved = ty->n_kids > 0
		    ? blcc_expr_type_light(p, ty->kids[0]) : 0;

		return resolved != 0 ? resolved : ty;
	}
	if (ty->kind == BLCC_AST_QUALIFIED || ty->kind == BLCC_AST_PTR_TYPE
	    || ty->kind == BLCC_AST_ARRAY_TYPE
	    || ty->kind == BLCC_AST_FUNC_TYPE) {
		for (i = 0; i < ty->n_kids; i++) {
			BlccNode *k = ty->kids[i];

			if (k != 0 && k->kind == BLCC_AST_TYPE_OF) {
				ty->kids[i] = pd_materialize_tyof(p, k);
			} else if (k != 0 && (k->kind == BLCC_AST_QUALIFIED
			    || k->kind == BLCC_AST_PTR_TYPE
			    || k->kind == BLCC_AST_ARRAY_TYPE
			    || k->kind == BLCC_AST_FUNC_TYPE)) {
				pd_materialize_tyof(p, k);
			}
		}
	}
	return ty;
}

BlccNode *pd_parse_type_cast(BlccParser *p)
{
	BlccNode *ty = pd_parse_base_type(p, 0, 1);
	OpChain ops;
	const char *name = 0;

	if (ty == 0) {
		return 0;
	}
	if (p->keep_typeof && ty->kind == BLCC_AST_TYPE_OF
	    && ty->n_kids > 0) {
		BlccNode *res = blcc_expr_type_light(p, ty->kids[0]);

		if (res != 0) {
			blcc_tyof_set_resolved(ty, res);
		}
	}
	while (1) {
		Tok *star, *lb;

		if (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p, 0)) {
				return 0;
			}
			continue;
		}
		star = 0;
		if (AT_P("*")) {
			BlccNode *pointee = ty, *ptr;

			star = NEXT();
			ptr = blcc_ast_new(p->c, BLCC_AST_PTR_TYPE, 0,
			    star->line, star->col);
			if (ptr == 0) {
				return 0;
			}
			/* the era PtrType(star.loc, ty): the OLD type is the
			 * pointee kid — the compat law (§2.12) reads it; the
			 * prior port dropped it (latent: no T5c dump row
			 * reached a cast-face pointer). */
			blcc_ast_add(p->c, ptr, pointee);
			ty = ptr;
			{
				QualPair q[8];
				int nq = 0;
				int i;

				pd_take_qualifiers(p, q, &nq);
				for (i = 0; i < nq; i++) {
					BlccNode *w = blcc_ast_new(p->c,
					    BLCC_AST_QUALIFIED, 0,
					    q[i].t->line, q[i].t->col);

					if (w == 0) {
						return 0;
					}
					w->text = q[i].q;
					blcc_ast_add(p->c, w, ty);
					ty = w;
				}
			}
			continue;
		}
		lb = PEEK();
		if (lb->kind == BLCC_TOK_PUNCT && strcmp(lb->text, "[") == 0) {
			BlccNode *size = 0;

			NEXT();
			if (!ACC_P("]")) {
				size = pd_xexpr(p);
				if (size == 0) {
					return 0;
				}
				if (pd_expect_punct(p, "]") == 0) {
					return 0;
				}
			}
			if (!void_array_judge(p, lb, ty)) {
				return 0;
			}
			{
				BlccNode *arr = blcc_ast_new(p->c,
				    BLCC_AST_ARRAY_TYPE, 0, lb->line,
				    lb->col);

				if (arr == 0) {
					return 0;
				}
				arr->imm = 0;
				blcc_ast_add(p->c, arr, ty);
				if (size != 0) {
					blcc_ast_add(p->c, arr, size);
				}
				ty = arr;
			}
			continue;
		}
		if (AT_P("(")) {
			Tok *nxt = PEEKK(1);

			if (nxt->kind == BLCC_TOK_PUNCT
			    && (strcmp(nxt->text, "*") == 0
			        || strcmp(nxt->text, "(") == 0
			        || strcmp(nxt->text, ")") == 0)) {
				memset(&ops, 0, sizeof(ops));
				if (!pd_declarator_walk(p, "cast", 0, &name, ops_dummy(&ops))) {
					return 0;
				}
				if (p->keep_typeof && ty != 0
				    && ty->kind != BLCC_AST_TYPE_OF) {
					pd_materialize_tyof(p, ty);
				}
				return pd_fold_ops(p, ty, &ops, 0, "cast");
			}
		}
		if (p->keep_typeof && ty != 0
		    && ty->kind != BLCC_AST_TYPE_OF) {
			pd_materialize_tyof(p, ty);
		}
		return ty;
	}
}
