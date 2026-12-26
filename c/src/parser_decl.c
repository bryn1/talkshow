/*
 * reason: parser-core declarator/initializer face (parser_core.py slice
 * B); SCHEDULED to split with the lead's post-T5 hygiene sweep
 * (expr_parser.c precedent).
 * c/src/parser_decl.c — the era declaration MACHINERY (M8 T5c, MC 13792
 * card 13834): the §1 row 9 attribute machine (_skip_gnu_attrs + the
 * W-J/W-K attribute-declaration law), the C11 static assertion, the
 * type face (parse_type/parse_base_type/_base_type_core with the
 * commutative spec-word loop), struct/union/enum definitions (bitfield
 * §1 row 12 + FAM §1 row 13 judges, packed-enum LEVER-2), the
 * paren-aware declarator walk + _fold_ops (M4 W1 inside-out law),
 * parse_params (fn decay, the aligned/section judges), parse_decl and
 * _parse_typedef, and the §1 row 10 initializer normalizer (desig
 * walk, slot model, positional-RESUME, ZeroFill pad, merge last-wins)
 * with the W15e/W18 unsized completions. STATE + laws: parser.c.
 * Raises = era DiagError: emit through blcc_diag + return 0; callers
 * propagate 0 immediately (the differential harness restarts the
 * script line, never resumes — the era raise face).
 */
#include "blcc/parser.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);
extern char *strncat(char *d, const char *s, size_t n);

/* shared with parser.c (the §8 faces + arena helpers) */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
const char *blcc_astr(BlccParser *p, const char *s);
const char *blcc_strip_us(BlccParser *p, const char *text);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                    const char *nm, const char *post);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post);
BlccScope *blcc_cur_scope(BlccParser *p);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at);
BlccSym *blcc_define_fn(BlccParser *p, const char *name, BlccNode *fty,
                        const Tok *pos);
int blcc_fn_redecl_law(BlccParser *p, const char *name, BlccNode *fty,
                       int is_static, const Tok *pos);
const char *blcc_tag_ref(BlccParser *p, const char *name, const Tok *t);
const char *blcc_tag_define(BlccParser *p, const char *name, const Tok *t);
const char *blcc_mint_anon(BlccParser *p, const Tok *t);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
void blcc_tag_store(BlccParser *p, const char *ident, BlccNode **m,
                    int m_n);
void blcc_tag_attr_add(BlccParser *p, const char *ident, const BlccAttr *a,
                       int n);
const char *blcc_packed_lookup(BlccParser *p, const char *tag);
void blcc_packed_store(BlccParser *p, const char *tag, const char *tyname);
int blcc_tag_packed(BlccParser *p, const char *ident);
long blcc_type_size_of(const char *name);
long blcc_csize(BlccParser *p, BlccNode *ty);
long blcc_calign(BlccParser *p, BlccNode *ty);
BlccNode *blcc_unqual(BlccNode *ty);
BlccScope *blcc_scope_cur(BlccParser *p);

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

/* ---- node constructors -------------------------------------------------- */

static BlccNode *tok_node(BlccParser *p, int kind, const Tok *t)
{
	return blcc_ast_new(p->c, kind, 0, t->line, t->col);
}

static BlccNode *mk_builtin(BlccParser *p, const Tok *t, const char *name)
{
	BlccNode *n = tok_node(p, BLCC_AST_BUILTIN_TYPE, t);

	if (n != 0) {
		n->text = name;
	}
	return n;
}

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

/* ---- out vector (parse_decl result; ONE non-reentrant face) ------------ */

static BlccNode **g_out;
static int g_out_n, g_out_cap;

static void o_add(BlccParser *p, BlccNode *n)
{
	g_out = (BlccNode **)blcc_grow(p, g_out, &g_out_cap, g_out_n + 1,
	    sizeof(BlccNode *));
	if (g_out == 0) {
		return;
	}
	g_out[g_out_n++] = n;
}

/* ---- token faces -------------------------------------------------------- */

#define AT_TS(s, txt) blcc_ts_at_punct(&(s)->s, txt)
#define NEXT() blcc_ts_next(&p->s)
#define PEEK() blcc_ts_peek(&p->s, 0)
#define PEEKK(k) blcc_ts_peek(&p->s, k)
#define AT_P(txt) blcc_ts_at_punct(&p->s, txt)
#define ACC_P(txt) blcc_ts_accept_punct(&p->s, txt)

#define IS_KW(t, s) ((t)->kind == BLCC_TOK_KW && strcmp((t)->text, s) == 0)
#define AT_KW(s) IS_KW(PEEK(), s)

static Tok *acc_kw(BlccParser *p, const char *w)
{
	if (AT_KW(w)) {
		return NEXT();
	}
	return 0;
}

static int at_kw2(BlccParser *p, const char *a, const char *b)
{
	Tok *t = PEEK();

	return t->kind == BLCC_TOK_KW
	    && (strcmp(t->text, a) == 0 || strcmp(t->text, b) == 0);
}

/* era expect_punct with the parser's own stream (same bytes as the T5b
 * expr face: "expected '%s'" at the offending token, phase parse). */
static Tok *pd_expect_punct(BlccParser *p, const char *text)
{
	Tok *t;

	if (AT_P(text)) {
		return NEXT();
	}
	t = PEEK();
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
	    "expected '%s'", text);
	return 0;
}

static Tok *pd_expect_id(BlccParser *p)
{
	Tok *t = PEEK();

	if (t->kind != BLCC_TOK_ID) {
		blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
		    "expected an identifier");
		return 0;
	}
	return NEXT();
}

/* era: p.expr.s IS p.s (ONE cursor). The C port keeps the streams as
 * struct fields; every crossing re-syncs the other side so both faces
 * advance the SAME position. BlccTS is a value struct: assignment is
 * the sync. */
/* push: the decl face drives, hand the cursor to the expression face. */
static void sync_push(BlccParser *p)
{
	p->expr.s = p->s;
}

/* pull: the expression face drove, hand the cursor back. */
static void sync_pull(BlccParser *p)
{
	p->s = p->expr.s;
}

static BlccNode *xexpr(BlccParser *p)
{
	BlccNode *n;

	sync_push(p);
	n = blcc_expr_assign(&p->expr);
	sync_pull(p);
	return n;
}

/* ---- qualifiers ---------------------------------------------------------- */

static const char *qual_map(const char *text)
{
	if (strcmp(text, "const") == 0) {
		return "const";
	}
	if (strcmp(text, "volatile") == 0 || strcmp(text, "__volatile__") == 0) {
		return "volatile";
	}
	if (strcmp(text, "restrict") == 0 || strcmp(text, "__restrict") == 0
	    || strcmp(text, "__restrict__") == 0) {
		return "restrict";
	}
	return 0;
}

static int is_qual_tok(Tok *t)
{
	return t->kind == BLCC_TOK_KW && qual_map(t->text) != 0;
}

/* era (qual, tok) pair list. */
typedef struct { const char *q; const Tok *t; } QualPair;

static void take_qualifiers(BlccParser *p, QualPair *out, int *n)
{
	while (is_qual_tok(PEEK())) {
		Tok *qt = NEXT();

		if (*n < 8) {
			out[*n].q = qual_map(qt->text);
			out[*n].t = qt;
			(*n)++;
		}
	}
}

static void skip_qualifiers(BlccParser *p)
{
	while (is_qual_tok(PEEK())) {
		NEXT();
	}
}

/* sorted(set(pairs)) wrap: dedup by qual name (keep first token), order
 * const < restrict < volatile (era sorted(set) on (qual, tok) tuples
 * orders by the qual word). */
static BlccNode *wrap_quals(BlccParser *p, BlccNode *ty, QualPair *q, int n)
{
	static const char *order[3] = { "const", "restrict", "volatile" };
	int k, i;

	for (k = 0; k < 3; k++) {
		const Tok *first = 0;

		for (i = 0; i < n; i++) {
			if (strcmp(q[i].q, order[k]) == 0) {
				first = q[i].t;
				break;
			}
		}
		if (first == 0) {
			continue;
		}
		{
			BlccNode *w = blcc_ast_new(p->c, BLCC_AST_QUALIFIED, 0,
			    first->line, first->col);

			if (w == 0) {
				return 0;
			}
			w->text = order[k];
			blcc_ast_add(p->c, w, ty);
			ty = w;
		}
	}
	return ty;
}

/* ---- starts_decl --------------------------------------------------------- */

static const char *const DECL_START_KW[] = {
	"char", "short", "int", "long", "void", "const", "struct", "enum",
	"static", "typedef", "extern", "float", "double", "union",
	"unsigned", "_" "Bool", "_Static_assert", "__int128", "signed",
	"__signed__", "__signed", "register", "inline", "__inline__",
	"__inline", "__typeof", "volatile", "__volatile__", "restrict",
	"__restrict", "__restrict__", "typeof", "__typeof__",
	"__extension__", "__auto_type"
};

int blcc_starts_decl(BlccParser *p)
{
	Tok *t = PEEK();
	int i;

	if (t->kind == BLCC_TOK_KW) {
		for (i = 0; i < 34; i++) {
			if (strcmp(t->text, DECL_START_KW[i]) == 0) {
				return 1;
			}
		}
	}
	if (blcc_at_attr(p) || IS_KW(t, "__extension__")) {
		return 1;
	}
	return t->kind == BLCC_TOK_ID && blcc_is_typename(p, t->text);
}

/* ---- the attribute machine (era _skip_gnu_attrs) ------------------------ */

int blcc_at_attr(BlccParser *p)
{
	Tok *t = PEEK();

	return (t->kind == BLCC_TOK_ID || t->kind == BLCC_TOK_KW)
	    && (strcmp(t->text, "__attribute__") == 0
	        || strcmp(t->text, "__attribute") == 0);
}

int blcc_at_extension(BlccParser *p)
{
	return IS_KW(PEEK(), "__extension__");
}

/* era _peek_past_run / _ptr_run_is_type (the W-I star-run law). */
static int peek_past_run(BlccParser *p, int k)
{
	Tok *t;

	(void)k;
	{
		int j = 0;
		int depth;

		while (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (blcc_at_extension(p)) {
				j++;
				continue;
			}
			/* __attribute__ ( ... ) : balanced skip */
			j++;   /* attr word */
			depth = 0;
			while (PEEKK(j)->kind != BLCC_TOK_EOF) {
				t = PEEKK(j);
				if (t->kind == BLCC_TOK_PUNCT
				    && strcmp(t->text, "(") == 0) {
					depth++;
				} else if (t->kind == BLCC_TOK_PUNCT
				    && strcmp(t->text, ")") == 0) {
					depth--;
					if (depth == 0) {
						break;
					}
				}
				j++;
			}
			j++;   /* past the closing ) */
		}
		while (is_qual_tok(PEEKK(j))) {
			j++;
		}
		return j;
	}
}

static int ptr_run_is_type(BlccParser *p)
{
	int k = peek_past_run(p, 0);
	Tok *t = PEEKK(k), *nxt;

	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "*") == 0) {
		return 1;
	}
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "(") == 0) {
		nxt = PEEKK(k + 1);
		if (nxt->kind == BLCC_TOK_ID) {
			return 0;   /* the parenthesized NAME: run precedes it */
		}
		if (nxt->kind == BLCC_TOK_PUNCT
		    && strcmp(nxt->text, "(") == 0
		    && PEEKK(k + 2)->kind == BLCC_TOK_ID) {
			return 0;
		}
		return 1;
	}
	return 0;
}

