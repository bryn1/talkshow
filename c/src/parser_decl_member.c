/*
 * reason: the member-declaration walk (pd_parse_struct_members,
 * parser_core.py) is ONE law function (275 lines) — splitting it would be
 * a body edit; the HY2 law is TUs move, never law (card 13841).
 * c/src/parser_decl_member.c — the struct member DECLARATION list
 * (bitfield §1 row 12 + FAM §1 row 13 judges, the sema wall) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post);
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
long blcc_type_size_of(const char *name);
Tok *pd_expect_punct(BlccParser *p, const char *text);
int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);
int pd_parse_struct_members(BlccParser *p, int is_union, BlccNode ***m,
                                int *m_n);
int pd_parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);

/* §8 at a NODE position (the FAM judges ride the ArrayType node:
 * era _sema(m.type, ...) — pos.file/line/col live on the node). */
static void sema_node(BlccParser *p, const BlccNode *n, const char *found,
                      const char *msg)
{
	blcc_diag(p->c, "sema", p->path, n->line, n->col, found, "%s", msg);
}

static void sema_node_m(BlccParser *p, const BlccNode *n, const char *found,
                        const char *pre, const char *nm, const char *post)
{
	sema_node(p, n, found, blcc_msg(p, pre, nm, post));
}

static int bitfield_width(BlccParser *p, const char *name, BlccNode *unit,
                          const Tok *pos, long *out)
{
	long w;
	const char *uname;
	long usize;

	if (!blcc_parse_int_constant(p, "bitfield width", &w)) {
		return 0;
	}
	uname = unit->kind == BLCC_AST_BUILTIN_TYPE ? unit->text : 0;
	usize = uname != 0 ? blcc_type_size_of(uname) : -1;
	if (uname == 0 || strcmp(uname, "void") == 0
	    || strcmp(uname, "float") == 0 || strcmp(uname, "double") == 0) {
		blcc_sema_tok_m(p, pos, "bitfield unit '",
		    uname != 0 ? uname : "non-scalar",
		    "' is not a scalar integer type (\xc2\xa7" "1 row 12)");
		return 0;
	}
	if (w < 0) {
		char wn[16];
		long v = -w;
		int i = 0;
		char tmp[16];
		int m = 0;

		wn[i++] = '-';
		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		while (m > 0) {
			wn[i++] = tmp[--m];
		}
		wn[i] = '\0';
		blcc_sema_tok_m(p, pos, "negative width '", wn,
		    blcc_msg(p, "' for bit-field '", name != 0 ? name : "",
			"' (\xc2\xa7" "1 row 12, gcc error)"));
		return 0;
	}
	if (name != 0 && w == 0) {
		blcc_sema_tok_m(p, pos, "zero width for bit-field '", name,
		    "' (\xc2\xa7" "1 row 12, gcc error: only ANONYMOUS "
		    "fields may be : 0)");
		return 0;
	}
	if (w > usize * 8) {
		char bits[16];
		long v = usize * 8;
		int i = 0, m = 0;
		char tmp[16];

		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		while (m > 0) {
			bits[i++] = tmp[--m];
		}
		bits[i] = '\0';
		blcc_sema_tok_m(p, pos, "width of '", name != 0 ? name : "",
		    blcc_msg(p, "' exceeds its type (\xc2\xa7" "1 row 12: '",
			blcc_msg(p, uname, "' units are ", bits), " bits)"));
		return 0;
	}
	*out = w;
	return 1;
}

