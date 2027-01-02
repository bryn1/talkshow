/*
 * reason: the specifier face is one era seam (commutative spec words,
 * pd_parse_base_type, static-assert); splitting it would be a law edit.
 * c/src/parser_decl_spec.c — the SPECIFIER face: qualifiers, starts_decl, the attr probes, the C11 static assertion, the constant-expression arm, pd_parse_base_type (the commutative spec-word entry) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
const char *blcc_strip_us(BlccParser *p, const char *text);
int blcc_is_typename(BlccParser *p, const char *name);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
Tok *pd_expect_punct(BlccParser *p, const char *text);
BlccNode *pd_xexpr(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int pd_base_type_core(BlccParser *p, QualPair *quals, int *nq,
                          BlccAttrSink *sink, BlccNode **out);
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern char *strncpy(char *d, const char *s, size_t n);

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

int pd_is_qual_tok(Tok *t)
{
	return t->kind == BLCC_TOK_KW && qual_map(t->text) != 0;
}

void pd_take_qualifiers(BlccParser *p, QualPair *out, int *n)
{
	while (pd_is_qual_tok(PEEK())) {
		Tok *qt = NEXT();

		if (*n < 8) {
			out[*n].q = qual_map(qt->text);
			out[*n].t = qt;
			(*n)++;
		}
	}
}

void pd_skip_qualifiers(BlccParser *p)
{
	while (pd_is_qual_tok(PEEK())) {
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
		for (i = 0; i < (int)(sizeof(DECL_START_KW)
		    / sizeof(DECL_START_KW[0])); i++) {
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
int pd_peek_past_run(BlccParser *p, int k)
{
	Tok *t;

	(void)k;
	{
		int j = 0;
		int depth;

		/* lookahead at j (NOT PEEK(): the cursor never moves
		 * during this scan, so a PEEK check re-enters forever). */
		while ((PEEKK(j)->kind == BLCC_TOK_ID
		       || PEEKK(j)->kind == BLCC_TOK_KW)
		    && (strcmp(PEEKK(j)->text, "__attribute__") == 0
			|| strcmp(PEEKK(j)->text, "__attribute") == 0
			|| strcmp(PEEKK(j)->text, "__extension__") == 0)) {
			if (strcmp(PEEKK(j)->text, "__extension__") == 0) {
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
		while (pd_is_qual_tok(PEEKK(j))) {
			j++;
		}
		return j;
	}
}

int pd_ptr_run_is_type(BlccParser *p)
{
	int k = pd_peek_past_run(p, 0);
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

const char *pd_mode_name(BlccParser *p, const char *text)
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

int pd_in_layout(const char *nm)
{
	return strcmp(nm, "packed") == 0 || strcmp(nm, "aligned") == 0
	    || strcmp(nm, "aligned_with") == 0;
}

int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out)
{
	Tok *t = PEEK();
	BlccNode *node;
	long v;

	node = pd_xexpr(p);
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
	cond = pd_xexpr(p);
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

/* era pd_parse_base_type. take_wrap distinguishes the SINK (declarator
 * owner) posture from the cast/sizeof TYPE posture (W13/M6k: take+wrap
 * rides the no-sink face; the object face keeps the trailing-qual DROP
 * except the star-form). */
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap)
{
	QualPair quals[8];
	int nq = 0;
	BlccNode *ty;
	int k;

	if (!blcc_skip_gnu_attrs(p, sink)) {
		return 0;
	}
	if (!pd_base_type_core(p, quals, &nq, sink, &ty)) {
		return 0;
	}
	if (!p->keep_typeof && ty != 0 && ty->kind == BLCC_AST_TYPE_OF
	    && ty->n_kids > 0) {
		/* T11-pre gap 1: typeof(expr) resolves HERE through the
		 * light type mirror (era _untype's _ty(ty.expr) face;
		 * the operand is typed, never evaluated). An untypeable
		 * operand keeps the TYPE_OF node for cg_conv_ty. */
		BlccNode *resolved = blcc_expr_type_light(p, ty->kids[0]);

		if (resolved != 0) {
			ty = resolved;
		}
	}
	if (!blcc_skip_gnu_attrs(p, sink)) {
		return 0;
	}
	if (sink == 0 && take_wrap) {
		pd_take_qualifiers(p, quals, &nq);
		if (!blcc_skip_gnu_attrs(p, sink)) {
			return 0;
		}
	} else {
		/* M6k K-4: the STAR-FORM take (trailing qual run followed
		 * by `*` qualifies the POINTEE). */
		k = 0;
		while (pd_is_qual_tok(PEEKK(k))) {
			k++;
		}
		if (k > 0) {
			Tok *nx = PEEKK(k);

			if (nx->kind == BLCC_TOK_PUNCT
			    && strcmp(nx->text, "*") == 0) {
				pd_take_qualifiers(p, quals, &nq);
			} else {
				pd_skip_qualifiers(p);   /* the drop posture */
			}
		}
	}
	(void)take_wrap;
	return wrap_quals(p, ty, quals, nq);
}