static void lower_copy(char *d, const char *s, size_t l)
{
	size_t i;

	for (i = 0; i < l; i++) {
		d[i] = (s[i] >= 'A' && s[i] <= 'Z') ? (char)(s[i] + 32)
		    : s[i];
	}
	d[l] = '\0';
}

static const char *mode_name(BlccParser *p, const char *text)
{
	const char *u = blcc_strip_us(p, text);
	size_t l = strlen(u);
	char *d = blcc_arena_alloc(&p->c->arena, l + 1);

	if (d == 0) {
		return 0;
	}
	lower_copy(d, u, l);
	return d;
}

static int in_layout(const char *nm)
{
	return strcmp(nm, "packed") == 0 || strcmp(nm, "aligned") == 0
	    || strcmp(nm, "aligned_with") == 0;
}

static BlccNode *blcc_parse_type(BlccParser *p);

int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out)
{
	Tok *t = PEEK();
	BlccNode *node;
	long v;

	node = xexpr(p);
	if (node == 0) {
		return 0;
	}
	if (blcc_fold_truthy(p, node, &v) == 0) {
		blcc_sema_tok(p, t, msg);
		return 0;
	}
	*out = v;
	return 1;
}

/* era _skip_gnu_attrs(sink): sink==0 = the no-sink posture. */
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink)
{
	Tok *tok, *name_tok, *mtok, *sn, *tgt;

	while (blcc_at_extension(p)) {
		NEXT();                        /* GNU no-op marker */
	}
	while (blcc_at_attr(p)) {
		tok = NEXT();
		if (pd_expect_punct(p, "(") == 0) {
			return 0;
		}
		if (pd_expect_punct(p, "(") == 0) {
			return 0;
		}
		while (!AT_P(")")) {
			name_tok = PEEK();
			if (name_tok->kind != BLCC_TOK_ID
			    && name_tok->kind != BLCC_TOK_KW) {
				blcc_perr_m(p, name_tok, "malformed "
				    "'__attribute__' list (\xc2\xa7"
				    "1 row 9)", 0, 0);
				return 0;
			}
			const char *nm = blcc_strip_us(p, name_tok->text);

			if (strcmp(nm, "mode") == 0) {
				if (sink == 0) {
					blcc_sema_f(p, tok, name_tok->text,
					    "'__attribute__((mode))' "
					    "changes type width (measured "
					    "mode(__word__) on int is "
					    "sizeof 8) and is not in the "
					    "subset (\xc2\xa7" "1 row 9)");
					return 0;
				}
				NEXT();          /* the attribute name */
				if (!ACC_P("(")) {
					blcc_perr_m(p, name_tok, "'mode' "
					    "attribute requires a "
					    "machine-mode argument "
					    "(\xc2\xa7" "1 row 9)", 0, 0);
					return 0;
				}
				mtok = PEEK();
				if (mtok->kind != BLCC_TOK_ID
				    && mtok->kind != BLCC_TOK_KW) {
					blcc_perr_m(p, mtok, "'mode' attribute "
					    "needs a machine-mode name "
					    "(\xc2\xa7" "1 row 9)", 0, 0);
					return 0;
				}
				blcc_sink_add(p, sink, "mode", 0,
				    mode_name(p, mtok->text));
				NEXT();
				if (pd_expect_punct(p, ")") == 0) {
					return 0;
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (in_layout(nm) && sink == 0) {
				char msg[192];

				if (strcmp(nm, "aligned_with") == 0) {
					strncpy(msg, "'__attribute__"
					    "((aligned_with))' is a "
					    "layout-class attribute and "
					    "is not in the subset ", 71);
					msg[71] = '\0';
					strncat(msg, "(\xc2\xa7" "1 row 9)", 9);
				} else {
					strncpy(msg, "'__attribute__(("
					    , 18);
					msg[18] = '\0';
					strncat(msg, nm, 24);
					strncat(msg, "))' is a layout-class "
					    "attribute and is not in the "
					    "subset ", 55);
					strncat(msg, "(\xc2\xa7" "1 row 9)",
					    9);
				}
				blcc_sema_f(p, tok, name_tok->text, msg);
				return 0;
			}
			if (strcmp(nm, "aligned_with") == 0) {
				/* 0 sites in the whole 5.10 tree: the
				 * honest LOUD class survives the M42 layout rule
				 * (fires WITH a sink too). */
				blcc_sema_f(p, tok, name_tok->text,
				    "'__attribute__((aligned_with))' "
				    "is a layout-class attribute and "
				    "is not in the subset "
				    "(\xc2\xa7" "1 row 9)");
				return 0;
			}
			if (in_layout(nm)) {
				NEXT();          /* consume the name */
				if (strcmp(nm, "aligned") == 0) {
					BlccNode *arg = 0;

					if (ACC_P("(")) {
						arg = xexpr(p);
					(void)0;
						if (arg == 0) {
							return 0;
						}
						if (pd_expect_punct(p,
						    ")") == 0) {
							return 0;
						}
					}
					blcc_sink_add(p, sink, "aligned",
					    arg, 0);
				} else {
					if (ACC_P("(")) {
						if (pd_expect_punct(p, ")")
						    == 0) {
							return 0;
						}
					}
					blcc_sink_add(p, sink,
					    strcmp(nm, "packed") == 0
					    ? "packed" : nm, 0, 0);
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			NEXT();                  /* generic consume */
			if (strcmp(nm, "alias") == 0 && sink != 0) {
				if (pd_expect_punct(p, "(") == 0) {
					return 0;
				}
				tgt = NEXT();
				if (tgt->kind != BLCC_TOK_STR) {
					blcc_perr_m(p, tgt, "'alias' "
					    "attribute needs a string "
					    "target name ", 0, 0);
					return 0;
				}
				if (pd_expect_punct(p, ")") == 0) {
					return 0;
				}
				/* strip the quote face (era text[1:-1]) */
				{
					char *d = blcc_arena_alloc(
					    &p->c->arena, tgt->len);

					if (d == 0) {
						return 0;
					}
					strncpy(d, tgt->text + 1,
					    tgt->len - 2);
					d[tgt->len - 2] = '\0';
					blcc_sink_add(p, sink, "alias", 0,
					    d);
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (strcmp(nm, "section") == 0 && sink != 0) {
				if (pd_expect_punct(p, "(") == 0) {
					return 0;
				}
				sn = NEXT();
				if (sn->kind != BLCC_TOK_STR) {
					blcc_perr_m(p, sn, "'section' "
					    "attribute argument not a "
					    "string constant "
					    "(\xc2\xa7" "1 row 9)", 0, 0);
					return 0;
				}
				if (pd_expect_punct(p, ")") == 0) {
					return 0;
				}
				{
					char *d = blcc_arena_alloc(
					    &p->c->arena, sn->len);

					if (d == 0) {
						return 0;
					}
					strncpy(d, sn->text + 1,
					    sn->len - 2);
					d[sn->len - 2] = '\0';
					blcc_sink_add(p, sink, "section", 0,
					    d);
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (strcmp(nm, "fallthrough") == 0 && sink != 0) {
				blcc_sink_add(p, sink, "fallthrough", 0, 0);
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (strcmp(nm, "used") == 0 || strcmp(nm, "weak") == 0
			    || strcmp(nm, "const") == 0
			    || strcmp(nm, "pure") == 0
			    || strcmp(nm, "inline") == 0
			    || strcmp(nm, "gnu_inline") == 0
			    || strcmp(nm, "unused") == 0
			    || strcmp(nm, "cold") == 0
			    || strcmp(nm, "noreturn") == 0
			    || strcmp(nm, "error") == 0
			    || strcmp(nm, "hidden") == 0
			    || strcmp(nm, "visible") == 0
			    || strcmp(nm, "nothrow") == 0) {
				/* ignore class: optional (...) consume */
				if (ACC_P("(")) {
					int depth = 1;

					while (depth > 0
					    && PEEK()->kind
					        != BLCC_TOK_EOF) {
						Tok *t = NEXT();

						if (t->kind
						    == BLCC_TOK_PUNCT
						    && strcmp(t->text,
						    "(") == 0) {
							depth++;
						} else if (t->kind
						    == BLCC_TOK_PUNCT
						    && strcmp(t->text,
						    ")") == 0) {
							depth--;
						}
					}
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			/* unknown attr: consume ONE (...) or nothing,
			 * silent (the §1 row 9 ignore family). */
			if (ACC_P("(")) {
				int depth = 1;

				while (depth > 0 && PEEK()->kind
				    != BLCC_TOK_EOF) {
					Tok *t = NEXT();

					if (t->kind == BLCC_TOK_PUNCT
					    && strcmp(t->text,
					    "(") == 0) {
						depth++;
					} else if (t->kind == BLCC_TOK_PUNCT
					    && strcmp(t->text,
					    ")") == 0) {
						depth--;
					}
				}
			}
			if (!ACC_P(",")) {
				break;
			}
		}
		if (pd_expect_punct(p, ")") == 0) {
			return 0;
		}
		if (pd_expect_punct(p, ")") == 0) {
			return 0;
		}
	}
	return 1;
}

/* era _attr_decl_law: the ONE decider of the FT adjacency; RETURNS the
 * new _ft_run. */
int blcc_attr_decl_law(BlccParser *p, BlccAttrSink *sink, int at_file,
                         const Tok *pos, int prev_ft)
{
	int ft = 0, i;

	for (i = 0; i < sink->n; i++) {
		if (strcmp(sink->a[i].nm, "fallthrough") == 0) {
			ft = 1;
		}
	}
	if (!at_file && p->switch_depth == 0 && ft) {
		blcc_sema_f(p, pos, "fallthrough", "invalid use of attribute "
		    "'fallthrough' (\xc2\xa7" "1 row 9, measured gcc rc1 "
		    "twin)");
		return -1;   /* the raise */
	}
	if (at_file) {
		return 0;
	}
	if (!ft) {
		return prev_ft;
	}
	if (prev_ft) {
		blcc_sema_f(p, pos, "fallthrough", "invalid use of attribute "
		    "'fallthrough' \xe2\x80\x94" " a second consecutive "
		    "fallthrough attribute-declaration has no preceding "
		    "statement (gate F-1 law, gcc rc1 at the second, "
		    "ftc1/b1 grid)");
		return -1;   /* the raise */
	}
	return 1;
}

/* era _parse_static_assert: emits NOTHING. */
int blcc_parse_static_assert(BlccParser *p)
{
	Tok *t = PEEK();
	BlccNode *cond;
	const char *msg = 0;
	long v;

	NEXT();                                  /* the _Static_assert kw */
	if (pd_expect_punct(p, "(") == 0) {
		return 0;
	}
	cond = xexpr(p);
	if (cond == 0) {
		return 0;
	}
	if (ACC_P(",")) {
		Tok *mt = PEEK();

		if (mt->kind != BLCC_TOK_STR) {
			blcc_perr_m(p, mt, "expected string literal before"
			    " the _Static_assert message argument", 0, 0);
			return 0;
		}
		NEXT();
		{
			char *d = blcc_arena_alloc(&p->c->arena, mt->len);

			if (d == 0) {
				return 0;
			}
			strncpy(d, mt->text + 1, mt->len - 2);
			d[mt->len - 2] = '\0';
			msg = d;
		}
	}
	if (pd_expect_punct(p, ")") == 0) {
		return 0;
	}
	if (pd_expect_punct(p, ";") == 0) {
		return 0;
	}
	if (blcc_fold_truthy(p, cond, &v) == 0) {
		blcc_sema_tok(p, t, "expression in static assertion is not "
		    "constant (measured gcc twin, sa_j/sa_s)");
		return 0;
	}
	if (v == 0) {
		if (msg != 0) {
			blcc_sema_tok(p, t, blcc_msg(p, "static assertion "
			    "failed: \"", msg, "\" (measured gcc twin, "
			    "sa_a)"));
		} else {
			blcc_sema_tok(p, t, "static assertion failed "
			    "(measured gcc twin, sa_f)");
		}
		return 0;
	}
	return 1;
}

/* ---- the type face ------------------------------------------------------- */

/* forward: the declarator machinery + tag parsers */
static int declarator_walk(BlccParser *p, const char *ctx,
                           BlccAttrSink *sink, const char **name,
                           void *ops);
static BlccNode *fold_ops(BlccParser *p, BlccNode *base, void *ops,
                          int fam_only, const char *ctx);
static int parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn);
int parse_struct_type(BlccParser *p, BlccNode **out);
static int parse_struct_members(BlccParser *p, int is_union,
                                BlccNode ***m, int *m_n);
int parse_enum_type(BlccParser *p, BlccNode **out);

/* the declarator op chain */
typedef struct {
	int kind;          /* 0 ptr, 1 arr, 2 fn */
	Tok *pos;          /* '*' / '[' / '(' token */
	BlccNode *size;    /* arr */
	BlccNode **params; /* fn: param wrappers */
	int n_params;
	int variadic, no_proto;
} DeclOp;

typedef struct { DeclOp *a; int n, cap; } OpChain;

static int op_push(BlccParser *p, OpChain *c, DeclOp *op)
{
	c->a = (DeclOp *)blcc_grow(p, c->a, &c->cap, c->n + 1,
	    sizeof(DeclOp));
	if (c->a == 0) {
		return 0;
	}
	c->a[c->n++] = *op;
	return 1;
}

static BlccNode *parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);

static int void_array_judge(BlccParser *p, const Tok *at, BlccNode *el)
{
	el = blcc_unqual(el);
	if (el->kind == BLCC_AST_BUILTIN_TYPE && strcmp(el->text, "void") == 0) {
		blcc_sema_tok(p, at, "declaration as array of 'voids' is a "
		    "gcc ERROR (\xc2\xa7" "4 twin rc1)");
		return 0;
	}
	return 1;
}

/* era parse_type (the CAST/sizeof TYPE face: no sink — the layout class
 * keeps its LOUD wall; quals are TAKEN + WRAPPED in this context). */
static void *ops_dummy(void *x) { return x; }

static BlccNode *parse_type_cast(BlccParser *p)
{
	BlccNode *ty = parse_base_type(p, 0, 1);
	OpChain ops;
	const char *name = 0;

	if (ty == 0) {
		return 0;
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

				take_qualifiers(p, q, &nq);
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
				size = xexpr(p);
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
				if (!declarator_walk(p, "cast", 0, &name, ops_dummy(&ops))) {
					return 0;
				}
				return fold_ops(p, ty, &ops, 0, "cast");
			}
		}
		return ty;
	}
}

/* the hooks face (no-sink posture identical to the cast TYPE face). */
static BlccNode *hook_parse_type(void *ud)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *n;

	sync_pull(p);                    /* ride the expression cursor */
	n = parse_type_cast(p);
	sync_push(p);
	return n;
}

/* era base_type_core: the commutative spec-word machine. */
static int base_type_core(BlccParser *p, QualPair *quals, int *nq,
                          BlccAttrSink *sink, BlccNode **out)
{
	int longs = 0, unsigned_ = 0, signed_ = 0, is_bool = 0, is_void = 0;
	int has_char = 0, has_short = 0, has_int = 0, has_i128 = 0;
	Tok *t;

	/* re-enter head: attrs before the type word */
	while (blcc_at_attr(p) || blcc_at_extension(p)) {
		if (!blcc_skip_gnu_attrs(p, sink)) {
			return 0;
		}
	}
	t = PEEK();
	if (t->kind == BLCC_TOK_KW) {
		if (strcmp(t->text, "float") == 0
		    || strcmp(t->text, "double") == 0) {
			NEXT();              /* §1 row 14: storage parses */
			*out = mk_builtin(p, t, t->text);
			return *out != 0;
		}
		if (strcmp(t->text, "typeof") == 0
		    || strcmp(t->text, "__typeof__") == 0
		    || strcmp(t->text, "__typeof") == 0) {
			NEXT();
			if (pd_expect_punct(p, "(") == 0) {
				return 0;
			}
			if (blcc_starts_decl(p)) {
				/* the TYPE spelling materializes (M4
				 * W-AG COMMIT-TYPE law). */
				*out = parse_type_cast(p);
				if (*out == 0) {
					return 0;
				}
				return pd_expect_punct(p, ")") != 0;
			}
			/* the EXPR spelling is DEFERRED (T5d: the light
			 * mirror door; the corpus never drives it). */
			blcc_perr(p, t, "typeof expression form is not in "
			    "the T5c subset (DEFER, disclosed)");
			return 0;
		}
		if (strcmp(t->text, "struct") == 0
		    || strcmp(t->text, "union") == 0) {
			return parse_struct_type(p, out);
		}
		if (strcmp(t->text, "enum") == 0) {
			return parse_enum_type(p, out);
		}
	}
	if (is_qual_tok(t)) {
		take_qualifiers(p, quals, nq);
		while (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p, sink)) {
				return 0;
			}
		}
		t = PEEK();
	}
	/* the commutative spec-word loop */
	while (1) {
		while (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p, sink)) {
				return 0;
			}
		}
		while (is_qual_tok(PEEK())) {
			take_qualifiers(p, quals, nq);
			while (blcc_at_attr(p) || blcc_at_extension(p)) {
				if (!blcc_skip_gnu_attrs(p, sink)) {
					return 0;
				}
			}
		}
		t = PEEK();
		if (t->kind != BLCC_TOK_KW) {
			break;
		}
		if (strcmp(t->text, "void") == 0) {
			if (is_void) {
				blcc_sema_tok(p, t, "'void' repeated is a "
				    "gcc ERROR (\xc2\xa7" "1 row 2)");
				return 0;
			}
			is_void = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "_" "Bool") == 0) {
			if (is_bool) {
				blcc_sema_tok(p, t, "two or more data types "
				    "in declaration specifiers ('_" "Bool' "
				    "repeated) is a gcc ERROR "
				    "(\xc2\xa7" "1 row 2)");
				return 0;
			}
			if (unsigned_ || signed_) {
				blcc_sema_tok(p, t, "mixing a sign specifier "
				    "with '_" "Bool' is a gcc ERROR "
				    "(\xc2\xa7" "1 row 2: both 'unsigned' "
				    "and '_" "Bool' in declaration "
				    "specifiers)");
				return 0;
			}
			is_bool = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "unsigned") == 0) {
			if (is_bool || unsigned_ || signed_) {
				blcc_sema_tok(p, t, blcc_msg(p,
				    "'unsigned' combined with ",
				    is_bool ? "'" "_" "Bool'"
				    : "another sign specifier",
				    " is a gcc ERROR (\xc2\xa7" "1 row 2)"));
				return 0;
			}
			unsigned_ = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "signed") == 0
		    || strcmp(t->text, "__signed__") == 0
		    || strcmp(t->text, "__signed") == 0) {
			if (is_bool || unsigned_ || signed_) {
				blcc_sema_tok(p, t, blcc_msg(p,
				    "'signed' combined with ",
				    is_bool ? "'" "_" "Bool'"
				    : "another sign specifier",
				    " is a gcc ERROR (\xc2\xa7" "1 row 2)"));
				return 0;
			}
			signed_ = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "__int128") == 0) {
			if (has_i128) {
				blcc_sema_tok(p, t, "'__int128' repeated is a "
				    "gcc ERROR (\xc2\xa7" "1 row 2)");
				return 0;
			}
			has_i128 = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "char") == 0
		    || strcmp(t->text, "short") == 0
		    || strcmp(t->text, "int") == 0) {
			int *slot = strcmp(t->text, "char") == 0 ? &has_char
			    : strcmp(t->text, "short") == 0 ? &has_short
			    : &has_int;

			if (*slot) {
				char msg[192];

				strncpy(msg, "two or more data types in "
				    "declaration specifiers (", 44);
				msg[44] = '\0';
				strncat(msg, "'", 1);
				strncat(msg, t->text, 8);
				strncat(msg, "' repeated", 10);
				strncat(msg, ") is a gcc ERROR ", 17);
				strncat(msg, "(\xc2\xa7" "1 row 2)", 9);
				blcc_sema_tok(p, t, msg);
				return 0;
			}
			*slot = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "long") == 0) {
			longs++;
			if (longs > 2) {
				blcc_sema_tok(p, t, "'long long long' is too "
				    "long (\xc2\xa7" "1 row 2: three or "
				    "more 'long' is a gcc ERROR)");
				return 0;
			}
			NEXT();
			continue;
		}
		break;
	}
	/* the COMPOSE tail */
	if (is_bool || is_void || has_i128 || has_char || has_short
	    || has_int || longs) {
		int lenset = (has_char ? 1 : 0) + (has_short ? 1 : 0)
		    + (has_int ? 1 : 0) + (longs ? 1 : 0)
		    + (has_i128 ? 1 : 0);

		if (is_void && (unsigned_ || signed_)) {
			blcc_sema_tok(p, t, unsigned_
			    ? "both 'unsigned' and 'void' in declaration "
			      "specifiers is a gcc ERROR "
			      "(\xc2\xa7" "1 row 2)"
			    : "both 'signed' and 'void' in declaration "
			      "specifiers is a gcc ERROR "
			      "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if ((is_bool && has_i128) || (is_bool && (has_char
		    || has_short || has_int || longs))) {
			blcc_sema_tok(p, t, "two or more data types in "
			    "declaration specifiers (mixed) is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (has_i128 && (has_char || has_short || has_int || longs)) {
			blcc_sema_tok(p, t, "'__int128' combined with another "
			    "length word is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (lenset > 1) {
			/* join the length words in gcc order */
			static const char *const LENS[] = {
				"char", "short", "int", "long"
			};
			char joined[64];
			char msg[192];
			int first = 1, k;

			joined[0] = '\0';
			for (k = 0; k < 4; k++) {
				int on = k == 0 ? has_char : k == 1
				    ? has_short : k == 2 ? has_int : longs;

				if (!on) {
					continue;
				}
				if (!first) {
					strncat(joined, " and ", 5);
				}
				strncat(joined, "'", 1);
				strncat(joined, LENS[k], 8);
				strncat(joined, "'", 1);
				first = 0;
			}
			strncpy(msg, "two or more data types in "
			    "declaration specifiers (", 44);
			msg[44] = '\0';
			strncat(msg, joined, 60);
			strncat(msg, ") is a gcc ERROR ", 17);
			strncat(msg, "(\xc2\xa7" "1 row 2)", 9);
			blcc_sema_tok(p, PEEKK(0), msg);
			return 0;
		}
		if (longs && has_char) {
			blcc_sema_tok(p, PEEKK(0), "both 'long' and 'char' in "
			    "declaration specifiers is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (longs && has_short) {
			blcc_sema_tok(p, PEEKK(0), "both 'short' and 'long' in "
			    "declaration specifiers is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (is_bool) {
			*out = mk_builtin(p, PEEK(), "_" "Bool");
			return *out != 0;
		}
		if (is_void) {
			*out = mk_builtin(p, PEEK(), "void");
			return *out != 0;
		}
		if (has_i128) {
			*out = mk_builtin(p, PEEK(),
			    unsigned_ ? "unsigned __int128" : "__int128");
			return *out != 0;
		}
		{
			const char *nm;
			static const char *const LNN[] = {
				"long long", "long", "short", "char", "int"
			};

			nm = LNN[longs > 1 ? 0 : longs == 1 ? 1
			    : has_short ? 2 : has_char ? 3 : 4];
			if (unsigned_) {
				*out = mk_builtin(p, PEEK(),
				    blcc_msg(p, "unsigned ", nm, 0));
			} else if (signed_ && strcmp(nm, "char") == 0) {
				*out = mk_builtin(p, PEEK(), "signed char");
			} else {
				*out = mk_builtin(p, PEEK(), nm);
			}
			return *out != 0;
		}
	}
	t = PEEK();
	if (t->kind == BLCC_TOK_ID && blcc_is_typename(p, t->text)) {
		BlccSym *s = blcc_lookup(p, t->text);
		BlccNode *base = s->ty;

		NEXT();
		if (unsigned_ && base != 0
		    && base->kind == BLCC_AST_BUILTIN_TYPE
		    && (strcmp(base->text, "char") == 0
		        || strcmp(base->text, "short") == 0
		        || strcmp(base->text, "int") == 0
		        || strcmp(base->text, "long") == 0
		        || strcmp(base->text, "long long") == 0)) {
			/* the typedef carries the base; compose the
			 * unsigned view. */
			*out = mk_builtin(p, t,
			    blcc_msg(p, "unsigned ", base->text, 0));
			return *out != 0;
		}
		*out = base;
		return *out != 0;
	}
	if (unsigned_ || signed_) {
		/* bare sign word */
		*out = mk_builtin(p, t, unsigned_ ? "unsigned" " int" : "int");
		return *out != 0;
	}
	blcc_perr_m(p, t, "expected a type", 0, 0);
	return 0;
}

/* era parse_base_type. take_wrap distinguishes the SINK (declarator
 * owner) posture from the cast/sizeof TYPE posture (W13/M6k: take+wrap
 * rides the no-sink face; the object face keeps the trailing-qual DROP
 * except the star-form). */
static BlccNode *parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap)
{
	QualPair quals[8];
	int nq = 0;
	BlccNode *ty;
	int k;

	if (!blcc_skip_gnu_attrs(p, sink)) {
		return 0;
	}
	if (!base_type_core(p, quals, &nq, sink, &ty)) {
		return 0;
	}
	if (!blcc_skip_gnu_attrs(p, sink)) {
		return 0;
	}
	if (sink == 0 && take_wrap) {
		take_qualifiers(p, quals, &nq);
		if (!blcc_skip_gnu_attrs(p, sink)) {
			return 0;
		}
	} else {
		/* M6k K-4: the STAR-FORM take (trailing qual run followed
		 * by `*` qualifies the POINTEE). */
		k = 0;
		while (is_qual_tok(PEEKK(k))) {
			k++;
		}
		if (k > 0) {
			Tok *nx = PEEKK(k);

			if (nx->kind == BLCC_TOK_PUNCT
			    && strcmp(nx->text, "*") == 0) {
				take_qualifiers(p, quals, &nq);
			} else {
				skip_qualifiers(p);   /* the drop posture */
			}
		}
	}
	(void)take_wrap;
	return wrap_quals(p, ty, quals, nq);
}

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
		if (!parse_struct_members(p, is_union, &members, &m_n)) {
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
			sd->imm = (is_union ? 2 : 0) | 1;   /* defined=1 */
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
	BlccNode *consts[64];
	int n_consts = 0, i;
	long prev = 0;
	BlccAttrSink esink;

	memset(&esink, 0, sizeof(esink));
	if (PEEK()->kind == BLCC_TOK_ID) {
		etag = NEXT()->text;
	}
	int_ty = mk_builtin(p, tok, "int");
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
			*out = mk_builtin(p, tok, pk);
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
		if (n_consts >= 64) {
			blcc_perr(p, name, "enum constant overflow (T5c "
			    "bound)");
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
				BlccNode *b = mk_builtin(p, tok, nm2);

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

static int parse_struct_members(BlccParser *p, int is_union, BlccNode ***m,
                                int *m_n)
{
	BlccNode *members[64];
	int nm_ = 0;
	/* the flat-name namespace (promoted § law) */
	const char *seen[128];
	int n_seen = 0;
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
		base = parse_base_type(p, &bsink, 0);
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
					if (n_seen < 128) {
						seen[n_seen++] = fnm;
					}
				}
				if (nm_ < 64) {
					BlccNode *w = blcc_ast_new(p->c,
					    BLCC_AST_IDENT, 0, semi->line,
					    semi->col);

					if (w == 0) {
						return 0;
					}
					w->text = 0;
					w->imm = 0;
					blcc_ast_add(p->c, w, base);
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
				if (!parse_declarator(p, base, "member",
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
				if (n_seen < 128) {
					seen[n_seen++] = name;
				}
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
				if (nm_ >= 64) {
					blcc_perr(p, pos, "struct member "
					    "overflow (T5c bound)");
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

/* ---- the declarator walk (M4 W1) ----------------------------------------- */

static int parse_params(BlccParser *p, DeclOp *op);

static int declarator_walk(BlccParser *p, const char *ctx,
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
		skip_qualifiers(p);
		if (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p,
			    ptr_run_is_type(p) ? 0 : sink)) {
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
			if (!op_push(p, &mine, &op)) {
				return 0;
			}
		}
		stars++;
	}
	skip_qualifiers(p);
	if (AT_P("(") && (PEEKK(1)->kind == BLCC_TOK_KW
	    && (strcmp(PEEKK(1)->text, "__attribute__") == 0
	        || strcmp(PEEKK(1)->text, "__attribute") == 0
	        || strcmp(PEEKK(1)->text, "__extension__") == 0))) {
		/* the run rides INSIDE the opening paren: see through */
		nxt = PEEKK(peek_past_run(p, 1));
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
			if (!declarator_walk(p, ctx, sink, name,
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
			if (!ACC_P("]")) {
				op.size = xexpr(p);
				if (op.size == 0) {
					return 0;
				}
				if (pd_expect_punct(p, "]") == 0) {
					return 0;
				}
			}
			if (!op_push(p, &post, &op)) {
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
			if (!parse_params(p, &op)) {
				return 0;
			}
			op.variadic = p->params_variadic;
			op.no_proto = p->params_no_proto;
			if (!op_push(p, &post, &op)) {
				return 0;
			}
			continue;
		}
		break;
	}
	/* splice: [stars] + reversed(postfixes) + child ops */
	for (i = 0; i < mine.n; i++) {
		if (!op_push(p, out, &mine.a[i])) {
			return 0;
		}
	}
	for (i = post.n - 1; i >= 0; i--) {
		if (!op_push(p, out, &post.a[i])) {
			return 0;
		}
	}
	for (i = 0; i < c_ops.n; i++) {
		if (!op_push(p, out, &c_ops.a[i])) {
			return 0;
		}
	}
	return 1;
}


/* era _fold_ops: the INSIDE-OUT fold of the walk's operator chain
 * onto the base (M4 W1). The LOUD twins (fn-returning-fn/-array,
 * array-of-fn, void arrays) ride this ONE formation home. */
static BlccNode *fold_ops(BlccParser *p, BlccNode *base, void *ops_v,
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

/* ---- parse_declarator + parse_params ------------------------------------- */

static int declarator_walk_p(BlccParser *p, const char *ctx,
                             BlccAttrSink *sink, const char **name,
                             OpChain *ops)
{
	return declarator_walk(p, ctx, sink, name, (void *)ops);
}

static int parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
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
	*ty = fold_ops(p, base, &ops, fam_only, ctx);
	if (*ty == 0) {
		return 0;
	}
	if (!blcc_skip_gnu_attrs(p, sink)) {
		return 0;
	}
	*is_fn = blcc_unqual(*ty)->kind == BLCC_AST_FUNC_TYPE;
	return 1;
}

/* era parse_params: the variadic/no_proto side channel rides p's slots
 * (the caller snapshots right after — the walk's op build does). */
static int parse_params(BlccParser *p, DeclOp *op)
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
		base = parse_base_type(p, &psink, 0);
		if (base == 0) {
			return 0;
		}
		if (!parse_declarator(p, base, "param", &psink, &name, &ty,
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

/* ---- initializers (era parse_initializer + designators) ----------------- */

static BlccNode *parse_initializer(BlccParser *p);

/* desig display-string forms (the serializer face pinned by the
 * differential): items joined '|', f:x / i:N / r:A-B, non-literal '!'. */
static void fmt_idx(BlccParser *p, BlccNode *n, const char **out)
{
	long v;

	if (n != 0 && blcc_fold_truthy(p, n, &v)) {
		char tmp[24];
		char *d;
		int i = 0, m = 0;
		int neg = v < 0;

		if (neg) {
			v = -v;
		}
		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		d = blcc_arena_alloc(&p->c->arena, m + 2);
		if (d == 0) {
			*out = "!";
			return;
		}
		if (neg) {
			d[i++] = '-';
		}
		while (m > 0) {
			d[i++] = tmp[--m];
		}
		d[i] = '\0';
		*out = d;
		return;
	}
	*out = "!";
}

/* returns a Desig node chain (nested single-item) + display text. */
static int parse_designators(BlccParser *p, BlccNode **out)
{
	Tok *lb;
	BlccNode *node;

	if (ACC_P(".")) {
		Tok *id = pd_expect_id(p);

		if (id == 0) {
			return 0;
		}
		if (!parse_designators(p, &node)) {
			return 0;
		}
		{
			/* ONE node per designator segment (era list
			 * shape): the head text carries the FULL display
			 * chain, kids[0] rides the deeper segment or the
			 * value — so norm can peel one level. */
			BlccNode *d = blcc_ast_new(p->c, BLCC_AST_DESIG, 0,
			    id->line, id->col);

			if (d == 0) {
				return 0;
			}
			d->imm = 0;                    /* item f */
			d->text = node->kind == BLCC_AST_DESIG
			    ? blcc_msg(p, "f:", id->text,
			        blcc_msg(p, "|", node->text, 0))
			    : blcc_msg(p, "f:", id->text, 0);
			blcc_ast_add(p->c, d, node);
			*out = d;
		}
		return 1;
	}
	lb = 0;
	if (AT_P("[")) {
		Tok *brk = NEXT();
		BlccNode *lo, *hi = 0;

		lo = xexpr(p);
		if (lo == 0) {
			return 0;
		}
		if (ACC_P("...")) {
			hi = xexpr(p);
			if (hi == 0) {
				return 0;
			}
		}
		if (pd_expect_punct(p, "]") == 0) {
			return 0;
		}
		if (!parse_designators(p, &node)) {
			return 0;
		}
		{
			const char *a, *b, *dis;

			fmt_idx(p, lo, &a);
			if (hi != 0) {
				fmt_idx(p, hi, &b);
				dis = blcc_msg(p, "r:", a,
				    blcc_msg(p, "-", b, 0));
			} else {
				dis = blcc_msg(p, "i:", a, 0);
			}
			{
				BlccNode *d = blcc_ast_new(p->c,
				    BLCC_AST_DESIG, 0, brk->line,
				    brk->col);

				if (d == 0) {
					return 0;
				}
				d->imm = hi != 0 ? 2 : 1;  /* r : i */
				d->text = node->kind == BLCC_AST_DESIG
				    ? blcc_msg(p, dis, "|", node->text)
				    : dis;
				blcc_ast_add(p->c, d, node);
				blcc_ast_add(p->c, d, lo);
				if (hi != 0) {
					blcc_ast_add(p->c, d, hi);
				}
				*out = d;
			}
		}
		return 1;
	}
	/* the chain ends: era expects '=' and the VALUE rides the leaf
	 * (kids[0] of the innermost Desig — always in slot order). */
	if (pd_expect_punct(p, "=") == 0) {
		return 0;
	}
	*out = parse_initializer(p);
	return *out != 0 ? 1 : 0;
}

/* era parse_initializer: pos = the '{' token (InitList/Desig ride it). */
static void set_desig_pos(BlccNode *d, const Tok *brace)
{
	while (d != 0 && d->kind == BLCC_AST_DESIG) {
		d->line = brace->line;
		d->col = brace->col;
		if (d->n_kids == 0 || d->kids[0]->kind != BLCC_AST_DESIG) {
			break;
		}
		d = d->kids[0];
	}
}

static BlccNode *parse_initializer(BlccParser *p)
{
	Tok *pos = PEEK();

	if (AT_P("{")) {
		Tok *brace = NEXT();
		BlccNode *list;
		BlccNode *items[64];
		int n = 0;

		while (!AT_P("}")) {
			if (AT_P(".") || AT_P("[")) {
				BlccNode *chain;

				if (!parse_designators(p, &chain)) {
					return 0;
				}
				if (chain == 0) {
					blcc_perr(p, PEEK(), "designator "
					    "expected "
					    "(\xc2\xa7""1 row 10)");
					return 0;
				}
				set_desig_pos(chain, brace);
				items[n++] = chain;
			} else {
				BlccNode *it = parse_initializer(p);

				if (it == 0) {
					return 0;
				}
				items[n++] = it;
			}
			if (!ACC_P(",")) {
				break;
			}
		}
		if (pd_expect_punct(p, "}") == 0) {
			return 0;
		}
		list = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0, pos->line,
		    pos->col);
		{
			int i;

			for (i = 0; i < n; i++) {
				blcc_ast_add(p->c, list, items[i]);
			}
		}
		return list;
	}
	return xexpr(p);
}

/* ---- the §1 row 10 normalizer -------------------------------------------- */

static int desig_code(const BlccNode *d)
{
	return (int)d->imm;
}

static BlccNode *desig_value(BlccNode *d)
{
	while (d->kids[0]->kind == BLCC_AST_DESIG) {
		d = d->kids[0];
	}
	return d->kids[0];
}

/* the tail chain (kids[0] if it is a Desig), else 0. */
static BlccNode *desig_tail(BlccNode *d)
{
	return d->kids[0]->kind == BLCC_AST_DESIG ? d->kids[0] : 0;
}

/* f-item field name: display "f:NAME[|...]" → copy of NAME. */
static const char *desig_field(BlccParser *p, BlccNode *d)
{
	const char *t = d->text + 2;   /* past "f:" */
	const char *bar = 0;
	size_t l = 0;
	char *cp;

	while (t[l] != '\0' && t[l] != '|') {
		l++;
	}
	(void)bar;
	cp = blcc_arena_alloc(&p->c->arena, l + 1);
	if (cp == 0) {
		return 0;
	}
	strncpy(cp, t, l);
	cp[l] = '\0';
	return cp;
}

static long desig_idx(BlccParser *p, BlccNode *node, const Tok *at)
{
	long v;

	if (blcc_fold_truthy(p, node, &v) == 0) {
		blcc_sema_tok(p, at, "array designator requires a constant "
		    "index (\xc2\xa7""1 row 10)");
		return -2;
	}
	if (v < 0) {
		blcc_sema_tok(p, at, "array designator index must be "
		    "non-negative (\xc2\xa7""1 row 10)");
		return -2;
	}
	return v;
}

/* flat field names of a tag, through anonymous struct members (T+7). */
static int flat_has_name(BlccParser *p, const char *tag, const char *name,
                         int depth)
{
	int n = 0;
	BlccNode **m;
	int i;

	if (depth > 8) {
		return 0;
	}
	m = blcc_tag_members(p, tag, &n);
	if (m == 0 || n < 0) {
		return 0;
	}
	for (i = 0; i < n; i++) {
		if (m[i]->text != 0 && strcmp(m[i]->text, name) == 0) {
			return 1;
		}
		if (m[i]->text == 0 && m[i]->n_kids > 0
		    && blcc_unqual(m[i]->kids[0])->kind
		    == BLCC_AST_STRUCT_TYPE) {
			if (flat_has_name(p, m[i]->kids[0]->text, name,
			    depth + 1)) {
				return 1;
			}
		}
	}
	return 0;
}

static int fam_slot_of(BlccNode *ty)
{
	return ty != 0 && ty->kind == BLCC_AST_ARRAY_TYPE && ty->imm == 1;
}

/* era _init_slots: the slot-view. Returns wrapper nodes (n slots); -1 =
 * the None posture. */
static BlccNode **init_slots(BlccParser *p, BlccNode *ty, int lit, int *n)
{
	BlccNode *u = blcc_unqual(ty);
	int n_m = 0, i, k;
	BlccNode **m, **slots;
	BlccNode *keep[64];

	*n = -1;
	if (u == 0 || u->kind != BLCC_AST_STRUCT_TYPE) {
		return 0;
	}
	m = blcc_tag_members(p, u->text, &n_m);
	if (m == 0 || n_m == -1) {
		return 0;
	}
	k = 0;
	for (i = 0; i < n_m; i++) {
		BlccNode *mt = m[i]->kids[0];

		if (m[i]->imm == 1) {     /* width-0 pad: NO init slot */
			continue;
		}
		if (m[i]->imm > 1) {      /* bitfield: unit type answers */
			keep[k++] = m[i];
			continue;
		}
		if (blcc_csize(p, mt) < 0 && lit && fam_slot_of(mt)) {
			/* the LIT flex arm: a ZERO-size slot (W15d) */
			keep[k++] = m[i];
			continue;
		}
		if (blcc_csize(p, mt) < 0) {
			return 0;         /* the §2.13 None posture */
		}
		keep[k++] = m[i];
	}
	slots = blcc_arena_alloc(&p->c->arena,
	    sizeof(BlccNode *) * (size_t)(k > 0 ? k : 1));
	if (slots == 0) {
		return 0;
	}
	for (i = 0; i < k; i++) {
		slots[i] = keep[i];
	}
	*n = k;
	return slots;
}

/* era _find_field_slot: named wins; else a promoted anon name (descend).
 * Returns the slot idx or -1 (with the era LOUD). */
static int find_field_slot(BlccParser *p, BlccNode **slots, int n,
                           BlccNode *ty, const char *name, const Tok *at,
                           int *descend)
{
	int i;

	*descend = 0;
	for (i = 0; i < n; i++) {
		if (slots[i]->text != 0 && strcmp(slots[i]->text, name) == 0) {
			return i;
		}
	}
	for (i = 0; i < n; i++) {
		BlccNode *st = blcc_unqual(slots[i]->kids[0]);

		if (slots[i]->text == 0 && st->kind == BLCC_AST_STRUCT_TYPE
		    && flat_has_name(p, st->text, name, 1)) {
			*descend = 1;
			return i;
		}
	}
	blcc_sema_tok_m(p, at, "designator: no member '", name,
	    "' in the initialized aggregate (\xc2\xa7""1 row 10)");
	return -1;
}

/* era _merge_init: later designation overwrites leaf-by-leaf; ZeroFill
 * never erases. */
static BlccNode *merge_init(BlccParser *p, BlccNode *a, BlccNode *b,
                            BlccNode *pos)
{
	if (a == 0 || a->kind == BLCC_AST_ZERO_FILL) {
		return b;
	}
	if (b != 0 && b->kind == BLCC_AST_ZERO_FILL) {
		return a;
	}
	if (a->kind == BLCC_AST_INIT_LIST && b->kind == BLCC_AST_INIT_LIST) {
		BlccNode *out = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0,
		    pos->line, pos->col);
		long i, n = a->n_kids > b->n_kids ? a->n_kids : b->n_kids;

		if (out == 0) {
			return 0;
		}
		for (i = 0; i < n; i++) {
			BlccNode *x = i < a->n_kids ? a->kids[i] : 0;
			BlccNode *y = i < b->n_kids ? b->kids[i] : 0;
			BlccNode *zf;

			if (x == 0 || y == 0) {
				zf = blcc_ast_new(p->c, BLCC_AST_ZERO_FILL,
				    0, pos->line, pos->col);
				if (x == 0) {
					x = zf;
				}
				if (y == 0) {
					y = zf;
				}
			}
			blcc_ast_add(p->c, out,
			    merge_init(p, x, y, pos));
		}
		return out;
	}
	return b;
}

static BlccNode *norm_init_c(BlccParser *p, BlccNode *ty_in,
                             BlccNode *init_in, const Tok *at, int lit);
static int find_own_field(BlccParser *p, BlccNode *ty, const char *name);

/* the LIT door: the ExprParser compound-literal injection. */
static BlccNode *norm_init_lit_hook(void *ud, BlccNode *ty, BlccNode *init,
                                    const Tok *at)
{
	return norm_init_c((BlccParser *)ud, ty, init, at, 1);
}

/* the W15d flex-supplied refusal (the SAME §5 sentence the codegen
 * KEEP-law speaks; the lit door raises it BEFORE any store). */
static int fam_supplied_refuse(BlccParser *p, BlccNode **slots, int n,
                               BlccNode **items, int n_items, const Tok *at)
{
	int i;

	for (i = 0; i < n; i++) {
		if (!fam_slot_of(slots[i]->kids[0])) {
			continue;
		}
		if (i < n_items && items[i] != 0
		    && items[i]->kind != BLCC_AST_ZERO_FILL) {
			blcc_sema_f(p, at, "{", "a flexible array member "
			    "initializer is not in the subset "
			    "(\xc2\xa7""5 \xe2\x80\x94 \xc2\xa7""1 "
			    "row 13)");
			return 0;
		}
	}
	return 1;
}

static BlccNode *norm_init_c(BlccParser *p, BlccNode *ty_in,
                             BlccNode *init_in, const Tok *at, int lit)
{
	BlccNode *ty = blcc_unqual(ty_in);
	BlccNode *init = init_in;
	BlccNode *pos;
	int i, has_desig = 0;

	/* the §1 row 11 byte-identical law: an AGGREGATE from a compound
	 * literal measures byte-identical to the brace list (W-T). */
	if (init->kind == BLCC_AST_COMPOUND_LIT
	    && (ty->kind == BLCC_AST_ARRAY_TYPE
	        || ty->kind == BLCC_AST_STRUCT_TYPE)) {
		init = init->kids[1];
	}
	if (init->kind == BLCC_AST_DESIG) {
		/* re-wrapped nested path: ride the brace-level walk */
		BlccNode *w = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0,
		    init->line, init->col);

		if (w == 0) {
			return 0;
		}
		blcc_ast_add(p->c, w, init);
		init = w;
	}
	if (init->kind != BLCC_AST_INIT_LIST) {
		return init;
	}
	for (i = 0; i < init->n_kids; i++) {
		if (init->kids[i]->kind == BLCC_AST_DESIG) {
			has_desig = 1;
		}
	}
	pos = init;
	if (!has_desig) {
		/* positional at THIS level: recurse the normalization to
		 * member/element depth (the designated-inner law). */
		BlccNode *out = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0,
		    pos->line, pos->col);
		BlccNode **slots = 0;
		int n_slots = -1;

		if (out == 0) {
			return 0;
		}
		if (ty->kind == BLCC_AST_ARRAY_TYPE) {
			for (i = 0; i < init->n_kids; i++) {
				BlccNode *r = norm_init_c(p, ty->kids[0],
				    init->kids[i], at, lit);

				if (r == 0) {
					return 0;
				}
				blcc_ast_add(p->c, out, r);
			}
			return out;
		}
		slots = init_slots(p, ty, lit, &n_slots);
		if (slots == 0 || n_slots < 0) {
			return init;     /* scalar: as written */
		}
		if (lit) {
			if (fam_supplied_refuse(p, slots, n_slots,
			    init->kids, (int)init->n_kids, at) == 0) {
				return 0;
			}
		}
		for (i = 0; i < (int)init->n_kids; i++) {
			BlccNode *r;

			if (i < n_slots) {
				r = norm_init_c(p, slots[i]->kids[0],
				    init->kids[i], at, lit);
			} else {
				r = init->kids[i];
			}
			if (r == 0) {
				return 0;
			}
			blcc_ast_add(p->c, out, r);
		}
		return out;
	}
	pos = init;
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		BlccNode *outv;
		BlccNode *cells[256];
		int n_cells = 0;
		long cur = 0;
		long declared = -1;

		if (blcc_csize(p, ty->kids[0]) < 0) {
			blcc_sema_tok(p, at, "cannot size array elements "
			    "for the initializer "
			    "(\xc2\xa7""1 row 10)");
			return 0;
		}
		if (ty->n_kids >= 2 && ty->kids[1] != 0) {
			declared = desig_idx(p, ty->kids[1], at);
			if (declared == -2) {
				return 0;
			}
		}
		for (i = 0; i < init->n_kids; i++) {
			BlccNode *it = init->kids[i];
			long idxs[8];
			int n_idx = 0;
			BlccNode *rest, *value;
			int j;

			if (it->kind == BLCC_AST_DESIG) {
				int code = desig_code(it);

				if (code == 0) {
					blcc_sema_tok(p, at, "'.field' "
					    "designator in an array "
					    "initializer "
					    "(\xc2\xa7""1 row 10)");
					return 0;
				}
				rest = desig_tail(it);
				value = rest != 0 ? rest : desig_value(it);
				if (code == 1) {
					long k1 = desig_idx(p,
					    it->kids[1], at);

					if (k1 == -2) {
						return 0;
					}
					idxs[n_idx++] = k1;
				} else {
					long lo = desig_idx(p, it->kids[1],
					    at);
					long hi = desig_idx(p,
					    it->kids[2], at);
					long k;

					if (lo == -2 || hi == -2) {
						return 0;
					}
					if (hi < lo) {
						const char *a_lo, *a_hi;

						fmt_idx(p, it->kids[1],
						    &a_lo);
						fmt_idx(p, it->kids[2],
						    &a_hi);
						blcc_sema_tok(p, at,
						    blcc_msg(p, blcc_msg(p,
						    "range designator '",
						    a_hi, "' beyond '"),
						    a_lo,
						    "' (\xc2\xa7""1 row 10)"));
						return 0;
					}
					if (hi - lo > 1048576) {
						blcc_sema_tok(p, at,
						    "range designator "
						    "exceeds the "
						    "implementation limit "
						    "(\xc2\xa7""4)");
						return 0;
					}
					if (hi - lo > 7) {
						blcc_sema_tok(p, at,
						    "range designator "
						    "exceeds the T5c "
						    "corpus bound");
						return 0;
					}
					for (k = lo; k <= hi; k++) {
						idxs[n_idx++] = k;
					}
				}
			} else {
				rest = 0;
				value = it;
				if (declared >= 0 && cur >= declared) {
					char bufn[24];
					long v = declared;
					int q = 0, mm = 0;
					char tmp[24];

					while (1) {
						tmp[mm++] = (char)('0'
						    + v % 10);
						v /= 10;
						if (v == 0) {
							break;
						}
					}
					while (mm > 0) {
						bufn[q++] = tmp[--mm];
					}
					bufn[q] = '\0';
					blcc_sema_tok(p, at,
					    blcc_msg(p, "too many "
					    "initializers for ",
					    blcc_astr(p, bufn),
					    " elements "
					    "(\xc2\xa7""4)"));
					return 0;
				}
				idxs[n_idx++] = cur;
				cur = cur + 1;
			}
			for (j = 0; j < n_idx; j++) {
				BlccNode *r;

				if (declared >= 0 && idxs[j] >= declared) {
					const char *ds;
					char bufn[24];
					long v = declared;
					int q = 0, mm = 0;
					char tmp[24];

					while (1) {
						tmp[mm++] = (char)('0'
						    + v % 10);
						v /= 10;
						if (v == 0) {
							break;
						}
					}
					while (mm > 0) {
						bufn[q++] = tmp[--mm];
					}
					bufn[q] = '\0';
					ds = blcc_astr(p, bufn);
					blcc_sema_tok(p, at,
					    blcc_msg(p, "too many "
					    "initializers for ", ds,
					    " elements (\xc2\xa7""4)"));
					return 0;
				}
				if (n_cells > 255 && idxs[j] > 255) {
					blcc_sema_tok(p, at, "designator "
					    "index exceeds the T5c corpus "
					    "bound (256 cells)");
					return 0;
				}
				while (n_cells <= (int)idxs[j]) {
					cells[n_cells++] = 0;
				}
				r = norm_init_c(p, ty->kids[0],
				    rest != 0 ? rest : value, at, lit);
				if (r == 0) {
					return 0;
				}
				cells[idxs[j]] = merge_init(p,
				    cells[idxs[j]], r, pos);
			}
			if (rest != 0 || it->kind == BLCC_AST_DESIG) {
				cur = idxs[n_idx - 1] + 1;
			}
		}
		outv = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0, pos->line,
		    pos->col);
		if (outv == 0) {
			return 0;
		}
		for (i = 0; i < n_cells; i++) {
			if (cells[i] == 0) {
				BlccNode *z = blcc_ast_new(p->c,
				    BLCC_AST_ZERO_FILL, 0, pos->line,
				    pos->col);

				if (z == 0) {
					return 0;
				}
				cells[i] = z;
			}
			blcc_ast_add(p->c, outv, cells[i]);
		}
		return outv;
	}
	/* the struct/union arm */
	{
		BlccNode **slots;
		int n_slots = -1;
		BlccNode *outc[64];
		long cur = 0;
		int open_slot = -1;
		BlccNode **open_names = 0;   /* slot wrappers of the run */
		int open_n = 0, open_pos = 0;

		slots = init_slots(p, ty, lit, &n_slots);
		if (slots == 0 || n_slots < 0) {
			return init;     /* non-aggregate: as written */
		}
		for (i = 0; i < n_slots; i++) {
			outc[i] = 0;
		}
		for (i = 0; i < init->n_kids; i++) {
			BlccNode *it = init->kids[i];

			if (it->kind == BLCC_AST_DESIG) {
				const char *fname;
				int s_i, descend;
				BlccNode *rest, *value, *r;

				if (desig_code(it) != 0) {
					blcc_sema_tok(p, at, "'[index]' "
					    "designator in a struct/union "
					    "initializer "
					    "(\xc2\xa7""1 row 10)");
					return 0;
				}
				fname = desig_field(p, it);
				s_i = find_field_slot(p, slots, n_slots, ty,
				    fname, at, &descend);
				if (s_i < 0) {
					return 0;
				}
				rest = descend ? it : desig_tail(it);
				value = rest != 0 ? rest : desig_value(it);
				r = norm_init_c(p, slots[s_i]->kids[0],
				    value, at, lit);
				if (r == 0) {
					return 0;
				}
				outc[s_i] = merge_init(p, outc[s_i], r,
				    pos);
				cur = s_i + 1;
				open_slot = -1;
				if (descend) {
					/* M6m positional-RESUME: the next
					 * positional continues INSIDE the
					 * descended aggregate. */
					int oi = find_own_field(p,
					    slots[s_i]->kids[0], fname);

					if (oi >= 0) {
						int nn = -1;
						BlccNode **os = init_slots(p,
						    slots[s_i]->kids[0],
						    lit, &nn);

						if (os != 0 && nn > 0
						    && oi + 1 < nn
						    && os[oi + 1]->text
						        != 0) {
							open_slot = s_i;
							open_names = os;
							open_n = nn;
							open_pos = oi + 1;
						}
					}
				}
			} else {
				if (open_slot >= 0
				    && open_pos < open_n
				    && open_names[open_pos]->text != 0) {
					const char *fname =
					    open_names[open_pos]->text;
					int s_i, descend;
					BlccNode *r;

					s_i = find_field_slot(p, slots,
					    n_slots, ty, fname, at,
					    &descend);
					if (s_i < 0) {
						return 0;
					}
					r = norm_init_c(p,
					    slots[s_i]->kids[0], it, at,
					    lit);
					if (r == 0) {
						return 0;
					}
					outc[s_i] = merge_init(p, outc[s_i],
					    r, pos);
					open_pos++;
				} else {
					BlccNode *r;

					open_slot = -1;
					if (cur >= n_slots) {
						blcc_sema_tok(p, at,
						    "excess elements in "
						    "struct initializer "
						    "(\xc2\xa7""4)");
						return 0;
					}
					r = norm_init_c(p,
					    slots[cur]->kids[0], it, at,
					    lit);
					if (r == 0) {
						return 0;
					}
					outc[cur] = r;
					cur++;
				}
			}
		}
		if (lit) {
			if (fam_supplied_refuse(p, slots, n_slots, outc,
			    n_slots, at) == 0) {
				return 0;
			}
		}
		{
			BlccNode *outn = blcc_ast_new(p->c,
			    BLCC_AST_INIT_LIST, 0, pos->line, pos->col);

			if (outn == 0) {
				return 0;
			}
			for (i = 0; i < n_slots; i++) {
				if (outc[i] == 0) {
					BlccNode *z = blcc_ast_new(p->c,
					    BLCC_AST_ZERO_FILL, 0,
					    pos->line, pos->col);

					if (z == 0) {
						return 0;
					}
					outc[i] = z;
				}
				blcc_ast_add(p->c, outn, outc[i]);
			}
			return outn;
		}
	}
}

/* the innermost aggregate directly declaring `name` (desig_owner):
 * returns its slot idx (the wrappers come from init_slots again) or -1. */
static int find_own_field(BlccParser *p, BlccNode *ty, const char *name)
{
	int n = -1, i;
	BlccNode **slots = init_slots(p, ty, 0, &n);

	if (slots == 0 || n < 0) {
		return -1;
	}
	for (i = 0; i < n; i++) {
		if (slots[i]->text != 0 && strcmp(slots[i]->text, name) == 0) {
			return i;
		}
	}
	return -1;
}

/* ---- the unsized completions (W15e / W18) -------------------------------- */

static int whole_elem(BlccParser *p, BlccNode *inner, BlccNode *it)
{
	(void)p;
	if (it->kind == BLCC_AST_INIT_LIST) {
		return 1;
	}
	if (it->kind != BLCC_AST_STR_LIT
	    || inner == 0 || inner->kind != BLCC_AST_ARRAY_TYPE) {
		return 0;
	}
	{
		BlccNode *el = blcc_unqual(inner->kids[0]);

		return el->kind == BLCC_AST_BUILTIN_TYPE
		    && blcc_type_size_of(el->text) == 1;
	}
}

static BlccNode *size_node(BlccParser *p, BlccNode *ty, long n)
{
	BlccNode *sz = blcc_ast_new(p->c, BLCC_AST_INT_LIT, 0, ty->line,
	    ty->col);
	BlccNode *arr = blcc_ast_new(p->c, BLCC_AST_ARRAY_TYPE, 0, ty->line,
	    ty->col);

	if (sz == 0 || arr == 0) {
		return 0;
	}
	sz->text = "int";
	sz->imm = n;
	arr->imm = ty->imm;
	blcc_ast_add(p->c, arr, ty->kids[0]);
	blcc_ast_add(p->c, arr, sz);
	return arr;
}

static BlccNode *complete_unsized(BlccParser *p, BlccNode *ty,
                                  BlccNode *init, const Tok *at)
{
	BlccNode *inner;
	long n = -1;

	(void)at;
	if (blcc_unqual(ty)->kind != BLCC_AST_ARRAY_TYPE
	    || (ty->n_kids >= 2 && ty->kids[1] != 0)) {
		return ty;
	}
	inner = ty->kids[0];
	if (init->kind == BLCC_AST_INIT_LIST) {
		int has_desig = 0, all_whole = 1;
		int i;

		for (i = 0; i < init->n_kids; i++) {
			if (init->kids[i]->kind == BLCC_AST_DESIG) {
				has_desig = 1;
			}
			if (blcc_unqual(inner)->kind
			    == BLCC_AST_ARRAY_TYPE
			    && !whole_elem(p, inner, init->kids[i])) {
				all_whole = 0;
			}
		}
		if (!has_desig && (blcc_unqual(inner)->kind
		    != BLCC_AST_ARRAY_TYPE || all_whole)) {
			n = init->n_kids;
		}
	} else if (init->kind == BLCC_AST_STR_LIT) {
		BlccNode *el = blcc_unqual(inner);

		if (el->kind == BLCC_AST_BUILTIN_TYPE
		    && blcc_type_size_of(el->text) == 1) {
			n = (long)init->len + 1;
		}
	} else if (init->kind == BLCC_AST_WSTR_LIT) {
		BlccNode *el = blcc_unqual(inner);

		if (el->kind == BLCC_AST_BUILTIN_TYPE
		    && blcc_type_size_of(el->text) == 2) {
			n = (long)init->len + 1;
		}
	}
	if (n < 0) {
		return ty;
	}
	return size_node(p, ty, n);
}

/* W18 D3 designated-row completion: char rows[][N] sized from the
 * top-level index designators (max+1). */
static BlccNode *complete_desig_char_rows(BlccParser *p, BlccNode *ty,
                                          BlccNode *init, const Tok *at)
{
	BlccNode *outer, *row, *row_inner;
	long mx = -1;
	int i;

	(void)at;
	outer = blcc_unqual(ty);
	if (outer->kind != BLCC_AST_ARRAY_TYPE
	    || (outer->n_kids >= 2 && outer->kids[1] != 0)) {
		return init;
	}
	row = outer->kids[0];
	if (blcc_unqual(row)->kind != BLCC_AST_ARRAY_TYPE) {
		return init;
	}
	row_inner = blcc_unqual(row)->kids[0];
	if (blcc_unqual(row_inner)->kind != BLCC_AST_BUILTIN_TYPE
	    || blcc_type_size_of(blcc_unqual(row_inner)->text) != 1) {
		return init;
	}
	if (init->kind != BLCC_AST_INIT_LIST || init->n_kids == 0) {
		return init;
	}
	for (i = 0; i < init->n_kids; i++) {
		BlccNode *it = init->kids[i];
		long v;

		if (it->kind != BLCC_AST_DESIG || desig_code(it) != 1) {
			return init;   /* mixed/field/path: shipped posture */
		}
		if (blcc_fold_truthy(p, it->kids[1], &v) == 0) {
			return init;   /* un-foldable: §1 row 10 answers */
		}
		if (v > mx) {
			mx = v;
		}
	}
	if (mx < 0) {
		return init;
	}
	return size_node(p, outer, mx + 1);
}

/* era _ext_refs: the W-U deferral ledger. T5d made it REAL: the recorder
 * lives in parser_stmt.c (the ledger data + the TU-end bind are ONE
 * home); this seam is the era `_ext_refs.setdefault` face. */
static void ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                        BlccNode *ty)
{
	blcc_ext_ref_add(p, name, at, ty);
}

/* era _define_fn_symbol: a name that EXISTS as a non-fn is the gcc rc1
 * twin; the ledger law runs first (known name: law only). */
static int fn_spine_law(BlccParser *p, const char *name, BlccNode *fty,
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

static int parse_typedef(BlccParser *p, BlccAttrSink *pre_sink)
{
	BlccAttrSink spec_sink;
	BlccNode *base;
	int pmark = p->n_pending;

	memset(&spec_sink, 0, sizeof(spec_sink));
	base = parse_base_type(p, &spec_sink, 0);
	if (base == 0) {
		return 0;
	}
	{
		int i;

		for (i = pmark; i < p->n_pending; i++) {
			o_add(p, p->pending[i]);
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
		if (!parse_declarator(p, base, "typedef", &tsink, &name,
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
			o_add(p, td);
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

/* ---- parse_decl (the big one) -------------------------------------------- */

int blcc_parse_decl(BlccParser *p, int at_file, BlccNode ***out,
                    int *n_out)
{
	BlccAttrSink decl_sink;
	Tok *pos;
	int ft_prev;
	int is_static = 0, is_extern = 0, inline_tok = 0;
	int is_register = 0;
	BlccNode *base;
	int pmark;
	int alias = 0;
	int g_base;

	memset(&decl_sink, 0, sizeof(decl_sink));
	*n_out = 0;
	*out = 0;
	/* T5d RE-ENTRANCY: the function-body walk calls parse_decl from
	 * INSIDE an outer parse_decl (the fn branch's body). The out vector
	 * is a stack: save the base, publish the TAIL on exit and POP. */
	g_base = g_out_n;
	ft_prev = p->ft_run;
	p->ft_run = 0;
	pos = PEEK();
	if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
		return 2;
	}
	{
		Tok *semi = PEEK();

		if (ACC_P(";")) {
			/* the attribute-declaration law (W-J/W-K): the ONE
			 * decider of the FT adjacency, returning the new
			 * flag; era pos = the `;` token (sa7/sa9 leg). */
			int r = blcc_attr_decl_law(p, &decl_sink, at_file, semi,
			    ft_prev);

			if (r < 0) {
				return 2;
			}
			p->ft_run = r;
			return 0;
		}
	}
	if (AT_KW("_Static_assert")) {
		if (!blcc_parse_static_assert(p)) {
			return 2;
		}
		return 0;
	}
	/* the storage-word loop (static/extern/inline interleaving the
	 * attr runs on the decl_sink; dup words are the gcc ERROR twin,
	 * either order is the multiple-storage twin). */
	while (1) {
		if (AT_KW("static")) {
			Tok *st = NEXT();

			if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
				return 2;
			}
			if (is_static) {
				blcc_sema_tok(p, st, "duplicate 'static' "
				    "declaration specifier (measured gcc "
				    "ERROR twin)");
				return 2;
			}
			if (is_extern) {
				const char *msg = "multiple storage "
				    "classes in declaration specifiers "
				    "(measured gcc ERROR twin)";

				blcc_sema_tok(p, st, msg);
				return 2;
			}
			is_static = 1;
			continue;
		}
		if (at_kw2(p, "inline", "__inline")
		    || at_kw2(p, "__inline__", "_inline")) {
			NEXT();
			if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
				return 2;
			}
			inline_tok = 1;
			continue;
		}
		if (AT_KW("extern")) {
			Tok *ex = NEXT();

			if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
				return 2;
			}
			if (is_extern) {
				blcc_sema_tok(p, ex, "duplicate 'extern' "
				    "declaration specifier (measured gcc "
				    "ERROR twin)");
				return 2;
			}
			if (is_static) {
				blcc_sema_tok(p, ex, "multiple storage "
				    "classes in declaration specifiers "
				    "(measured gcc ERROR twin)");
				return 2;
			}
			is_extern = 1;
			continue;
		}
		break;
	}
	if (acc_kw(p, "typedef") != 0) {
		if (!parse_typedef(p, &decl_sink)) {
			return 2;
		}
		goto done;
	}
	/* bare `register` is a hint: parses and DROPS (the flag feeds
	 * the asm-bind law only). */
	while (acc_kw(p, "register") != 0) {
		is_register = 1;
		if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
			return 2;
		}
	}
	if (AT_KW("__auto_type")) {
		blcc_perr(p, PEEK(), "__auto_type is not in the T5c subset "
		    "(DEFER, disclosed)");
		return 2;
	}
	pmark = p->n_pending;
	base = parse_base_type(p, &decl_sink, 0);
	if (base == 0) {
		return 2;
	}
	{
		int i;

		for (i = pmark; i < p->n_pending; i++) {
			o_add(p, p->pending[i]);
		}
		p->n_pending = pmark;
	}
	if (p->bare_type_ok && AT_P(";")) {
		NEXT();                      /* bare tag definition */
		goto done;
	}
	p->bare_type_ok = 0;
	while (1) {
		BlccAttrSink vsink;
		const char *name = 0;
		BlccNode *ty = 0;
		int is_fn = 0;
		BlccNode *init = 0;
		int i;

		pos = PEEK();
		memset(&vsink, 0, sizeof(vsink));
		if (!parse_declarator(p, base, "var", &vsink, &name, &ty,
		    &is_fn)) {
			return 2;
		}
		/* spec-position attrs apply to EVERY declarator (W2.5) */
		for (i = 0; i < decl_sink.n; i++) {
			BlccAttr *a = &decl_sink.a[i];

			blcc_sink_add(p, &vsink, a->nm, a->arg, a->str);
		}
		for (i = 0; i < vsink.n; i++) {
			BlccAttr *a = &vsink.a[i];

			if (strcmp(a->nm, "mode") == 0) {
				blcc_sema_f(p, pos, a->str,
				    "'__attribute__((mode))' changes type "
				    "width (measured mode(__word__) on int "
				    "is sizeof 8) and is not in the subset "
				    "(\xc2\xa7""1 row 9)");
				return 2;
			}
			if (a->nm[0] != '\0'
			    && blcc_unqual(ty)->kind
			        == BLCC_AST_STRUCT_TYPE) {
				BlccAttr one;

				one = *a;
				blcc_tag_attr_add(p,
				    blcc_unqual(ty)->text, &one, 1);
			}
		}
		/* oattr: the ACT rail */
		{
			BlccAttrSink oattr;
			int j;
			int k;

			memset(&oattr, 0, sizeof(oattr));
			for (i = 0; i < vsink.n; i++) {
				BlccAttr *a = &vsink.a[i];

				if (strcmp(a->nm, "aligned") == 0
				    || strcmp(a->nm, "section") == 0
				    || strcmp(a->nm, "used") == 0
				    || strcmp(a->nm, "weak") == 0) {
					blcc_sink_add(p, &oattr, a->nm,
					    a->arg, a->str);
				}
			}
			/* two DIFFERENT sections on one declarator: rc1 */
			{
				for (j = 0; j < oattr.n; j++) {
					if (strcmp(oattr.a[j].nm,
					    "section") != 0) {
						continue;
					}
					for (k = j + 1; k < oattr.n; k++) {
						if (strcmp(oattr.a[k].nm,
						    "section") == 0
						    && strcmp(oattr.a[j].str,
						    oattr.a[k].str) != 0) {
							blcc_sema_fm(p, pos,
							    "section",
							    "section of '",
							    name,
							    "' conflicts "
							    "with previous "
							    "declaration "
							    "(two "
							    "'__section__' "
							    "names on one "
							    "declarator, "
							    "\xc2\xa7""1 row "
							    "9 measured gcc "
							    "rc1 twin)");
							return 2;
						}
					}
				}
			}
			for (j = 0; j < oattr.n; j++) {
				BlccAttr *a = &oattr.a[j];

				if (strcmp(a->nm, "aligned") == 0) {
					long v = 16;

					if (a->arg != 0) {
						if (!blcc_fold_truthy(p,
						    a->arg, &v)) {
							v = -1;
						}
					}
					if (v <= 0 || (v & (v - 1))) {
						blcc_sema_f(p, pos,
						    "aligned",
						    "'aligned' needs a "
						    "positive power-of-two "
						    "constant (measured gcc "
						    "twins 3/negative/"
						    "non-constant are "
						    "rc1)");
						return 2;
					}
				}
			}
		}
		alias = 0;
		for (i = 0; i < vsink.n; i++) {
			if (strcmp(vsink.a[i].nm, "alias") == 0) {
				alias = 1;
			}
		}
		/* asm("reg") bind: register-only; the binding itself is
		 * INVISIBLE to the AST (the C face consumes it — the
		 * era keeps it for the emitter only). */
		if (AT_KW("asm")) {
			if (is_fn || !is_register) {
				const char *msg = "only 'register' "
				    "declarations may bind an 'asm' name "
				    "(\xc2\xa7""1c AMENDMENT)";

				blcc_sema_tok(p, PEEK(), msg);
				return 2;
			}
			NEXT();
			if (pd_expect_punct(p, "(") == 0) {
				return 2;
			}
			if (PEEK()->kind != BLCC_TOK_STR) {
				blcc_perr(p, PEEK(), "asm bind needs a "
				    "string register name");
				return 2;
			}
			NEXT();
			if (pd_expect_punct(p, ")") == 0) {
				return 2;
			}
		}
		if (is_fn) {
			BlccNode *fty = blcc_unqual(ty);
			int variadic = (int)(fty->imm & 1);
			int inline_kind = inline_tok
			    ? (is_extern ? 3 : is_static ? 2 : 1) : 0;
			BlccNode *fd;
			int j;

			if (AT_P("{") && p->n_scopes > 1) {
				blcc_perr(p, pos, "function definition "
				    "inside a function is not in the "
				    "subset");
				return 2;
			}
			/* the re-declaration ledger law + the ONE fn
			 * define home (era _define_fn_symbol: a non-fn
			 * same-name symbol is the rc1 twin; the DEFINE
			 * lands BEFORE the body — era order). */
			if (!fn_spine_law(p, name, fty, is_static, pos)) {
				return 2;
			}
			fd = blcc_ast_new(p->c, BLCC_AST_FUNC_DECL, 0,
			    pos->line, pos->col);
			if (fd == 0) {
				return 2;
			}
			fd->text = name;
			fd->imm = (is_static ? 1 : 0) | (variadic ? 2 : 0)
			    | ((long)inline_kind << 2);
			blcc_ast_add(p->c, fd, fty->kids[0]);
			for (j = 1; j < (int)fty->n_kids; j++) {
				blcc_ast_add(p->c, fd, fty->kids[j]);
			}
			if (AT_P("{")) {
				/* T5d: the era parses the body HERE (the
				 * W-T/W-N home; symbol already defined so
				 * recursion rides the scope table). */
				BlccNode *body = blcc_parse_function_body(p,
				    fty, name);

				if (body == 0) {
					return 2;
				}
				if (alias != 0) {
					/* gcc rc1 "alias definition is not
					 * allowed here" — the twin refuses
					 * to pick one of the two bodies. */
					blcc_sema_f(p, pos, "alias",
					    "a function carrying 'alias' "
					    "cannot also have a definition"
					    " (\xc2\xa7""6 twin of the gcc"
					    " error)");
					return 2;
				}
				fd->imm |= 1L << 4;   /* has_body: the LAST
				                       * kid is the Compound */
				blcc_ast_add(p->c, fd, body);
				o_add(p, fd);
				break;      /* a definition takes no , or ; */
			}
			o_add(p, fd);
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 2;
			}
			break;
		}
		/* the object arm */
		if (alias && !is_extern) {
			blcc_sema_fm(p, pos, "alias", "'", name,
			    "' cannot be both a definition and an "
			    "'alias' (\xc2\xa7""6 twin of the gcc error)");
			return 2;
		}
		if (ACC_P("=")) {
			init = parse_initializer(p);
			if (init == 0) {
				return 2;
			}
			init = complete_desig_char_rows(p, ty, init, pos);
			init = norm_init_c(p, ty, init, pos, 0);
			if (init == 0) {
				return 2;
			}
		}
		if (is_extern && init == 0 && !at_file) {
			/* extern LOCAL: a reference, never new storage */
			if (blcc_lookup(p, name) == 0) {
				ext_ref_add(p, name, pos, ty);
			}
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 2;
			}
			break;
		}
		if (blcc_unqual(ty)->kind == BLCC_AST_ARRAY_TYPE
		    && ty->n_kids < 2
		    && !(init != 0 && (init->kind == BLCC_AST_INIT_LIST
		        || init->kind == BLCC_AST_STR_LIT
		        || init->kind == BLCC_AST_WSTR_LIT))
		    && !is_extern) {
			if (at_file) {
				/* file-scope TENTATIVE `[]`: defers, NO
				 * node (the b2/ext_refs home). */
				if (blcc_lookup(p, name) == 0) {
					ext_ref_add(p, name, pos, ty);
				}
				if (ACC_P(",")) {
					continue;
				}
				if (pd_expect_punct(p, ";") == 0) {
					return 2;
				}
				break;
			}
			blcc_sema_tok(p, pos, "'array' declaration without "
			    "size needs an initializer list "
			    "(\xc2\xa7""4)");
			return 2;
		}
		if (is_static && !at_file) {
			BlccScope *sc = blcc_cur_scope(p);
			int j;

			for (j = 0; j < sc->n; j++) {
				if (strcmp(sc->syms[j].name, name) == 0) {
					blcc_sema_tok_m(p, pos,
					    "'static' local '", name,
					    "' collides with a name "
					    "declared in this scope "
					    "(parameter or object)");
					return 2;
				}
			}
		}
		/* plain locals are visible in their own initializer */
		if (!at_file && !is_static && !is_extern
		    && blcc_unqual(ty)->kind != BLCC_AST_ARRAY_TYPE
		    && blcc_unqual(ty)->kind != BLCC_AST_FUNC_TYPE) {
			if (!blcc_define(p, name, BLCC_SYM_VAR, ty, 0, 0,
			    pos)) {
				return 2;
			}
		}
		if (init != 0) {
			ty = complete_unsized(p, ty, init, pos);
		}
		/* fn-declarator spine: the FuncDecl emit face */
		if (blcc_unqual(ty)->kind == BLCC_AST_FUNC_TYPE) {
			BlccNode *fty = blcc_unqual(ty);
			BlccNode *fd;
			int j;

			if (init != 0) {
				blcc_sema_fm(p, pos, name, "function '",
				    name, " is initialized like a variable "
				    "(gcc rc1 twin)");
				return 2;
			}
			if (!fn_spine_law(p, name, fty, is_static, pos)) {
				return 2;
			}
			fd = blcc_ast_new(p->c, BLCC_AST_FUNC_DECL, 0,
			    pos->line, pos->col);
			if (fd == 0) {
				return 2;
			}
			fd->text = name;
			fd->imm = (is_static ? 1 : 0)
			    | ((fty->imm & 1) ? 2 : 0);
			blcc_ast_add(p->c, fd, fty->kids[0]);
			for (j = 1; j < (int)fty->n_kids; j++) {
				blcc_ast_add(p->c, fd, fty->kids[j]);
			}
			o_add(p, fd);
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 2;
			}
			break;
		}
		/* _fn_redecl_nop answers True for a FuncType spine (the
		 * branch above); a plain object rides the var define. */
		if (!blcc_define(p, name, BLCC_SYM_VAR, ty, 0, 0, pos)) {
			return 2;
		}
		{
			BlccNode *vd = blcc_ast_new(p->c,
			    BLCC_AST_VAR_DECL, 0, pos->line, pos->col);

			if (vd == 0) {
				return 2;
			}
			vd->text = name;
			vd->imm = (is_static ? 1 : 0)
			    | ((is_extern && init == 0) ? 2 : 0);
			blcc_ast_add(p->c, vd, ty);
			if (init != 0) {
				blcc_ast_add(p->c, vd, init);
			}
			o_add(p, vd);
		}
		if (ACC_P(",")) {
			continue;
		}
		if (pd_expect_punct(p, ";") == 0) {
			return 2;
		}
		break;
	}
done:
	{
		BlccNode **arr = blcc_arena_alloc(&p->c->arena,
		    sizeof(BlccNode *) * (size_t)(g_out_n - g_base > 0
		        ? g_out_n - g_base : 1));
		int i;

		if (arr == 0) {
			return 2;
		}
		for (i = g_base; i < g_out_n; i++) {
			arr[i - g_base] = g_out[i];
		}
		*out = arr;
		*n_out = g_out_n - g_base;
		g_out_n = g_base;
	}
	return 0;
}

