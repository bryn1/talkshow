/*
 * c/src/parser_decl_param.c — pd_parse_params (fn decay, the aligned/section judges) + the param-wrap mint (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccNode *blcc_unqual(BlccNode *ty);
Tok *pd_expect_punct(BlccParser *p, const char *text);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);
int pd_parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn);
int pd_parse_params(BlccParser *p, DeclOp *op);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

static BlccNode *mk_param_wrap(BlccParser *p, const char *name,
                               BlccNode *ty, const Tok *t)
{
	BlccNode *w = blcc_ast_new(p->c, BLCC_AST_IDENT, 0, t->line,
	    t->col);

	if (w == 0) {
		return 0;
	}
	w->text = name;
	w->imm = 0;
	blcc_ast_add(p->c, w, ty);
	return w;
}

/* era pd_parse_params: the variadic/no_proto side channel rides p's slots
 * (the caller snapshots right after — the walk's op build does). */
int pd_parse_params(BlccParser *p, DeclOp *op)
{
	BlccNode **params = 0;
	int n_params = 0, cap = 0;

	p->params_variadic = 0;
	p->params_no_proto = 0;
	if (pd_expect_punct(p, "(") == 0) {
		return 0;
	}
	if (ACC_P(")")) {
		p->params_no_proto = 1;   /* `()` = NO parameter info */
		op->params = 0;
		op->n_params = 0;
		return 1;
	}
	if (AT_KW("void") && PEEKK(1)->kind == BLCC_TOK_PUNCT
	    && strcmp(PEEKK(1)->text, ")") == 0) {
		NEXT();
		NEXT();                    /* (void) says ZERO params */
		op->params = 0;
		op->n_params = 0;
		return 1;
	}
	while (1) {
		Tok *t = PEEK();
		BlccAttrSink psink;
		Tok *ppos;
		BlccNode *base;
		const char *name = 0;
		BlccNode *ty = 0;
		int is_fn = 0;
		int k;

		memset(&psink, 0, sizeof(psink));
		if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "...") == 0) {
			NEXT();
			if (pd_expect_punct(p, ")") == 0) {
				return 0;
			}
			p->params_variadic = 1;
			break;
		}
		ppos = t;
		if (AT_KW("register")) {
			NEXT();
			if (!blcc_skip_gnu_attrs(p, &psink)) {
				return 0;
			}
			if (AT_KW("register")) {
				blcc_sema_tok(p, PEEK(), "duplicate "
				    "'register' declaration specifier "
				    "(measured gcc ERROR twin)");
				return 0;
			}
		}
		base = pd_parse_base_type(p, &psink, 0);
		if (base == 0) {
			return 0;
		}
		if (!pd_parse_declarator(p, base, "param", &psink, &name, &ty,
		    &is_fn)) {
			return 0;
		}
		if (is_fn) {
			/* C 6.7.6.3p7: a function PARAM decays to pointer */
			BlccNode *ptr = blcc_ast_new(p->c,
			    BLCC_AST_PTR_TYPE, 0, ty->line, ty->col);

			if (ptr == 0) {
				return 0;
			}
			blcc_ast_add(p->c, ptr, ty);
			ty = ptr;
		}
		for (k = 0; k < psink.n; k++) {
			BlccAttr *a = &psink.a[k];

			if (strcmp(a->nm, "mode") == 0) {
				blcc_sema_f(p, ppos, a->str,
				    "'__attribute__((mode))' changes type "
				    "width (measured mode(__word__) on int "
				    "is sizeof 8) and is not in the subset "
				    "(\xc2\xa7""1 row 9)");
				return 0;
			}
			if (strcmp(a->nm, "section") == 0) {
				blcc_sema_fm(p, ppos,
				    name != 0 ? name : "({anonymous})",
				    "section attribute not allowed for '",
				    name != 0 ? name : "({anonymous})",
				    "' (\xc2\xa7""1 row 9, measured gcc "
				    "rc1 twin)");
				return 0;
			}
			if (strcmp(a->nm, "aligned") == 0) {
				/* the measured aligned law: POINTER
				 * aligned is a TYPE attribute (silent
				 * drop); scalar/array aligned is rc1. */
				int is_ptr = blcc_unqual(ty)->kind
				    == BLCC_AST_PTR_TYPE;

				if (!is_ptr) {
					blcc_sema_fm(p, ppos, "aligned",
					    "alignment may not be "
					    "specified for '",
					    name != 0 ? name
					    : "({anonymous})",
					    "' (gcc rc1 measured twin, "
					    "am_1/am_2/am_5/am_6)");
					return 0;
				}
			}
		}
		params = (BlccNode **)blcc_grow(p, params, &cap,
		    n_params + 1, sizeof(BlccNode *));
		if (params == 0) {
			return 0;
		}
		{
			BlccNode *w = mk_param_wrap(p, name, ty, ppos);

			if (w == 0) {
				return 0;
			}
			params[n_params++] = w;
		}
		if (ACC_P(",")) {
			continue;
		}
		break;
	}
	if (!p->params_variadic) {
		if (pd_expect_punct(p, ")") == 0) {
			return 0;
		}
	}
	op->params = params;
	op->n_params = n_params;
	return 1;
}