int pd_parse_struct_members(BlccParser *p, int is_union, BlccNode ***m,
                                int *m_n)
{
	/* T11-pre: unbounded member list (was a 64 cap that
	 * rejected wide kernel structs). */
	BlccNode **members = 0;
	int nm_ = 0, mem_cap = 0;
	/* the flat-name namespace (promoted § law) */
	const char **seen = 0;
	int n_seen = 0, seen_cap = 0;
	int fam_at[8];
	int n_fam = 0;
	int i;

	while (!AT_P("}")) {
		BlccAttrSink bsink, msink;
		BlccNode *base;
		Tok *pos;

		memset(&bsink, 0, sizeof(bsink));
		memset(&msink, 0, sizeof(msink));
		if (ACC_P(";")) {
			continue;
		}
		base = pd_parse_base_type(p, &bsink, 0);
		if (base == 0) {
			return 0;
		}
		if (base->kind == BLCC_AST_STRUCT_TYPE && AT_P(";")) {
			Tok *semi = NEXT();

			if (strlen(base->text) > 5
			    && strncmp(base->text, "<anon@", 6) == 0) {
				/* ANONYMOUS inline member: names promote */
				int n2 = 0;
				BlccNode **inner = blcc_tag_members(p,
				    base->text, &n2);
				int i;

				for (i = 0; inner != 0 && i < n2; i++) {
					const char *fnm = inner[i]->text;
					int j, flat[64];
					(void)flat;

					if (fnm == 0) {
						continue;
					}
					/* one level (the corpus: flat
					 * inline members) */
					for (j = 0; j < n_seen; j++) {
						if (strcmp(seen[j],
						    fnm) == 0) {
							break;
						}
					}
					if (j < n_seen) {
						blcc_sema_tok_m(p, semi,
						    "duplicate member '",
						    fnm, "'");
						return 0;
					}
					seen = blcc_grow(p, seen, &seen_cap,
					    n_seen + 1, sizeof(const char *));
					if (seen == 0) {
						return 0;
					}
					seen[n_seen++] = fnm;
				}
				{
					BlccNode *w = blcc_ast_new(p->c,
					    BLCC_AST_IDENT, 0, semi->line,
					    semi->col);

					if (w == 0) {
						return 0;
					}
					w->text = 0;
					w->imm = 0;
					blcc_ast_add(p->c, w, base);
					members = blcc_grow(p, members,
					    &mem_cap, nm_ + 1,
					    sizeof(BlccNode *));
					if (members == 0) {
						return 0;
					}
					members[nm_++] = w;
				}
			}
			/* tagged specifier with NO declarator: no member */
			continue;
		}
		pos = PEEK();
		while (1) {
			const char *name;
			BlccNode *ty = 0;
			int is_fn = 0;
			long width = -1;     /* stored +1: -1 => era None */

			memset(&msink, 0, sizeof(msink));
			if (AT_P(":")) {
				/* ANONYMOUS bitfield `: w` */
				NEXT();
				name = 0;
				ty = base;
				if (!bitfield_width(p, 0, base, pos,
				    &width)) {
					return 0;
				}
			} else {
				if (!pd_parse_declarator(p, base, "member",
				    &msink, &name, &ty, &is_fn)) {
					return 0;
				}
				if (name == 0) {
					blcc_perr_m(p, pos, "struct member "
					    "needs a name", 0, 0);
					return 0;
				}
				if (is_fn) {
					blcc_perr_m(p, pos, "struct member "
					    "with 'function' type is a "
					    "gcc ERROR "
					    "(\xc2\xa7" "4)", 0, 0);
					return 0;
				}
				if (ACC_P(":")) {
					if (!bitfield_width(p, name, ty, pos,
					    &width)) {
						return 0;
					}
				}
			}
			if (name != 0) {
				int j, k;

				for (j = 0; j < n_seen; j++) {
					if (strcmp(seen[j], name) == 0) {
						break;
					}
				}
				if (j < n_seen) {
					blcc_sema_tok_m(p, pos,
					    "duplicate member '", name, "'");
					return 0;
				}
				seen = blcc_grow(p, seen, &seen_cap,
				    n_seen + 1, sizeof(const char *));
				if (seen == 0) {
					return 0;
				}
				seen[n_seen++] = name;
				for (k = 0; k < bsink.n + msink.n; k++) {
					BlccAttr *a = k < bsink.n
					    ? &bsink.a[k]
					    : &msink.a[k - bsink.n];

					if (strcmp(a->nm, "mode") == 0) {
						blcc_sema_f(p, pos, a->str,
						    "'__attribute__((mode))'"
						    " changes type width "
						    "(measured mode(__word__)"
						    " on int is sizeof 8) "
						    "and is not in the "
						    "subset (\xc2\xa7"
						    "1 row 9)");
						return 0;
					}
					if (strcmp(a->nm, "section") == 0) {
						blcc_sema_fm(p, pos, "section",
						    "section attribute not "
						    "allowed for '", name,
						    "' (\xc2\xa7" "1 row 9, "
						    "measured gcc rc1 twin)");
						return 0;
					}
				}
			}
			{
				BlccNode *w = blcc_ast_new(p->c,
				    BLCC_AST_IDENT, 0, pos->line, pos->col);

				if (w == 0) {
					return 0;
				}
				w->text = name;
				w->imm = width + 1;   /* 0 => width None */
				blcc_ast_add(p->c, w, ty);
				members = blcc_grow(p, members, &mem_cap,
				    nm_ + 1, sizeof(BlccNode *));
				if (members == 0) {
					return 0;
				}
				/* fam position tracking (m.type is the
				 * declarator's ArrayType fam) */
				if (ty != 0 && ty->kind
				    == BLCC_AST_ARRAY_TYPE && ty->imm == 1) {
					if (n_fam < 8) {
						fam_at[n_fam++] = nm_;
					}
				}
				members[nm_++] = w;
			}
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 0;
			}
			break;
		}
	}
	/* §1 row 13 FAM PLACEMENT law */
	{
		int i;

		for (i = 0; i < n_fam; i++) {
			BlccNode *w = members[fam_at[i]];
			BlccNode *mty = w->kids[0];

			if (is_union) {
				sema_node_m(p, mty, w->text,
				    "flexible array member in a union is a "
				    "gcc ERROR (\xc2\xa7" "1 row 13)", 0, 0);
				return 0;
			}
			if (fam_at[i] != nm_ - 1) {
				sema_node_m(p, mty, w->text,
				    "flexible array member '", w->text,
				    "' is not at the end "
				    "(\xc2\xa7" "1 row 13, gcc error)");
				return 0;
			}
		}
		if (n_fam > 0) {
			/* "structure has no named member besides the FAM" */
			int named_any = 0;
			int j;

			for (j = 0; j < nm_; j++) {
				if (members[j]->text != 0 && j != fam_at[0]) {
					named_any = 1;
				}
				if (members[j]->text == 0
				    && members[j]->kids[0]->kind
				    == BLCC_AST_STRUCT_TYPE) {
					int n2 = 0;
					BlccNode **inner = blcc_tag_members(p,
					    members[j]->kids[0]->text, &n2);
					int i2;

					for (i2 = 0; inner != 0
					    && i2 < n2; i2++) {
						if (inner[i2]->text != 0) {
							named_any = 1;
						}
					}
				}
			}
			if (!named_any) {
				BlccNode *w = members[fam_at[0]];
				BlccNode *mty = w->kids[0];

				sema_node(p, mty, w->text, "structure has "
				    "no named member besides the flexible "
				    "array member (\xc2\xa7" "1 row 13, "
				    "gcc: structure has no members)");
				return 0;
			}
		}
	}
	if (pd_expect_punct(p, "}") == 0) {
		return 0;
	}
	{
		BlccNode **arr = blcc_arena_alloc(&p->c->arena,
		    sizeof(BlccNode *) * (size_t)(nm_ > 0 ? nm_ : 1));

		if (arr == 0) {
			return 0;
		}
		for (i = 0; i < nm_; i++) {
			arr[i] = members[i];
		}
		*m = arr;
		*m_n = nm_;
	}
	return 1;
}
