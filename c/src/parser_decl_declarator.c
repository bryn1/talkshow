/*
 * c/src/parser_decl_declarator.c — the paren-aware declarator walk + _fold_ops (M4 W1 inside-out law) + the op chain + void-array judge (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * reason: one declarator-walk concern — splitting the op-chain walk
 * from _fold_ops would fragment the M4 W1 inside-out invariant.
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
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccNode *blcc_unqual(BlccNode *ty);
Tok *pd_expect_punct(BlccParser *p, const char *text);
Tok *pd_expect_id(BlccParser *p);
BlccNode *pd_xexpr(BlccParser *p);
void pd_skip_qualifiers(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_at_extension(BlccParser *p);
int pd_peek_past_run(BlccParser *p, int k);
int pd_ptr_run_is_type(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int pd_declarator_walk(BlccParser *p, const char *ctx,
                           BlccAttrSink *sink, const char **name,
                           void *ops_v);
BlccNode *pd_fold_ops(BlccParser *p, BlccNode *base, void *ops_v,
                          int fam_only, const char *ctx);
int pd_parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn);
int pd_parse_params(BlccParser *p, DeclOp *op);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

int pd_op_push(BlccParser *p, OpChain *c, DeclOp *op)
{
	c->a = (DeclOp *)blcc_grow(p, c->a, &c->cap, c->n + 1,
	    sizeof(DeclOp));
	if (c->a == 0) {
		return 0;
	}
	c->a[c->n++] = *op;
	return 1;
}

int void_array_judge(BlccParser *p, const Tok *at, BlccNode *el)
{
	el = blcc_unqual(el);
	if (el->kind == BLCC_AST_BUILTIN_TYPE && strcmp(el->text, "void") == 0) {
		blcc_sema_tok(p, at, "declaration as array of 'voids' is a "
		    "gcc ERROR (\xc2\xa7" "4 twin rc1)");
		return 0;
	}
	return 1;
}

/* ---- the declarator walk (M4 W1) ----------------------------------------- */


