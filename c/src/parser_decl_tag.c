/*
 * c/src/parser_decl_tag.c — struct/union/enum TAG definitions (packed-enum LEVER-2; the §1 row 12/13 judges ride the member face) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at);
void blcc_sink_add(BlccParser *p, BlccAttrSink *sink, const char *nm,
                   BlccNode *arg, const char *str);
const char *blcc_mint_anon(BlccParser *p, const Tok *t);
void blcc_tag_store(BlccParser *p, const char *ident, BlccNode **m, int m_n);
const char *blcc_tag_ref(BlccParser *p, const char *name, const Tok *t);
const char *blcc_tag_define(BlccParser *p, const char *name, const Tok *t);
const char *blcc_packed_lookup(BlccParser *p, const char *tag);
void blcc_packed_store(BlccParser *p, const char *tag, const char *tyname);
void blcc_tag_attr_add(BlccParser *p, const char *ident, const BlccAttr *a,
                       int n);
BlccNode *pd_mk_builtin(BlccParser *p, const Tok *t, const char *name);
Tok *pd_expect_punct(BlccParser *p, const char *text);
Tok *pd_expect_id(BlccParser *p);
int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int pd_parse_struct_members(BlccParser *p, int is_union, BlccNode ***m,
                                int *m_n);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

/* ---- struct/union/enum --------------------------------------------------- */

int parse_struct_type(BlccParser *p, BlccNode **out)
{
	Tok *tok = NEXT();                    /* struct / union */
	int is_union = strcmp(tok->text, "union") == 0;
	BlccAttrSink pre_sink;
	BlccAttrSink tsink;
	BlccNode **members = 0;
	int m_n = 0;
	const char *tag = 0;
	int named = 0, defined = 0;
	BlccNode *st;

	memset(&pre_sink, 0, sizeof(pre_sink));
	memset(&tsink, 0, sizeof(tsink));
	if (!blcc_skip_gnu_attrs(p, &pre_sink)) {
		return 0;
	}
	if (AT_P("{")) {
		tag = blcc_mint_anon(p, tok);   /* <anon@file:line#n> */
		if (tag == 0) {
			return 0;
		}
		named = 0;
	} else {
		Tok *t = pd_expect_id(p);

		if (t == 0) {
			return 0;
		}
		tag = t->text;
		named = 1;
	}
	if (ACC_P("{")) {
		int i;

		defined = 1;
		if (!pd_parse_struct_members(p, is_union, &members, &m_n)) {
			return 0;
		}
		if (!blcc_skip_gnu_attrs(p, &tsink)) {
			return 0;
		}
		/* prefix registers like the tail (M4 W2.5) */
		for (i = 0; i < pre_sink.n; i++) {
			blcc_sink_add(p, &tsink, pre_sink.a[i].nm,
			    pre_sink.a[i].arg, pre_sink.a[i].str);
		}
		for (i = 0; i < tsink.n; i++) {
			if (strcmp(tsink.a[i].nm, "mode") == 0) {
				/* a TAG definition is not the typedef
				 * owner — LOUD stands (found = mode
				 * name). */
				blcc_sema_f(p, tok, tsink.a[i].str,
				    "'__attribute__((mode))' changes "
				    "type width (measured mode(__word__) "
				    "on int is sizeof 8) and is not in "
				    "the subset (\xc2\xa7" "1 row 9)");
				return 0;
			}
		}
		if (named) {
			tag = blcc_tag_define(p, tag, tok);
			if (tag == 0) {
				return 0;
			}
		}
		blcc_tag_store(p, tag, members, m_n);
		if (tsink.n > 0) {
			blcc_tag_attr_add(p, tag, tsink.a, tsink.n);
		}
		{
			BlccNode *sd = blcc_ast_new(p->c,
			    BLCC_AST_STRUCT_DECL, 0, tok->line, tok->col);
			int i2;

			if (sd == 0) {
				return 0;
			}
			sd->text = tag;
			{
				int ip, packed = 0;

				for (ip = 0; ip < tsink.n; ip++) {
					if (strcmp(tsink.a[ip].nm, "packed") == 0) {
						packed = 1;
					}
				}
				sd->imm = (is_union ? 2 : 0) | 1
				    | (packed ? 4 : 0);  /* defined=1, packed */
			}
			for (i2 = 0; i2 < m_n; i2++) {
				blcc_ast_add(p->c, sd, members[i2]);
			}
			p->pending = (BlccNode **)blcc_grow(p, p->pending,
			    &p->cap_pending, p->n_pending + 1,
			    sizeof(BlccNode *));
			if (p->pending == 0) {
				return 0;
			}
			p->pending[p->n_pending++] = sd;
		}
		p->bare_type_ok = 1;
	} else if (AT_P(";")) {
		if (named) {
			tag = blcc_tag_ref(p, tag, tok);
		}
		{
			BlccNode *sd = blcc_ast_new(p->c,
			    BLCC_AST_STRUCT_DECL, 0, tok->line, tok->col);

			if (sd == 0) {
				return 0;
			}
			sd->text = tag;
			sd->imm = is_union ? 2 : 0;         /* defined=0 */
			p->pending = (BlccNode **)blcc_grow(p, p->pending,
			    &p->cap_pending, p->n_pending + 1,
			    sizeof(BlccNode *));
			if (p->pending == 0) {
				return 0;
			}
			p->pending[p->n_pending++] = sd;
		}
		p->bare_type_ok = 1;
	} else if (named) {
		tag = blcc_tag_ref(p, tag, tok);
	}
	st = blcc_ast_new(p->c, BLCC_AST_STRUCT_TYPE, 0, tok->line,
	    tok->col);
	if (st == 0) {
		return 0;
	}
	st->text = tag;
	st->imm = is_union ? 1 : 0;
	*out = st;
	return 1;
}

