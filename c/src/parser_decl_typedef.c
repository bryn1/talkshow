/*
 * c/src/parser_decl_typedef.c — _parse_typedef + the fn-spine/ext-ref decl-list laws + the parse-decl out-vector face (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at);
BlccSym *blcc_define_fn(BlccParser *p, const char *name, BlccNode *fty,
                        const Tok *pos);
void blcc_tag_attr_add(BlccParser *p, const char *ident, const BlccAttr *a,
                       int n);
BlccNode *blcc_unqual(BlccNode *ty);
int blcc_fn_redecl_law(BlccParser *p, const char *name, BlccNode *fty,
                       int is_static, const Tok *pos);
void blcc_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                      BlccNode *ty);
Tok *pd_expect_punct(BlccParser *p, const char *text);
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);
int pd_parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn);
void pd_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                        BlccNode *ty);
int pd_fn_spine_law(BlccParser *p, const char *name, BlccNode *fty,
                        int is_static, const Tok *pos);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

/* ---- out vector (parse_decl result; ONE non-reentrant face) ------------ */

BlccNode **pd_g_out;
int pd_g_out_n, pd_g_out_cap;

void pd_o_add(BlccParser *p, BlccNode *n)
{
	pd_g_out = (BlccNode **)blcc_grow(p, pd_g_out, &pd_g_out_cap, pd_g_out_n + 1,
	    sizeof(BlccNode *));
	if (pd_g_out == 0) {
		return;
	}
	pd_g_out[pd_g_out_n++] = n;
}

/* era _ext_refs: the W-U deferral ledger. T5d made it REAL: the recorder
 * lives in parser_stmt.c (the ledger data + the TU-end bind are ONE
 * home); this seam is the era `_ext_refs.setdefault` face. */
void pd_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                        BlccNode *ty)
{
	blcc_ext_ref_add(p, name, at, ty);
}

/* era _define_fn_symbol: a name that EXISTS as a non-fn is the gcc rc1
 * twin; the ledger law runs first (known name: law only). */
int pd_fn_spine_law(BlccParser *p, const char *name, BlccNode *fty,
                        int is_static, const Tok *pos)
{
	BlccSym *sym = blcc_lookup(p, name);

	if (sym != 0 && sym->kind != BLCC_SYM_FN) {
		blcc_sema_fm(p, pos, name, "'", name,
		    "' redeclared as different kind of symbol (gcc rc1 "
		    "twin)");
		return 0;
	}
	if (!blcc_fn_redecl_law(p, name, fty, is_static, pos)) {
		return 0;
	}
	return blcc_define_fn(p, name, fty, pos) != 0;
}

/* ---- _parse_typedef ------------------------------------------------------ */

int pd_parse_typedef(BlccParser *p, BlccAttrSink *pre_sink)
{
	BlccAttrSink spec_sink;
	BlccNode *base;
	int pmark = p->n_pending;

	memset(&spec_sink, 0, sizeof(spec_sink));
	base = pd_parse_base_type(p, &spec_sink, 0);
	if (base == 0) {
		return 0;
	}
	{
		int i;

		for (i = pmark; i < p->n_pending; i++) {
			pd_o_add(p, p->pending[i]);
		}
		p->n_pending = pmark;
	}
	while (1) {
		Tok *pos = PEEK();
		BlccAttrSink tsink;
		const char *name = 0;
		BlccNode *ty = 0;
		int is_fn = 0;

		memset(&tsink, 0, sizeof(tsink));
		if (!pd_parse_declarator(p, base, "typedef", &tsink, &name,
		    &ty, &is_fn)) {
			return 0;
		}
		(void)is_fn;
		{
			BlccNode *u = blcc_unqual(ty);
			int bare = ty == base;
			int k;

			if (bare && u->kind == BLCC_AST_PTR_TYPE
			    && u->kids[0]->kind == BLCC_AST_FUNC_TYPE) {
				blcc_perr(p, pos, "'function pointer' "
				    "typedef chain (row 1h) is not in the "
				    "subset (\xc2\xa7""5 LOUD twin)");
				return 0;
			}
			/* section is rc1-twin LOUD at this owner; the
			 * layout class on a bare struct tag REGISTERS
			 * (spec+tail only — the pre-KW run rides a
			 * judge-only pass: gcc IGNORES it, am_10). */
			for (k = 0; k < pre_sink->n; k++) {
				if (strcmp(pre_sink->a[k].nm,
				    "section") == 0) {
					blcc_sema_fm(p, pos, "section",
					    "section attribute not "
					    "allowed for '", name,
					    "' (\xc2\xa7""1 row 9, "
					    "measured gcc rc1 twin)");
					return 0;
				}
			}
			for (k = 0; k < spec_sink.n + tsink.n; k++) {
				BlccAttr *a = k < spec_sink.n
				    ? &spec_sink.a[k]
				    : &tsink.a[k - spec_sink.n];

				if (strcmp(a->nm, "section") == 0) {
					blcc_sema_fm(p, pos, "section",
					    "section attribute not "
					    "allowed for '", name,
					    "' (\xc2\xa7""1 row 9, "
					    "measured gcc rc1 twin)");
					return 0;
				}
				if (strcmp(a->nm, "mode") == 0) {
					blcc_sema_f(p, pos, a->str,
					    "'__attribute__((mode))' "
					    "changes type width (measured "
					    "mode(__word__) on int is "
					    "sizeof 8) and is not in the "
					    "subset (\xc2\xa7""1 row 9)");
					return 0;
				}
			}
			if (bare && u->kind == BLCC_AST_STRUCT_TYPE) {
				BlccAttr reg[16];
				int nr = 0;

				for (k = 0; k < spec_sink.n; k++) {
					reg[nr++] = spec_sink.a[k];
				}
				for (k = 0; k < tsink.n; k++) {
					reg[nr++] = tsink.a[k];
				}
				if (nr > 0) {
					blcc_tag_attr_add(p, u->text, reg,
					    nr);
				}
			}
		}
		{
			BlccNode *td = blcc_ast_new(p->c,
			    BLCC_AST_TYPEDEF_DECL, 0, pos->line, pos->col);

			if (td == 0) {
				return 0;
			}
			td->text = name;
			blcc_ast_add(p->c, td, ty);
			pd_o_add(p, td);
		}
		/* era silent overwrite: a re-typedef replaces the synonym */
		if (!blcc_define(p, name, BLCC_SYM_TYPEDEF, ty, 0, 0, pos)) {
			return 0;
		}
		if (ACC_P(",")) {
			continue;
		}
		if (pd_expect_punct(p, ";") == 0) {
			return 0;
		}
		break;
	}
	return 1;
}