int pd_declarator_walk(BlccParser *p, const char *ctx,
                           BlccAttrSink *sink, const char **name,
                           void *ops_v)
{
	/* era composition law (verbatim, _declarator_walk docstring):
	 * ops(level) = [ptr x stars] + reversed(postfixes as they appear)
	 * + ops(child). The level assembles into a LOCAL chain trio and
	 * splices the result onto the caller's vector in that order. */
	OpChain *out = (OpChain *)ops_v;
	OpChain mine, post, c_ops;
	int stars = 0;
	Tok *nxt;
	Tok *pos0 = PEEK();   /* era pos0: EVERY ptr op rides it */
	int group;
	int i;

	memset(&mine, 0, sizeof(mine));
	memset(&post, 0, sizeof(post));
	memset(&c_ops, 0, sizeof(c_ops));
	*name = 0;
	while (1) {
		pd_skip_qualifiers(p);
		if (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p,
			    pd_ptr_run_is_type(p) ? 0 : sink)) {
				return 0;
			}
			continue;
		}
		{
			Tok *st = 0;
			DeclOp op;

			if (AT_P("*")) {
				st = NEXT();
			}
			if (st == 0) {
				break;
			}
			memset(&op, 0, sizeof(op));
			op.kind = 0;
			op.pos = pos0;
			if (!pd_op_push(p, &mine, &op)) {
				return 0;
			}
		}
		stars++;
	}
	pd_skip_qualifiers(p);
	if (AT_P("(") && (PEEKK(1)->kind == BLCC_TOK_KW
	    && (strcmp(PEEKK(1)->text, "__attribute__") == 0
	        || strcmp(PEEKK(1)->text, "__attribute") == 0
	        || strcmp(PEEKK(1)->text, "__extension__") == 0))) {
		/* the run rides INSIDE the opening paren: see through */
		nxt = PEEKK(pd_peek_past_run(p, 1));
	} else {
		nxt = PEEKK(1);
	}
	group = AT_P("(") && (nxt->kind == BLCC_TOK_ID
	    || (nxt->kind == BLCC_TOK_PUNCT
	        && (strcmp(nxt->text, "*") == 0
	            || strcmp(nxt->text, "(") == 0
	            || (strcmp(nxt->text, ")") == 0 && stars))));
	if (group) {
		NEXT();
		if (stars && AT_P(")")) {   /* abstract `(*)` group */
			/* name None, no child ops */
		} else {
			if (!pd_declarator_walk(p, ctx, sink, name,
			    &c_ops)) {
				return 0;
			}
		}
		if (pd_expect_punct(p, ")") == 0) {
			return 0;
		}
	} else {
		*name = 0;
		if (stars && AT_P(")")) {
			/* abstract tail */
		} else if (!(strcmp(ctx, "param") == 0 && (AT_P(")")
		    || AT_P(",") || AT_P("[")))) {
			Tok *idt = pd_expect_id(p);

			if (idt == 0) {
				return 0;
			}
			if (strcmp(idt->text, "__func__") == 0) {
				blcc_perr(p, idt, "expected identifier or "
				    "'(' before '__func__' \xe2\x80\x94"
				    " the implicit function-name object "
				    "is not declarable (gcc keyword law, "
				    "MC 12687)");
				return 0;
			}
			*name = idt->text;
		}
	}
	while (1) {
		if (AT_P("[")) {
			Tok *bracket = NEXT();
			DeclOp op;

			memset(&op, 0, sizeof(op));
			op.kind = 1;
			op.pos = bracket;
			/* C99 6.7.5.2/3 param arrays `[ static
			 * qual-opt size ]` (oracle W9): gated on
			 * ctx == "param"; else `static` LOUDs in
			 * pd_xexpr. `static` mandates a size;
			 * parsed-and-dropped (param decays). */
			if (strcmp(ctx, "param") == 0) {
				int forced = 0;

				if (AT_KW("static")) {
					NEXT();
					forced = 1;
				}
				pd_skip_qualifiers(p);
				if (AT_P("]") && forced) {
					blcc_perr(p, bracket,
					    "expected an expression before "
					    "']' — 'static' array declarators "
					    "require a size");
					return 0;
				}
			}
				if (!ACC_P("]")) {
					long fv;

					op.size = pd_xexpr(p);
					if (op.size == 0) {
						return 0;
					}
					if (pd_expect_punct(p, "]") == 0) {
						return 0;
					}
				/* T11-pre: a foldable size becomes an
				 * INT_LIT (codegen's array arm keys on
				 * it; `440+1` and friends must fold). */
				if (op.size->kind != BLCC_AST_INT_LIT
				    && blcc_fold_truthy(p, op.size, &fv)) {
					BlccNode *lit = blcc_ast_new(p->c,
					    BLCC_AST_INT_LIT, 0,
					    bracket->line, bracket->col);

					if (lit != 0) {
						lit->imm = fv;
						op.size = lit;
					}
				}
				}
			if (!pd_op_push(p, &post, &op)) {
				return 0;
			}
			continue;
		}
		if (AT_P("(")) {
			Tok *lp = PEEK();
			DeclOp op;

			memset(&op, 0, sizeof(op));
			op.kind = 2;
			op.pos = lp;
			if (!pd_parse_params(p, &op)) {
				return 0;
			}
			op.variadic = p->params_variadic;
			op.no_proto = p->params_no_proto;
			if (!pd_op_push(p, &post, &op)) {
				return 0;
			}
			continue;
		}
		break;
	}
	/* splice: [stars] + reversed(postfixes) + child ops */
	for (i = 0; i < mine.n; i++) {
		if (!pd_op_push(p, out, &mine.a[i])) {
			return 0;
		}
	}
	for (i = post.n - 1; i >= 0; i--) {
		if (!pd_op_push(p, out, &post.a[i])) {
			return 0;
		}
	}
	for (i = 0; i < c_ops.n; i++) {
		if (!pd_op_push(p, out, &c_ops.a[i])) {
			return 0;
		}
	}
	return 1;
}

/* era _fold_ops: the INSIDE-OUT fold of the walk's operator chain
 * onto the base (M4 W1). The LOUD twins (fn-returning-fn/-array,
 * array-of-fn, void arrays) ride this ONE formation home. */