/* era _packed_enum_ty: the gcc underlying-type scan. */
static int packed_enum_ty(BlccParser *p, BlccNode **consts, int n,
                          const Tok *tok, const char **out)
{
	struct Cand { const char *name; __int128 lo, hi; };
	static const struct Cand CANDS[] = {
		{ "unsigned char", (__int128)0, (__int128)255 },
		{ "signed char", (__int128)-128, (__int128)127 },
		{ "unsigned short", (__int128)0, (__int128)65535 },
		{ "short", (__int128)-32768, (__int128)32767 },
		{ "unsigned" " int", (__int128)0, (__int128)4294967295LL },
		{ "int", (__int128)-2147483648LL, (__int128)2147483647LL },
		{ "unsigned" " long", (__int128)0,
			((__int128)1 << 64) - 1 },
		{ "long", -((__int128)1 << 63), ((__int128)1 << 63) - 1 },
		{ "unsigned __int128", (__int128)0,
			(((__int128)1 << 63) << 1) - 1 },
		{ "__int128", -(((__int128)1 << 63) << 1),
			(((__int128)1 << 63) << 1) - 1 }
	};
	int c, i;

	for (c = 0; c < 10; c++) {
		int ok = 1;

		for (i = 0; i < n; i++) {
			__int128 v = consts[i]->imm;

			if (v < CANDS[c].lo || v > CANDS[c].hi) {
				ok = 0;
				break;
			}
		}
		if (ok) {
			*out = CANDS[c].name;
			return 1;
		}
	}
	(void)tok;
	*out = 0;
	return 0;   /* the caller LOUDs */
}

int parse_enum_type(BlccParser *p, BlccNode **out)
{
	Tok *tok = NEXT();                    /* 'enum' */
	const char *etag = 0;
	BlccNode *int_ty;
	/* T11-pre: unbounded (was a 64 cap). */
	BlccNode **consts = 0;
	int n_consts = 0, const_cap = 0, i;
	long prev = 0;
	BlccAttrSink esink;

	memset(&esink, 0, sizeof(esink));
	if (PEEK()->kind == BLCC_TOK_ID) {
		etag = NEXT()->text;
	}
	int_ty = pd_mk_builtin(p, tok, "int");
	if (int_ty == 0) {
		return 0;
	}
	if (!ACC_P("{")) {
		const char *pk;

		if (AT_P(";")) {
			/* the TAG-ONLY declaration `enum ttu_flags;` */
			p->bare_type_ok = 1;
		}
		pk = etag != 0 ? blcc_packed_lookup(p, etag) : 0;
		if (pk != 0) {
			*out = pd_mk_builtin(p, tok, pk);
			return *out != 0;
		}
		*out = int_ty;
		return 1;
	}
	while (!AT_P("}")) {
		Tok *name;
		long value = prev;

		name = pd_expect_id(p);
		if (name == 0) {
			return 0;
		}
		if (ACC_P("=")) {
			if (!blcc_parse_int_constant(p, "'enum' initializer "
			    "must be an integer constant (\xc2\xa7" "4)",
			    &value)) {
				return 0;
			}
		}
		consts = blcc_grow(p, consts, &const_cap, n_consts + 1,
		    sizeof(BlccNode *));
		if (consts == 0) {
			return 0;
		}
		{
			BlccNode *w = blcc_ast_new(p->c, BLCC_AST_IDENT, 0,
			    name->line, name->col);

			if (w == 0) {
				return 0;
			}
			w->text = name->text;
			w->imm = value;
			consts[n_consts++] = w;
		}
		blcc_define(p, name->text, BLCC_SYM_ENUM, 0, 0, value, name);
		prev = value + 1;
		if (!ACC_P(",")) {
			break;
		}
	}
	if (pd_expect_punct(p, "}") == 0) {
		return 0;
	}
	if (!blcc_skip_gnu_attrs(p, &esink)) {
		return 0;
	}
	for (i = 0; i < esink.n; i++) {
		if (strcmp(esink.a[i].nm, "mode") == 0) {
			blcc_sema_f(p, tok, esink.a[i].str,
			    "'__attribute__((mode))' changes type width "
			    "(measured mode(__word__) on int is sizeof 8) "
			    "and is not in the subset "
			    "(\xc2\xa7" "1 row 9)");
			return 0;
		}
	}
	for (i = 0; i < esink.n; i++) {
		if (strcmp(esink.a[i].nm, "packed") == 0) {
			const char *nm2;

			if (!packed_enum_ty(p, consts, n_consts, tok, &nm2)) {
				blcc_sema_tok_m(p, tok, "no integer type can "
				    "represent the enumerators of '",
				    etag != 0 ? etag : "", "'");
				return 0;
			}
			{
				BlccNode *b = pd_mk_builtin(p, tok, nm2);

				if (b == 0) {
					return 0;
				}
				int_ty = b;
			}
			if (etag != 0) {
				blcc_packed_store(p, etag, int_ty->text);
			}
			break;
		}
	}
	{
		BlccNode *ed = blcc_ast_new(p->c, BLCC_AST_ENUM_DECL, 0,
		    tok->line, tok->col);

		if (ed == 0) {
			return 0;
		}
		for (i = 0; i < n_consts; i++) {
			blcc_ast_add(p->c, ed, consts[i]);
		}
		p->pending = (BlccNode **)blcc_grow(p, p->pending,
		    &p->cap_pending, p->n_pending + 1, sizeof(BlccNode *));
		if (p->pending == 0) {
			return 0;
		}
		p->pending[p->n_pending++] = ed;
	}
	p->bare_type_ok = 1;
	*out = int_ty;
	return 1;
}