/* ---- block doors (the statement walker's seam; S lines ride it) --------- */

int blcc_block_push(BlccParser *p)
{
	if (!blcc_scope_push(p)) {
		return 0;
	}
	if (p->n_tag_scopes >= 24) {
		return 0;
	}
	memset(&p->tag_scopes[p->n_tag_scopes], 0, sizeof(BlccScope));
	p->n_tag_scopes++;
	return 1;
}

void blcc_block_pop(BlccParser *p)
{
	p->n_tag_scopes--;
	blcc_scope_pop(p);
}

/* ---- the hook wiring ----------------------------------------------------- */

static int hook_is_typename(void *ud, const char *name)
{
	return blcc_is_typename((BlccParser *)ud, name);
}

static int hook_callable_known(void *ud, const char *name)
{
	return blcc_callable_known((BlccParser *)ud, name);
}

static BlccNode *hook_expr_type(void *ud, const BlccNode *e)
{
	/* T5e: the FULL light mirror (the era parser_core.expr_type port,
	 * c/src/expr_parser.c) replaces the T5c "no view" trim — the
	 * fold's carrier traffic (cast targets, cond typing, the
	 * __builtin_types_compatible_p arms) rides it; every shape it
	 * cannot type still answers the era None (the §2.12 safe
	 * direction UNMOVED; the rewrite gates re-run BY NAME). */
	return blcc_expr_type_light((BlccParser *)ud, e);
}

static int hook_fold_truthy(void *ud, const BlccNode *n, long *out)
{
	return blcc_fold_truthy((BlccParser *)ud, n, out);
}

static BlccNode *hook_parse_init(void *ud)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *n;

	sync_pull(p);
	n = parse_initializer(p);
	sync_push(p);
	return n;
}

void blcc_parser_wire(BlccParser *p)
{
	p->hooks.ud = p;
	p->hooks.is_typename = hook_is_typename;
	p->hooks.parse_type = hook_parse_type;
	p->hooks.callable_known = hook_callable_known;
	p->hooks.expr_type = hook_expr_type;
	p->hooks.parse_stmt_expr = blcc_stmt_expr_host;
	p->hooks.fold_truthy = hook_fold_truthy;
	p->hooks.fold_offset = blcc_resolve_offsetof;   /* §2.13: the era
	                                 * resolver, parser_core.py port */
	p->hooks.parse_init = hook_parse_init;
	p->hooks.norm_init = norm_init_lit_hook;
	p->hooks.objsize = blcc_resolve_objsize;   /* §2.17g W21g law */
	p->hooks.volatile_final = blcc_vol_final_host;
}