BlccNode *pd_fold_ops(BlccParser *p, BlccNode *base, void *ops_v,
                          int fam_only, const char *ctx)
{
	OpChain *c = (OpChain *)ops_v;
	BlccNode *ty = base;
	int i;

	(void)ctx;
	for (i = 0; i < c->n; i++) {
		DeclOp *op = &c->a[i];

		if (op->kind == 0) {
			BlccNode *inner = ty, *ptr;

			ptr = blcc_ast_new(p->c, BLCC_AST_PTR_TYPE, 0,
			    op->pos->line, op->pos->col);
			if (ptr == 0) {
				return 0;
			}
			blcc_ast_add(p->c, ptr, inner);
			ty = ptr;
			continue;
		}
		if (op->kind == 1) {
			BlccNode *arr, *inner = ty;

			if (ty->kind == BLCC_AST_FUNC_TYPE) {
				blcc_sema_tok(p, op->pos, "'array' of "
				    "'function' elements is a gcc ERROR "
				    "(\xc2\xa7""4)");
				return 0;
			}
			if (!void_array_judge(p, op->pos, ty)) {
				return 0;
			}
			arr = blcc_ast_new(p->c, BLCC_AST_ARRAY_TYPE, 0,
			    op->pos->line, op->pos->col);
			if (arr == 0) {
				return 0;
			}
			arr->imm = (fam_only && op->size == 0) ? 1 : 0;
			blcc_ast_add(p->c, arr, inner);
			if (op->size != 0) {
				blcc_ast_add(p->c, arr, op->size);
			}
			ty = arr;
			continue;
		}
		{
			BlccNode *ft;
			int j;

			if (ty->kind == BLCC_AST_FUNC_TYPE) {
				blcc_sema_f(p, op->pos, "function",
				    "'function' returning a 'function' "
				    "is a gcc ERROR (\xc2\xa7""4)");
				return 0;
			}
			if (ty->kind == BLCC_AST_ARRAY_TYPE) {
				blcc_sema_f(p, op->pos, "function",
				    "'function' returning an 'array' "
				    "is a gcc ERROR (\xc2\xa7""4)");
				return 0;
			}
			ft = blcc_ast_new(p->c, BLCC_AST_FUNC_TYPE, 0,
			    op->pos->line, op->pos->col);
			if (ft == 0) {
				return 0;
			}
			ft->imm = (op->variadic ? 1 : 0)
			    | (op->no_proto ? 2 : 0);
			blcc_ast_add(p->c, ft, ty);
			for (j = 0; j < op->n_params; j++) {
				blcc_ast_add(p->c, ft, op->params[j]);
			}
			ty = ft;
		}
	}
	return ty;
}

/* ---- pd_parse_declarator + pd_parse_params ------------------------------------- */

static int declarator_walk_p(BlccParser *p, const char *ctx,
                             BlccAttrSink *sink, const char **name,
                             OpChain *ops)
{
	return pd_declarator_walk(p, ctx, sink, name, (void *)ops);
}

int pd_parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn)
{
	OpChain ops;
	int fam_only = 0;
	int n_unsized = 0, n_arr = 0, last_arr_unsized = 0, i;

	memset(&ops, 0, sizeof(ops));
	if (!declarator_walk_p(p, ctx, sink, name, &ops)) {
		return 0;
	}
	/* the member unsized-array law: fam_only = member ctx + exactly
	 * one unsized dim AND it is the LAST dim. */
	if (strcmp(ctx, "member") == 0) {
		int last_arr = -1;

		for (i = 0; i < ops.n; i++) {
			if (ops.a[i].kind == 1) {
				last_arr = i;
				n_arr++;
				if (ops.a[i].size == 0) {
					n_unsized++;
				}
			}
		}
		if (n_unsized > 0 && !(n_unsized == 1 &&
		    last_arr >= 0 && ops.a[last_arr].size == 0)) {
			/* non-FAM unsized member: the §5 wall */
			Tok *br = 0;
			int j;

			for (j = 0; j < ops.n; j++) {
				if (ops.a[j].kind == 1 &&
				    ops.a[j].size == 0) {
					br = ops.a[j].pos;
				}
			}
			(void)n_arr;
			blcc_sema_tok(p, br, "'array' members of a struct "
			    "must have a fixed size (\xc2\xa7""5)");
			return 0;
		}
		fam_only = n_unsized == 1;
	}
	*ty = pd_fold_ops(p, base, &ops, fam_only, ctx);
	if (*ty == 0) {
		return 0;
	}
	if (!blcc_skip_gnu_attrs(p, sink)) {
		return 0;
	}
	*is_fn = blcc_unqual(*ty)->kind == BLCC_AST_FUNC_TYPE;
	return 1;
}
