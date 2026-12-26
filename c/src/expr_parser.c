/*
 * reason: the expression grammar is ONE precedence-climbing surface —
 * the oracle blcc/expr_parser.py:1-3 carries this same reason; splitting
 * the operator levels across files would scatter the §4 subset law from
 * the table that defines it. The §2 builtin-call intercept block in
 * postfix (the heaviest cluster) is SCHEDULED to split with the lead's
 * post-T5 hygiene sweep (the test_main.c header names the same wave).
 * c/src/expr_parser.c — the blcc C expression parser (DESIGN-v2 §3
 * PARSER-SEMA row, §4.4; M8 T5b, MC 13792 card 13832). Port surface:
 * blcc/expr_parser.py in full (the era file's 934 gate-measured lines
 * are half law-comment; the census + DEFERRED list ride
 * .tmp/T5b-evidence.md). Precedence tables, the location law (every
 * node pins the era triple — OP token for Unary/Binary/Cond/Cast/Call/
 * Index/Select/IncDec, LEFT node for Assign/AssignOp, the W-G/§1c
 * entries exact), the §5/§8 loud-rejection sentences byte-for-byte, and
 * the two GNU-fold windows (save/restore law incl. the failure paths —
 * era `finally`).
 * Host knowledge (typedefs, type parsing, scope, folds) crosses the
 * parser.h hook face — the parser_core.py:87-94 inject face; the
 * differential harness answers it in c/src/test_main.c. §4.9(b): no
 * libc — the two usable names are extern-declared here (argv.c
 * idiom); every string is arena-owned or a .rodata table entry
 * (types.c idiom); §8 goes through blcc_diag (rc 2 tier, never rc 3).
 */
#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"

/* §4.9(b): the usable library is the blob's own names; declared,
 * never included (argv.c/types.c idiom — after the umbrella so the
 * self-typed size_t is visible). */
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);

/* ---- era tables (expr_parser.py:19-43), verbatim ---------------------- */

typedef struct { const char *op; int prec; } PrecRow;

/* BINARY_PREC (expr_parser.py:19-27): one table, walked — never a
 * restated dict. Unknown punct answers -1 (the era membership check). */
static const PrecRow PREC[] = {
	{ "||", 1 }, { "&&", 2 },
	{ "|", 3 }, { "^", 4 }, { "&", 5 },
	{ "==", 6 }, { "!=", 6 },
	{ "<", 7 }, { "<=", 7 }, { ">", 7 }, { ">=", 7 },
	{ "<<", 8 }, { ">>", 8 },
	{ "+", 9 }, { "-", 9 },
	{ "*", 10 }, { "/", 10 }, { "%", 10 }
};
/* COMPOUND_ASSIGN_OPS (expr_parser.py:28-29). */
static const char *const CMP_ASSIGN[] = {
	"+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="
};
/* _UNARY_PUNCT (expr_parser.py:30). */
static const char *const UNARY_PUNCT[] = { "-", "+", "!", "~", "&", "*" };
/* _CAST_KW (expr_parser.py:31-42): type words in cast position, incl.
 * the M4 W-B __int128-class row, the §1 row 6c typeof family and the W2
 * _Bool row. */
static const char *const CAST_KW[] = {
	"char", "short", "int", "long", "void", "const", "struct", "union",
	"enum", "float", "double", "unsigned", "signed", "__signed__",
	"__signed", "volatile", "__volatile__", "restrict", "__restrict",
	"__restrict__", "__int128", "typeof", "__typeof__", "__typeof",
	"_Bool"
};
/* The W2.5 alignof family (expr_parser.py:345): `alignof` (no
 * underscores) is NOT an operator — identifier. */
static const char *const ALIGNOF_WORDS[] = {
	"__alignof__", "__alignof", "_Alignof"
};

#define NELEMS(a) ((int)(sizeof(a) / sizeof((a)[0])))

static int in_table(const char *const *t, int n, const char *s)
{
	int i;

	for (i = 0; i < n; i++) {
		if (strcmp(t[i], s) == 0) {
			return 1;
		}
	}
	return 0;
}

static int op_prec(const char *s)
{
	int i;

	for (i = 0; i < NELEMS(PREC); i++) {
		if (strcmp(PREC[i].op, s) == 0) {
			return PREC[i].prec;
		}
	}
	return -1;     /* the era membership check: an unknown punct
	                * BREAKS the walk (no prec-0 row exists) */
}

/* ---- diagnostics: the era raise becomes diag+0 (era never rc 3) ------ */

#define LOUDN(PHASE, P, FOUND, ...) do {                                   \
	blcc_diag(e->c, PHASE, e->path, (P)->line, (P)->col, FOUND,        \
	          __VA_ARGS__);                                           \
	return 0;                                                         \
} while (0)
#define LOUD1(PHASE, P, FOUND, ...) do {                                   \
	blcc_diag(e->c, PHASE, e->path, (P)->line, (P)->col, FOUND,        \
	          __VA_ARGS__);                                           \
	return 1;                                                         \
} while (0)

/* ---- node + text helpers ------------------------------------------------- */

static BlccNode *node_tok(BlccExpr *e, int kind, const Tok *t)
{
	return blcc_ast_new(e->c, kind, 0, t->line, t->col);
}

static BlccNode *node_at(BlccExpr *e, int kind, const BlccNode *at)
{
	return blcc_ast_new(e->c, kind, at->file, at->line, at->col);
}

/* era `.format` sites over arena/.rodata text: join "<a> <b>" (the
 * types.c ty_what arena-join idiom). */
static const char *join2(BlccCtx *c, const char *a, const char *b)
{
	size_t la = strlen(a), lb = strlen(b), i = 0;
	char *s = blcc_arena_alloc(&c->arena, la + lb + 2);

	if (s == 0) {
		return "construct";                          /* §4.1 halted */
	}
	for (i = 0; i < la; i++) {
		s[i] = a[i];
	}
	s[la] = ' ';
	for (i = 0; i < lb; i++) {
		s[la + 1 + i] = b[i];
	}
	s[la + 1 + lb] = '\0';
	return s;
}

/* blcc/types/what.py ported, arm for arm (the §8 literal-naming law).
 * The BlccTy-facing TYPE arms live in types.c ty_what (T5a) — one era
 * module, per-face payload dispatch (.tmp/T5b-evidence.md census). */
const char *blcc_expr_what(BlccCtx *c, const BlccNode *n)
{
	switch (n->kind) {
	case BLCC_AST_IDENT:
		return n->text;                              /* what.py:11 */
	case BLCC_AST_INT_LIT:
		return "integer literal";
	case BLCC_AST_CHAR_LIT:
		return "char literal";
	case BLCC_AST_FLOAT_LIT:
		return "floating literal";
	case BLCC_AST_STR_LIT:
		return "string literal";
	case BLCC_AST_LABEL_ADDR:
		return "&&label";
	case BLCC_AST_STMT_EXPR:
		return "statement expression";
	case BLCC_AST_TYPE_OF:
		return "__typeof__";
	case BLCC_AST_QUALIFIED:
		return blcc_expr_what(c, n->kids[0]);
	case BLCC_AST_CALL:
		return "call expression";
	case BLCC_AST_CAST:
		return "cast expression";
	case BLCC_AST_SIZEOF:
		return "sizeof expression";
	case BLCC_AST_ALIGNOF:
		return "alignof expression";
	case BLCC_AST_BINARY:
		return join2(c, n->text, "expression");      /* "{op} expr" */
	case BLCC_AST_COND:
		return "conditional expression";
	case BLCC_AST_COMMA:
		return "comma expression";
	case BLCC_AST_UNARY:
		return join2(c, n->text, "expression");
	case BLCC_AST_BUILTIN_TYPE:
		return n->text;
	case BLCC_AST_PTR_TYPE:
		return "pointer";
	case BLCC_AST_ARRAY_TYPE:
		return "array";
	case BLCC_AST_FUNC_TYPE:
		return "function";
	case BLCC_AST_STRUCT_TYPE:
		return join2(c, "struct", n->text);          /* "struct tag" */
	case BLCC_AST_INIT_LIST:
		return "{";
	default:
		return "construct";                          /* what.py:57 */
	}
}

/* ---- the callable views (expr_parser.py:108-171) ----------------------- *
 * TYPE knowledge rides the AST type nodes the parse_type hook builds:
 * the era _callable_view inspects ast.Qualified/FuncType/PtrType; the
 * C view inspects the mirror kinds. Node identity is never observed. */

static BlccNode *callable_view(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		ty = ty->kids[0];
	}
	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_FUNC_TYPE) {
		return ty;
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		BlccNode *in = ty->kids[0];

		while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
			in = in->kids[0];
		}
		if (in != 0 && in->kind == BLCC_AST_FUNC_TYPE) {
			return in;
		}
	}
	return 0;
}

/* _callable_ty as a TEST (era None → 0; the S14/S18/S22 arms exact):
 * the Cast TYPE IS the target type; Cond arms are function values (the
 * gnu elvis has arm1 absent → 2 kids → arm2 rides); the fn-name
 * designator is truthy-only (the era "designator" string). */
static int callable_ty(BlccExpr *e, BlccNode *node)
{
	const BlccExprHooks *h = e->h;

	if (node->kind == BLCC_AST_CAST) {
		return callable_view(node->kids[0]) != 0;
	}
	if (node->kind == BLCC_AST_COND) {
		if (node->n_kids == 2) {
			return callable_ty(e, node->kids[1]);
		}
		return callable_ty(e, node->kids[1])
		    || callable_ty(e, node->kids[2]);
	}
	if (node->kind == BLCC_AST_IDENT
	    && h->callable_known(h->ud, node->text)) {
		return 1;
	}
	return callable_view(h->expr_type(h->ud, node)) != 0;
}

/* _twin_measured (expr_parser.py:152-171, W-AG TAG LAW): the '(§8 — gcc
 * rc1 twin)' claim rides ONLY the MEASURED concrete scalar/struct/
 * union/array class; Ptr/Func/TypeOf wrappers and None answer 0 —
 * untagged-LOUD stays legal, a false twin tag is the defect. */
static int twin_measured(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		ty = ty->kids[0];
	}
	if (ty == 0 || ty->kind == BLCC_AST_PTR_TYPE
	    || ty->kind == BLCC_AST_FUNC_TYPE
	    || ty->kind == BLCC_AST_TYPE_OF) {
		return 0;
	}
	return ty->kind == BLCC_AST_BUILTIN_TYPE
	    || ty->kind == BLCC_AST_STRUCT_TYPE
	    || ty->kind == BLCC_AST_ARRAY_TYPE;
}

static BlccNode *struct_type(BlccExpr *e, const BlccNode *node)
{
	BlccNode *ty = e->h->expr_type(e->h->ud, node);

	return (ty != 0 && ty->kind == BLCC_AST_STRUCT_TYPE) ? ty : 0;
}

static int starts_type(BlccExpr *e, int k)
{
	Tok *t = blcc_ts_peek(&e->s, k);

	if (t->kind == BLCC_TOK_KW) {
		return in_table(CAST_KW, NELEMS(CAST_KW), t->text);
	}
	return t->kind == BLCC_TOK_ID
	    && e->h->is_typename(e->h->ud, t->text);
}

/* ---- the lvalue law (expr_parser.py:855-882) ---------------------------- *
 * The M4 W-U group-as-lvalue route (StmtExpr dispatch, _se_lvalue_law,
 * se_transparent) rides the parse_stmts hook and is DEFERRED to T5d —
 * unreachable while the hook is NULL (parse_primary answers the era
 * "expected an expression" at the `({` door, expr_parser.py:687-689).
 * The `.base` Select-forwarding walk is ported UNCHANGED (a plain `.a`
 * select must not hide a non-lvalue base check from the _LVALUE_KINDS
 * wall below; `->` and `[]` do NOT forward — era rows a23/a24/a25). */

/* era se_transparent (expr_parser.py:46, module-level): the group is
 * TRANSPARENT when it carries ONE expression statement and nothing else
 * (empty `;` statements and the value-lift tail carry no statement;
 * label wrappers are see-through). L1-L5 law, MC 12739. */
static int se_transparent(const BlccNode *n)
{
	long body = n->n_kids - (n->imm & 1), i;

	for (i = 0; i < body; i++) {
		const BlccNode *s = n->kids[i];

		while (s != 0 && s->kind == BLCC_AST_LABEL) {
			s = s->n_kids > 0 ? s->kids[0] : 0;
		}
		if (s != 0 && s->kind == BLCC_AST_EXPR_STMT
		    && s->n_kids == 0) {
			continue;
		}
		return 0;
	}
	return 1;
}

/* era _se_lvalue_law (expr_parser.py:883): THE statement-expression-as-
 * lvalue law at the ONE place that knows the position IS an lvalue
 * position. L2 (any other body statement kills it), L5 (volatile final)
 * and L4 (non-lvalue final) all refuse LOUD, gcc's sentence shape. */
static int se_lvalue_law(BlccExpr *e, BlccNode *n, const Tok *tok,
                        const char *context)
{
	while (n->kind == BLCC_AST_STMT_EXPR) {
		BlccNode *value = (n->imm & 1)
		    ? n->kids[n->n_kids - 1] : 0;

		if (value == 0 || !se_transparent(n)) {
			LOUD1("sema", tok, blcc_expr_what(e->c, n),
			    "lvalue required as %s operand \xe2\x80\x94 "
			    "'({...})' is not an lvalue here: the body "
			    "must be ONE expression statement whose final "
			    "expression is modifiable (\xc2\xa7" "2.4e, "
			    "gcc LOUD twin)", context);
		}
		if (e->h->volatile_final != 0
		    && e->h->volatile_final(e->h->ud, value)) {
			LOUD1("sema", tok, blcc_expr_what(e->c, n),
			    "lvalue required as %s operand \xe2\x80\x94 "
			    "the final expression of the '({...})' is "
			    "volatile-qualified, which is never an lvalue "
			    "(\xc2\xa7" "2.4e, gcc LOUD twin)", context);
		}
		n = value;
	}
	if (!(n->kind == BLCC_AST_IDENT || n->kind == BLCC_AST_INDEX
	    || n->kind == BLCC_AST_SELECT
	    || (n->kind == BLCC_AST_UNARY && strcmp(n->text, "*") == 0))) {
		LOUD1("sema", tok, blcc_expr_what(e->c, n),
		    "lvalue required as %s operand \xe2\x80\x94 the final "
		    "expression of the '({...})' is not an lvalue "
		    "(\xc2\xa7" "2.4e, gcc LOUD twin)", context);
	}
	return 0;
}

static int check_lvalue(BlccExpr *e, BlccNode *node, const Tok *tok,
                       const char *context)
{
	int ok;
	BlccNode *base;

	if (node->kind == BLCC_AST_STMT_EXPR) {
		return se_lvalue_law(e, node, tok, context);
	}
	base = node;
	while (base->kind == BLCC_AST_SELECT && base->imm == 0) {
		base = base->kids[0];
	}
	if (base->kind == BLCC_AST_STMT_EXPR) {
		return se_lvalue_law(e, base, tok, context);
	}
	ok = node->kind == BLCC_AST_IDENT || node->kind == BLCC_AST_INDEX
	    || node->kind == BLCC_AST_SELECT
	    || (node->kind == BLCC_AST_UNARY
	        && strcmp(node->text, "*") == 0);
	if (!ok) {
		LOUD1("parse", tok, blcc_expr_what(e->c, node),
		      "cannot apply %s to a non-l-value expression", context);
	}
	return 0;
}

/* ---- forward decls -------------------------------------------------------- */

static BlccNode *parse_binary(BlccExpr *e, int min_prec);
static BlccNode *parse_unary(BlccExpr *e);
static BlccNode *parse_primary(BlccExpr *e);
static BlccNode *postfix_from(BlccExpr *e, BlccNode *node);
static BlccNode *parse_comma_w(BlccExpr *e);
static BlccNode *cond_after_test(BlccExpr *e, BlccNode *test, const Tok *t);
static BlccNode *cond_tail(BlccExpr *e);

/* Argument/child vectors: arena copy-doubling (blcc_ast_add's growth
 * law; no free, §4.9). v[0] stable until the first grow. */
typedef struct { BlccNode **v; int n, cap; } NodeVec;

static int vec_push(BlccExpr *e, NodeVec *a, BlccNode *nd)
{
	if (a->n == a->cap) {
		int nc = a->cap ? a->cap * 2 : 8, i;
		BlccNode **nv = blcc_arena_alloc(&e->c->arena,
		    (size_t)nc * sizeof(nv[0]));

		if (nv == 0) {
			return 0;                       /* §4.1 ICE halted */
		}
		for (i = 0; i < a->n; i++) {
			nv[i] = a->v[i];
		}
		a->v = nv;
		a->cap = nc;
	}
	a->v[a->n++] = nd;
	return 1;
}

/* ---- the entry levels (expr_parser.py:175-246) --------------------------- */

static BlccNode *parse_comma_w(BlccExpr *e)
{
	BlccNode *left = blcc_expr_assign(e);

	while (left != 0 && blcc_ts_accept_punct(&e->s, ",")) {
		BlccNode *right = blcc_expr_assign(e);
		BlccNode *nd;

		if (right == 0) {
			return 0;
		}
		nd = node_at(e, BLCC_AST_COMMA, left);
		blcc_ast_add(e->c, nd, left);
		blcc_ast_add(e->c, nd, right);
		left = nd;
	}
	return left;
}

BlccNode *blcc_expr_comma(BlccExpr *e)
{
	return parse_comma_w(e);
}

BlccNode *blcc_expr_assign(BlccExpr *e)
{
	BlccNode *left = parse_binary(e, 0);
	Tok *t;
	const char *op;

	if (left == 0) {
		return 0;
	}
	t = blcc_ts_peek(&e->s, 0);
	if (t->kind != BLCC_TOK_PUNCT) {
		return left;
	}
	op = t->text;
	if (strcmp(op, "?") == 0) {
		/* §1c AMENDMENT v4.2 (MC 12486): `?:` IS the entry
		 * level's operator; assignment binds LOOSER than it. */
		return cond_after_test(e, left, t);
	}
	if (strcmp(op, "=") == 0
	    || in_table(CMP_ASSIGN, NELEMS(CMP_ASSIGN), op)) {
		BlccNode *value;
		int plain = strcmp(op, "=") == 0;

		blcc_ts_next(&e->s);
		value = blcc_expr_assign(e);             /* right-associative */
		if (value == 0) {
			return 0;
		}
		if (check_lvalue(e, left, t, "assignment") != 0) {
			return 0;
		}
		if (!plain && struct_type(e, left) != 0) {
			/* W-H COMMIT-2 (expr_parser.py:189-201): the plain
			 * `=` moved to the MEASURED block-copy law decided
			 * by FULL types at codegen; the COMPOUND ops keep
			 * the shipped §5 sentence (`s += t` is gcc rc1). */
			LOUDN("sema", t, op,
				"'struct assignment' is not in the subset (§5) — assign member by member");
		}
		{ /* era location law: the node rides the LEFT position. */
			BlccNode *nd = node_at(e,
			    plain ? BLCC_AST_ASSIGN : BLCC_AST_ASSIGN_OP,
			    left);

			if (!plain) {
				nd->text = op;
			}
			blcc_ast_add(e->c, nd, left);
			blcc_ast_add(e->c, nd, value);
			return nd;
		}
	}
	return left;
}

static BlccNode *cond_after_test(BlccExpr *e, BlccNode *test, const Tok *t)
{
	BlccNode *nd = node_tok(e, BLCC_AST_COND, t);

	blcc_ts_next(&e->s);                            /* consume '?' */
	if (blcc_ts_at_punct(&e->s, ":")) {
		/* GNU `a ?: b` — a evaluated ONCE, its value when true
		 * (expr_parser.py:212-217): arm1 None → 2 kids, gnu=1. */
		BlccNode *tail;

		blcc_ts_next(&e->s);
		tail = cond_tail(e);
		if (tail == 0) {
			return 0;
		}
		nd->imm = 1;
		blcc_ast_add(e->c, nd, test);
		blcc_ast_add(e->c, nd, tail);
		return nd;
	}
	{ /* MIDDLE = a full comma expression; THIRD = a conditional-
	   * expression WITHOUT the assignment level (`a ? b : c = d`
	   * is a syntax error, gcc rc1 — the harness trailing check). */
		BlccNode *middle = parse_comma_w(e);
		BlccNode *third;

		if (middle == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ":") == 0) {
			return 0;
		}
		third = cond_tail(e);
		if (third == 0) {
			return 0;
		}
		blcc_ast_add(e->c, nd, test);
		blcc_ast_add(e->c, nd, middle);
		blcc_ast_add(e->c, nd, third);
		return nd;
	}
}

/* _parse_cond_tail (expr_parser.py:223-230): binary + nested `?:`,
 * right-assoc chains ride the recursion — no assignment. */
static BlccNode *cond_tail(BlccExpr *e)
{
	BlccNode *left = parse_binary(e, 0);
	Tok *t;

	if (left == 0) {
		return 0;
	}
	t = blcc_ts_peek(&e->s, 0);
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "?") == 0) {
		return cond_after_test(e, left, t);
	}
	return left;
}

/* ---- binary: precedence climbing, left-associative (250-267) ------------ */

static BlccNode *parse_binary(BlccExpr *e, int min_prec)
{
	BlccNode *left = parse_unary(e);

	while (left != 0) {
		Tok *t = blcc_ts_peek(&e->s, 0);
		int prec;
		BlccNode *right, *nd;

		if (t->kind != BLCC_TOK_PUNCT) {
			return left;
		}
		prec = op_prec(t->text);
		if (prec < min_prec) {
			return left;
		}
		blcc_ts_next(&e->s);
		right = parse_binary(e, prec + 1);
		if (right == 0) {
			return 0;
		}
		if (strcmp(t->text, "==") == 0 || strcmp(t->text, "!=") == 0) {
			if (struct_type(e, left) != 0
			    || struct_type(e, right) != 0) {
				LOUDN("sema", t, t->text,
				      "'struct comparison' is not in the subset (§5)");
			}
		}
		nd = node_tok(e, BLCC_AST_BINARY, t);
		nd->text = t->text;
		blcc_ast_add(e->c, nd, left);
		blcc_ast_add(e->c, nd, right);
		left = nd;
	}
	return 0;                                       /* parse_unary 0 */
}

/* ---- unary, casts, the sizeof family (expr_parser.py:271-362) ---------- */

static BlccNode *parse_sizeof(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_next(&e->s);                   /* 'sizeof' */
	BlccNode *nd, *kid;

	if (blcc_ts_at_punct(&e->s, "(")) {
		blcc_ts_next(&e->s);
		if (starts_type(e, 0)) {
			kid = h->parse_type(h->ud);           /* parenthesized TYPE */
			if (kid == 0) {
				return 0;
			}
			if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
				return 0;
			}
			/* §1 row 10a sizeof arm: the literal is built and
			 * DISCARDED; the answer is the TYPE's size (§5
			 * compound literals, gcc-measured; era :303-315). */
			if (blcc_ts_at_punct(&e->s, "{") && h->parse_init != 0) {
				BlccNode *init = h->parse_init(h->ud);

				if (init != 0 && h->norm_init != 0) {
					init = h->norm_init(h->ud, kid, init, t);
				}
				if (init == 0) {
					return 0;
				}
			}
			nd = node_tok(e, BLCC_AST_SIZEOF, t);
			blcc_ast_add(e->c, nd, kid);
			return nd;
		}
		kid = parse_comma_w(e);                     /* the W-G arm */
		if (kid == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
			return 0;
		}
		nd = node_tok(e, BLCC_AST_SIZEOF, t);
		blcc_ast_add(e->c, nd, kid);
		return nd;
	}
	if (starts_type(e, 0)) {
		kid = h->parse_type(h->ud);
		if (kid == 0) {
			return 0;
		}
		nd = node_tok(e, BLCC_AST_SIZEOF, t);
		blcc_ast_add(e->c, nd, kid);
		return nd;
	}
	kid = parse_unary(e);                           /* unary operator */
	if (kid == 0) {
		return 0;
	}
	nd = node_tok(e, BLCC_AST_SIZEOF, t);
	blcc_ast_add(e->c, nd, kid);
	return nd;
}

static BlccNode *parse_alignof(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_next(&e->s);                   /* an alignof word */
	BlccNode *nd, *kid;

	if (blcc_ts_at_punct(&e->s, "(")) {
		blcc_ts_next(&e->s);
		if (!starts_type(e, 0)) {
			kid = parse_comma_w(e);               /* the W2.5 arm */
			if (kid == 0) {
				return 0;
			}
			if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
				return 0;
			}
			nd = node_tok(e, BLCC_AST_ALIGNOF, t);
			blcc_ast_add(e->c, nd, kid);
			return nd;
		}
		kid = h->parse_type(h->ud);
		if (kid == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
			return 0;
		}
		nd = node_tok(e, BLCC_AST_ALIGNOF, t);
		blcc_ast_add(e->c, nd, kid);
		return nd;
	}
	/* Bare form takes an EXPRESSION (era :359-361: the type word
	 * answers the parse wall, matching gcc rc1) — WRAPPED in the
	 * Alignof node, the era arm builds Alignof(t, None, primary). */
	{
		BlccNode *arg = parse_primary(e);
		BlccNode *nd;

		if (arg == 0) {
			return 0;
		}
		nd = node_tok(e, BLCC_AST_ALIGNOF, t);
		blcc_ast_add(e->c, nd, arg);
		return nd;
	}
}

static BlccNode *parse_unary(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_peek(&e->s, 0);

	if (t->kind == BLCC_TOK_PUNCT) {
		if (in_table(UNARY_PUNCT, NELEMS(UNARY_PUNCT), t->text)) {
			BlccNode *operand, *nd;

			blcc_ts_next(&e->s);
			operand = parse_unary(e);
			if (operand == 0) {
				return 0;
			}
			/* M4 W-U &-of-a-group rides _se_lvalue_law — the
			 * StmtExpr route DEFERRED to T5d (unreachable:
			 * no StmtExpr node can exist behind a NULL
			 * parse_stmt_expr hook). */
			nd = node_tok(e, BLCC_AST_UNARY, t);
			nd->text = t->text;
			blcc_ast_add(e->c, nd, operand);
			return nd;
		}
		if (strcmp(t->text, "++") == 0 || strcmp(t->text, "--") == 0) {
			BlccNode *operand, *nd;

			blcc_ts_next(&e->s);
			operand = parse_unary(e);
			if (operand == 0) {
				return 0;
			}
			if (check_lvalue(e, operand, t,
			        t->text[0] == '+' ? "'++'" : "'--'") != 0) {
				return 0;
			}
			nd = node_tok(e, BLCC_AST_INCDEC, t);
			nd->text = t->text;
			nd->imm = 1;                            /* prefix */
			blcc_ast_add(e->c, nd, operand);
			return nd;
		}
	}
	if (t->kind == BLCC_TOK_KW) {
		if (strcmp(t->text, "sizeof") == 0) {
			return parse_sizeof(e);
		}
		if (in_table(ALIGNOF_WORDS, NELEMS(ALIGNOF_WORDS), t->text)) {
			return parse_alignof(e);
		}
	}
	if (strcmp(t->text, "(") == 0 && t->kind == BLCC_TOK_PUNCT
	    && starts_type(e, 1)) {
		BlccNode *typ, *nd;

		blcc_ts_next(&e->s);                        /* '(' */
		typ = h->parse_type(h->ud);
		if (typ == 0) {
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
			return 0;
		}
		if (blcc_ts_at_punct(&e->s, "{") && h->parse_init != 0) {
			BlccNode *init = h->parse_init(h->ud);
			BlccNode *cl;

			if (init == 0) {
				return 0;
			}
			if (h->norm_init != 0) {
				init = h->norm_init(h->ud, typ, init, t);
				if (init == 0) {
					return 0;
				}
			}
			cl = node_tok(e, BLCC_AST_COMPOUND_LIT, t);
			blcc_ast_add(e->c, cl, typ);
			blcc_ast_add(e->c, cl, init);
			return postfix_from(e, cl);             /* §5 row 10a */
		}
		{
			BlccNode *operand = parse_unary(e);     /* NOT postfix:
			 * (T)E is unary; `p->f` must not bind tighter */

			if (operand == 0) {
				return 0;
			}
			nd = node_tok(e, BLCC_AST_CAST, t);
			blcc_ast_add(e->c, nd, typ);
			blcc_ast_add(e->c, nd, operand);
			return nd;
		}
	}
	{
		BlccNode *node = parse_primary(e);

		return node == 0 ? 0 : postfix_from(e, node);
	}
}

/* ---- call/argument surfaces (628-653, 703-727) -------------------------- */

static int parse_call_args(BlccExpr *e, NodeVec *out)
{
	Tok *t;

	if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
		return 0;
	}
	if (blcc_ts_accept_punct(&e->s, ")")) {
		return 1;
	}
	for (;;) {
		BlccNode *arg;

		t = blcc_ts_peek(&e->s, 0);
		if (t->kind == BLCC_TOK_PUNCT
		    && strcmp(t->text, "...") == 0) {
			LOUDN("sema", t, "...",
			      "'variadic' calls are not in the subset (§5)");
		}
		arg = blcc_expr_assign(e);
		if (arg == 0 || vec_push(e, out, arg) == 0) {
			return 0;
		}
		if (!blcc_ts_accept_punct(&e->s, ",")) {
			break;
		}
	}
	return blcc_ts_expect_punct(e, "parse", ")") != 0;
}

/* Every __builtin_types_compatible_p argument is a TYPE (§2.12): the
 * unregistered-identifier arm is the §8 LOUD (a TYPE, not an
 * expression — the kernel's types.h:317 wall). */
static int parse_type_args(BlccExpr *e, const Tok *open, NodeVec *out)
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
		if (ty == 0 || vec_push(e, out, ty) == 0) {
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

static BlccNode *fold_offsetof(BlccExpr *e, const Tok *t,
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
			BlccNode *idx = parse_binary(e, 1);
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

static BlccNode *fold_gnu_builtin(BlccExpr *e, const Tok *t,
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
		nd = node_tok(e, BLCC_AST_CAST, t);
		typ = node_tok(e, BLCC_AST_BUILTIN_TYPE, t);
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

/* ---- _Generic (§1 row 6e, expr_parser.py:805-851) ----------------------- */

static BlccNode *parse_generic(BlccExpr *e, const Tok *t)
{
	const BlccExprHooks *h = e->h;
	BlccNode *control, *def = 0, *nd;
	NodeVec assocs;
	int old, have_default = 0;

	assocs.v = 0;
	assocs.n = assocs.cap = 0;
	if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
		return 0;
	}
	control = blcc_expr_assign(e);
	if (control == 0) {
		return 0;
	}
	for (;;) {
		Tok *d;
		BlccNode *ty, *expr;

		if (!blcc_ts_accept_punct(&e->s, ",")) {
			break;
		}
		d = blcc_ts_peek(&e->s, 0);
		old = e->lenient_calls;
		e->lenient_calls = 1;             /* §2.12/§6: every
		                                 * association PARSES */
		if (d->kind == BLCC_TOK_KW && strcmp(d->text, "default") == 0) {
			blcc_ts_next(&e->s);
			if (have_default) {
				e->lenient_calls = old;
				LOUDN("sema", d, "default",
					"'_Generic' has more than one 'default' association (§2.6d)");
			}
			if (blcc_ts_expect_punct(e, "parse", ":") == 0) {
				e->lenient_calls = old;
				return 0;
			}
			def = blcc_expr_assign(e);
			e->lenient_calls = old;
			if (def == 0) {
				return 0;
			}
			have_default = 1;
			continue;
		}
		if (d->kind == BLCC_TOK_ID
		    && !h->is_typename(h->ud, d->text)) {
			e->lenient_calls = old;
			LOUDN("parse", d, d->text,
				"_Generic association needs a type name, not identifier '%s'",
				d->text);
		}
		ty = h->parse_type(h->ud);
		if (ty == 0) {
			e->lenient_calls = old;
			return 0;
		}
		if (blcc_ts_expect_punct(e, "parse", ":") == 0
		    || vec_push(e, &assocs, ty) == 0) {
			e->lenient_calls = old;
			return 0;
		}
		expr = blcc_expr_assign(e);
		e->lenient_calls = old;
		if (expr == 0 || vec_push(e, &assocs, expr) == 0) {
			return 0;
		}
	}
	if (blcc_ts_expect_punct(e, "parse", ")") == 0) {
		return 0;
	}
	nd = node_tok(e, BLCC_AST_GENERIC, t);
	blcc_ast_add(e->c, nd, control);
	{
		int i;

		for (i = 0; i < assocs.n; i++) {
			blcc_ast_add(e->c, nd, assocs.v[i]);
		}
	}
	if (def != 0) {
		blcc_ast_add(e->c, nd, def);            /* field order: last */
	}
	return nd;
}

/* ---- postfix: calls, subscripts, selects, ++/-- (366-623) --------------- */

static BlccNode *postfix_from(BlccExpr *e, BlccNode *node)
{
	const BlccExprHooks *h = e->h;

	for (;;) {
		Tok *t = blcc_ts_peek(&e->s, 0);
		NodeVec args;
		int i;

		args.v = 0;
		args.n = args.cap = 0;
		if (t->kind != BLCC_TOK_PUNCT) {
			return node;
		}
		if (strcmp(t->text, "(") == 0) {
			BlccNode *callee = node;

			if (node->kind == BLCC_AST_IDENT
			    && strcmp(node->text, "__builtin_va_arg") == 0) {
				BlccNode *a0, *a1;
				Tok *d;

				if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
					return 0;
				}
				a0 = blcc_expr_assign(e);
				if (a0 == 0
				    || blcc_ts_expect_punct(e, "parse", ",") == 0) {
					return 0;
				}
				d = blcc_ts_peek(&e->s, 0);
				if (!(d->kind == BLCC_TOK_KW
				      || (d->kind == BLCC_TOK_ID
				          && h->is_typename(h->ud, d->text)))) {
					/* §2.7: the kernel's u64/spinlock_t/
					 * wait_queue_entry_t crowd is a
					 * typedef-name (the id+is_typename
					 * arm); a variable stays LOUD. */
					LOUDN("sema", t, d->text,
						"'__builtin_va_arg' takes (expression, TYPE) (§2.7)");
				}
				a1 = h->parse_type(h->ud);
				if (a1 == 0
				    || blcc_ts_expect_punct(e, "parse", ")") == 0) {
					return 0;
				}
				node = node_tok(e, BLCC_AST_CALL, t);
				blcc_ast_add(e->c, node, callee);
				blcc_ast_add(e->c, node, a0);
				blcc_ast_add(e->c, node, a1);
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_types_compatible_p") == 0) {
				if (parse_type_args(e, t, &args) == 0) {
					return 0;
				}
				node = node_tok(e, BLCC_AST_CALL, t);
				blcc_ast_add(e->c, node, callee);
				for (i = 0; i < args.n; i++) {
					blcc_ast_add(e->c, node, args.v[i]);
				}
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_constant_p") == 0) {
				int old_cf = e->choose_folded, saw;
				int known;
				long throwaway;

				/* M4 W-AK window: save/reset/restore incl. the
				 * failure path (era `finally` runs on raise). */
				e->choose_folded = 0;
				if (parse_call_args(e, &args) == 0) {
					e->choose_folded = old_cf;
					return 0;
				}
				saw = e->choose_folded;
				e->choose_folded = old_cf || saw;
				if (args.n != 1) {
					LOUDN("sema", t, "__builtin_constant_p",
						"'__builtin_constant_p' takes exactly 1 argument (§2.11)");
				}
				known = args.v[0]->kind == BLCC_AST_STR_LIT
				    || (h->fold_truthy != 0
				        && h->fold_truthy(h->ud, args.v[0],
				                          &throwaway));
				if (!known && saw) {
					/* §2.11×§2.6: the answer HANGS on a
					 * choose arm we could not type —
					 * DEFER, answering neither 0 nor 1. */
					node = node_tok(e, BLCC_AST_BCP_DEFERRED, t);
					blcc_ast_add(e->c, node, args.v[0]);
					continue;
				}
				node = node_tok(e, BLCC_AST_INT_LIT, t);
				node->imm = known;
				node->text = "int";
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_offsetof") == 0) {
				node = fold_offsetof(e, t, node->text);
				if (node == 0) {
					return 0;
				}
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_extract_return_addr") == 0) {
				if (parse_call_args(e, &args) == 0) {
					return 0;
				}
				if (args.n != 1) {
					LOUDN("sema", t, "__builtin_extract_return_addr",
						"'__builtin_extract_return_addr' takes exactly 1 argument (§1 row 19)");
				}
				node = args.v[0];                   /* no-op (x86) */
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_object_size") == 0) {
				long cv, v;

				if (parse_call_args(e, &args) == 0) {
					return 0;
				}
				if (args.n != 2) {
					LOUDN("sema", t, "__builtin_object_size",
						"'__builtin_object_size' takes 2 arguments (§1 row 19)");
				}
				if (h->fold_truthy == 0
				    || !h->fold_truthy(h->ud, args.v[1], &cv)
				    || cv < 0 || cv > 3) {
					LOUDN("sema", args.v[1], node->text,
						"'__builtin_object_size' needs a constant 0..3 type argument (§1 row 19)");
				}
				v = h->objsize != 0 ? h->objsize(h->ud, args.v[0]) : -1;
				node = node_tok(e, BLCC_AST_INT_LIT, t);
				node->imm = v;
				node->text = "unsigned long";
				continue;
			}
			if (node->kind == BLCC_AST_IDENT
			    && (strcmp(node->text, "__builtin_add_overflow") == 0
			        || strcmp(node->text,
			              "__builtin_sub_overflow") == 0
			        || strcmp(node->text,
			              "__builtin_mul_overflow") == 0)) {
				/* §1 row 16 (M4 W1): the family is ONE shape
				 * (§4.9: the spelling add|sub|mul); the era
				 * OVERFLOW_NAMES tuple is EXACT. */
				const char *nm = node->text;
				BlccNode *nd;

				if (parse_call_args(e, &args) == 0) {
					return 0;
				}
				if (args.n != 3) {
					LOUDN("sema", t, nm,
						"'%s' takes exactly 3 arguments (§1 row 16)",
						nm);
				}
				nd = node_tok(e, BLCC_AST_OVERFLOW, t);
				nd->text = blcc_arena_strdup(&e->c->arena,
				    nm + 10, 3);
				blcc_ast_add(e->c, nd, args.v[0]);
				blcc_ast_add(e->c, nd, args.v[1]);
				blcc_ast_add(e->c, nd, args.v[2]);
				node = nd;
				continue;
			}
			if (node->kind == BLCC_AST_IDENT
			    && (strcmp(node->text, "__builtin_expect") == 0
			        || strcmp(node->text,
			              "__builtin_choose_expr") == 0)) {
				int old_cf = e->choose_folded;
				int old_len = e->lenient_calls;
				const char *nm = node->text;
				BlccNode *folded;

				/* M4 W-AK windows (era `finally` on ALL paths):
				 * the choose_folded probe AND the lenient
				 * call window — a DISCARDED choose arm's
				 * unknown callable is never reached. */
				e->choose_folded = 0;
				e->lenient_calls = 1;
				if (parse_call_args(e, &args) == 0) {
					e->lenient_calls = old_len;
					e->choose_folded = old_cf;
					return 0;
				}
				e->lenient_calls = old_len;
				folded = fold_gnu_builtin(e, t, nm, &args);
				if (folded == 0) {
					e->choose_folded = old_cf;
					return 0;
				}
				node = folded;
				continue;
			}
			if (parse_call_args(e, &args) == 0) {
				return 0;
			}
			if (node->kind != BLCC_AST_IDENT) {
				/* M4 W17b {§8-DOOR} (core.c:1562): the
				 * mirror-typed function designator rides
				 * _callable_ty — the gate, not the message,
				 * is the fix. */
				if (!e->lenient_calls && !callable_ty(e, node)) {
					if (twin_measured(h->expr_type(h->ud, node))) {
						LOUDN("sema", t,
							"call",
							"called object is not a 'function' or a 'function pointer' (§8 — gcc rc1 twin)");
					}
					LOUDN("sema", t, "call",
						"called object is not a 'function' or a 'function pointer' (§8 — blcc-only: the light mirror cannot prove this target callable; measured rc1 twins ride the concrete scalar/struct/union/array class only)");
				}
			} else if (!h->callable_known(h->ud, node->text)) {
				if (e->lenient_calls) {
					/* inside a folded choose/bcp arm: the
					 * discarded arm's call is never reached
					 * (the W17b gate stays for real calls). */
					node = node_tok(e, BLCC_AST_CALL, t);
					blcc_ast_add(e->c, node, callee);
					for (i = 0; i < args.n; i++) {
						blcc_ast_add(e->c, node, args.v[i]);
					}
					continue;
				}
				if (h->expr_type(h->ud, node) == 0) {
					LOUDN("sema", t, node->text,
						"no declaration for callable '%s' — not a declared function or §6 builtin",
						node->text);
				}
				if (!callable_ty(e, node)) {
					if (twin_measured(h->expr_type(h->ud, node))) {
						LOUDN("sema", t, node->text,
							"called object '%s' is not a 'function' or a 'function pointer' (§8 — gcc rc1 twin)",
							node->text);
					}
					LOUDN("sema", t, node->text,
						"called object '%s' is not a 'function' or a 'function pointer' (§8 — blcc-only: the declared type is not in the measured rc1-twin class; no oracle claim)",
						node->text);
				}
			}
			node = node_tok(e, BLCC_AST_CALL, t);
			blcc_ast_add(e->c, node, callee);
			for (i = 0; i < args.n; i++) {
				blcc_ast_add(e->c, node, args.v[i]);
			}
			continue;
		}
		if (strcmp(t->text, "[") == 0) {
			BlccNode *index, *nd;

			blcc_ts_next(&e->s);
			index = parse_comma_w(e);             /* the W-G arm:
			 * a[0,1] is the comma's value 1 (gcc rc0,
			 * spinlock.h:117 class) */
			if (index == 0
			    || blcc_ts_expect_punct(e, "parse", "]") == 0) {
				return 0;
			}
			nd = node_tok(e, BLCC_AST_INDEX, t);
			blcc_ast_add(e->c, nd, node);
			blcc_ast_add(e->c, nd, index);
			node = nd;
			continue;
		}
		if (strcmp(t->text, ".") == 0 || strcmp(t->text, "->") == 0) {
			Tok *member = blcc_ts_next(&e->s), *id;
			BlccNode *nd;

			id = blcc_ts_expect_id(e, "parse");
			if (id == 0) {
				return 0;
			}
			(void)member;
			nd = node_tok(e, BLCC_AST_SELECT, t);
			nd->text = id->text;
			nd->imm = t->text[1] == '>' ? 1 : 0;  /* arrow */
			blcc_ast_add(e->c, nd, node);
			node = nd;
			continue;
		}
		if (strcmp(t->text, "++") == 0 || strcmp(t->text, "--") == 0) {
			BlccNode *nd;

			blcc_ts_next(&e->s);
			if (check_lvalue(e, node, t,
			        t->text[0] == '+' ? "'++'" : "'--'") != 0) {
				return 0;
			}
			nd = node_tok(e, BLCC_AST_INCDEC, t);
			nd->text = t->text;
			nd->imm = 0;                          /* postfix */
			blcc_ast_add(e->c, nd, node);
			node = nd;
			continue;
		}
		return node;
	}
}

/* ---- primary (656-701) --------------------------------------------------- */

static BlccNode *parse_primary(BlccExpr *e)
{
	const BlccExprHooks *h = e->h;
	Tok *t = blcc_ts_next(&e->s);
	BlccNode *nd;

	if (t->kind == BLCC_TOK_INT) {
		nd = node_tok(e, BLCC_AST_INT_LIT, t);
		nd->imm = t->imm;
		nd->text = blcc_tok_itype(t);
		return nd;
	}
	if (t->kind == BLCC_TOK_CHAR) {
		nd = node_tok(e, BLCC_AST_CHAR_LIT, t);
		nd->imm = t->imm;
		return nd;
	}
	if (t->kind == BLCC_TOK_FLT) {
		/* §4.2 imm law: the C Tok carries NO IEEE-bits face
		 * (FP-free); the differential excludes the flt leg —
		 * disclosed DEFERRED row, §4.9(c). */
		nd = node_tok(e, BLCC_AST_FLOAT_LIT, t);
		nd->imm = t->imm;
		nd->text = blcc_tok_itype(t);
		return nd;
	}
	if (t->kind == BLCC_TOK_STR || t->kind == BLCC_TOK_WSTR) {
		size_t vl = 0;
		char *v = blcc_lex_str_value(e->c, t, &vl);

		nd = node_tok(e,
		    t->kind == BLCC_TOK_STR ? BLCC_AST_STR_LIT
		    : BLCC_AST_WSTR_LIT, t);
		if (v != 0) {
			nd->text = v;
			nd->len = vl;
		} else {
			/* The merged-literal-with-backslash corner the T3
			 * port disclosed: the era value face survives,
			 * the C text rebuild is the face (T3-evidence). */
			nd->text = t->text;
			nd->len = t->len;
		}
		return nd;
	}
	if (t->kind == BLCC_TOK_ID) {
		nd = node_tok(e, BLCC_AST_IDENT, t);
		nd->text = t->text;
		nd->len = t->len;
		return nd;
	}
	if (t->kind == BLCC_TOK_KW && strcmp(t->text, "_Generic") == 0) {
		return parse_generic(e, t);
	}
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "&&") == 0) {
		/* §2.6 labels-as-values: `&&label` is a primary
		 * (_THIS_IP_). gcc accepts the parse, codegen LOUDs. */
		Tok *lt = blcc_ts_expect_id(e, "parse");

		if (lt == 0) {
			return 0;
		}
		nd = node_tok(e, BLCC_AST_LABEL_ADDR, t);
		nd->text = lt->text;
		return nd;
	}
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "(") == 0) {
		if (blcc_ts_at_punct(&e->s, "{")) {
			/* §1 row 6 / §2.4 GNU statement-expression: the
			 * era bare-unit face (parse_stmts hook absent)
			 * answers the SAME parse wall T5d replaces. */
			if (h->parse_stmt_expr == 0) {
				LOUDN("parse", t, "{",
				      "expected an expression");
			}
			return h->parse_stmt_expr(h->ud, t);
		}
		/* §1c: the PARENTHESIZED form admits the full
		 * `expression` (W-G PROMOTION). */
		nd = parse_comma_w(e);
		if (nd == 0) {
			return 0;
		}
		return blcc_ts_expect_punct(e, "parse", ")") != 0 ? nd : 0;
	}
	LOUDN("parse", t, t->text, "expected an expression");
}

/* ---- init + the stream expect face (lex_model.py:79-93) ------------------ */

void blcc_expr_init(BlccExpr *e, BlccCtx *c, Tok *toks, int n,
                    const char *path, const BlccExprHooks *h)
{
	e->c = c;
	e->s.toks = toks;
	e->s.n = n;
	e->s.i = 0;
	e->path = path;
	e->h = h;
	e->lenient_calls = 0;
	e->choose_folded = 0;
}

Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text)
{
	Tok *t;

	if (blcc_ts_at_punct(&e->s, text)) {
		return blcc_ts_next(&e->s);
	}
	t = blcc_ts_peek(&e->s, 0);
	blcc_diag(e->c, phase, e->path, t->line, t->col, t->text,
	    "expected '%s'", text);
	return 0;
}

Tok *blcc_ts_expect_id(BlccExpr *e, const char *phase)
{
	Tok *t = blcc_ts_peek(&e->s, 0);

	if (t->kind != BLCC_TOK_ID) {
		blcc_diag(e->c, phase, e->path, t->line, t->col, t->text,
		    "expected an identifier");
		return 0;
	}
	return blcc_ts_next(&e->s);
}

/* The pure stream-cursor half (era peek/next/at/accept; NO diag face —
 * the expect_* above own the §8 channel). */
Tok *blcc_ts_peek(BlccTS *s, int k)
{
	int j = s->i + k;

	if (j >= s->n) {
		j = s->n - 1;
	}
	return &s->toks[j];
}

Tok *blcc_ts_next(BlccTS *s)
{
	Tok *t = blcc_ts_peek(s, 0);

	if (t->kind != BLCC_TOK_EOF) {
		s->i++;
	}
	return t;
}

int blcc_ts_at_punct(BlccTS *s, const char *text)
{
	Tok *t = blcc_ts_peek(s, 0);

	return t->kind == BLCC_TOK_PUNCT && strcmp(t->text, text) == 0;
}

int blcc_ts_accept_punct(BlccTS *s, const char *text)
{
	if (blcc_ts_at_punct(s, text)) {
		blcc_ts_next(s);
		return 1;
	}
	return 0;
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

BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode *blcc_unqual(BlccNode *ty);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);

static BlccNode *mint_bty(BlccParser *p, const BlccNode *at,
                          const char *nm)
{
	BlccNode *t = blcc_ast_new(p->c, BLCC_AST_BUILTIN_TYPE, at->file,
	    at->line, at->col);

	if (t != 0) {
		t->text = nm;
	}
	return t;
}

static BlccNode *mint_ptr(BlccParser *p, const BlccNode *at, BlccNode *inner)
{
	BlccNode *t = blcc_ast_new(p->c, BLCC_AST_PTR_TYPE, at->file,
	    at->line, at->col);

	if (t != 0) {
		blcc_ast_add(p->c, t, inner);
	}
	return t;
}

/* _promote_light: §2.2 integer promotion (the narrow scalars name int
 * on LP64); non-narrow and unnamed shapes ride through UNCHANGED. */
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty)
{
	static const char *const NARROW[6] = {
		"char", "signed char", "unsigned char", "short",
		"unsigned short", "_Bool"
	};
	int i;

	if (ty != 0 && ty->kind == BLCC_AST_BUILTIN_TYPE && ty->text != 0) {
		for (i = 0; i < 6; i++) {
			if (strcmp(NARROW[i], ty->text) == 0) {
				return mint_bty(p, ty, "int");
			}
		}
	}
	return ty;
}

/* _light_type_view (parser_core.py:1507): the fold-side walk — an
 * untouched node answers the SAME object (zero churn); a wrapper
 * rebuilds ONLY when its inner resolved; an unresolvable inner
 * answers None. The FAM marker survives the ArrayType rebuild. The
 * TYPE_OF form is UNREACHED (§4.9): it answers None, disclosed. */
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty)
{
	BlccNode *inner;

	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_TYPE_OF) {
		return 0;
	}
	if (ty->kind == BLCC_AST_QUALIFIED) {
		return blcc_light_type_view(p, ty->kids[0]);
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		inner = blcc_light_type_view(p, ty->kids[0]);
		if (inner == 0) {
			return 0;
		}
		if (inner == ty->kids[0]) {
			return ty;
		}
		return mint_ptr(p, ty, inner);
	}
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		inner = blcc_light_type_view(p, ty->kids[0]);
		{
			BlccNode *t;

			if (inner == 0) {
				return 0;
			}
			if (inner == ty->kids[0]) {
				return ty;
			}
			t = blcc_ast_new(p->c, BLCC_AST_ARRAY_TYPE,
			    ty->file, ty->line, ty->col);
			if (t == 0) {
				return 0;
			}
			t->imm = ty->imm;         /* FAM marker rides */
			blcc_ast_add(p->c, t, inner);
			blcc_ast_add(p->c, t, ty->n_kids > 1
			    ? ty->kids[1] : 0);
			return t;
		}
	}
	return ty;
}

/* _uac_name_light (parser_core.py:1647, ONE text two hosts — the
 * mirror's arith arm and the fold's comparison carrier). */
int blcc_uac_name_light(const char *ln, const char *rn, const char **out)
{
	int lr, rr, lu, ru;

	if (ln == 0 || rn == 0) {
		return 0;
	}
	lr = blcc_type_rank(ln);
	rr = blcc_type_rank(rn);
	if (lr < 0 || rr < 0) {
		return 0;
	}
	if (strcmp(ln, rn) == 0) {
		*out = ln;
		return 1;
	}
	lu = blcc_is_unsigned_name(ln);
	ru = blcc_is_unsigned_name(rn);
	if (lu == ru) {
		*out = lr >= rr ? ln : rn;
		return 1;
	}
	if (lu) {
		*out = lr >= rr ? ln : rn;
	} else {
		*out = rr >= lr ? rn : ln;
	}
	return 1;
}

/* _arith_ty_light (parser_core.py:1606): comparisons/logicals answer
 * int; a shift takes its promoted LEFT alone; the arithmetic and
 * bitwise seven take the §2.2 UAC over promoted operands. fp/void/
 * untypeable: None, never a lie. */
static BlccNode *arith_ty_light(BlccParser *p, const BlccNode *node,
                                BlccNode *left, BlccNode *right)
{
	static const char *const SEVEN[7] = { "+", "-", "*", "/", "%",
	                                      "&", "|" };
	int i;
	BlccNode *lt, *rt;
	const char *nm = 0;

	if (node->text != 0 && (strcmp(node->text, "==") == 0
	    || strcmp(node->text, "!=") == 0
	    || strcmp(node->text, "<") == 0
	    || strcmp(node->text, "<=") == 0
	    || strcmp(node->text, ">") == 0
	    || strcmp(node->text, ">=") == 0
	    || strcmp(node->text, "&&") == 0
	    || strcmp(node->text, "||") == 0)) {
		return mint_bty(p, node, "int");
	}
	if (node->text == 0) {
		return 0;
	}
	if (strcmp(node->text, "<<") == 0 || strcmp(node->text, ">>") == 0) {
		if (left == 0 || left->kind != BLCC_AST_BUILTIN_TYPE
		    || left->text == 0) {
			return 0;
		}
		lt = blcc_promote_light(p, left);
		if (lt->text == 0 || blcc_type_rank(lt->text) < 0) {
			return 0;
		}
		return lt;
	}
	{
		int known = strcmp(node->text, "^") == 0;

		for (i = 0; i < 7; i++) {
			if (strcmp(SEVEN[i], node->text) == 0) {
				known = 1;
			}
		}
		if (!known) {
			return 0;
		}
	}
	if (left == 0 || right == 0
	    || left->kind != BLCC_AST_BUILTIN_TYPE
	    || right->kind != BLCC_AST_BUILTIN_TYPE) {
		return 0;
	}
	lt = blcc_promote_light(p, left);
	rt = blcc_promote_light(p, right);
	if (lt->text == 0 || rt->text == 0
	    || blcc_type_rank(lt->text) < 0
	    || blcc_type_rank(rt->text) < 0) {
		return 0;
	}
	if (blcc_uac_name_light(lt->text, rt->text, &nm) == 0) {
		return 0;
	}
	return mint_bty(p, node, nm);
}

/* _fn_decay_light (parser_core.py:1135): the arith VALUE view — an
 * operand already typed rides UNCHANGED; a None Ident naming a known
 * fn takes its declarator FuncType; a raw FuncType mints its
 * Ptr(FuncType) (C 6.7.6.3p7). */
static BlccNode *fn_decay_light(BlccParser *p, const BlccNode *node,
                                BlccNode *ty)
{
	if (ty == 0 && node != 0 && node->kind == BLCC_AST_IDENT) {
		BlccSym *sym = blcc_lookup(p, node->text);

		if (sym != 0 && sym->kind == BLCC_SYM_FN
		    && sym->fty != 0
		    && sym->fty->kind == BLCC_AST_FUNC_TYPE) {
			ty = sym->fty;
		}
	}
	if (ty != 0 && ty->kind == BLCC_AST_FUNC_TYPE) {
		return mint_ptr(p, ty, ty);
	}
	return ty;
}

/* call_target_ret (blcc/types/call_target_ret.py — ONE home): the
 * callee DECAYS (array/func → Ptr), and Ptr(Func) answers the target's
 * return. Every other shape answers None — each caller keeps its own
 * refusal sentence. */
static BlccNode *call_target_ret(BlccParser *p, BlccNode *ty)
{
	if (ty != 0 && (ty->kind == BLCC_AST_ARRAY_TYPE
	    || ty->kind == BLCC_AST_FUNC_TYPE)) {
		ty = mint_ptr(p, ty, ty);
	}
	if (ty != 0 && ty->kind == BLCC_AST_PTR_TYPE
	    && ty->kids[0] != 0
	    && ty->kids[0]->kind == BLCC_AST_FUNC_TYPE) {
		return ty->kids[0]->kids[0];
	}
	return 0;
}

/* the walk_fields twin (blcc/types/walk_fields.py): flat (name, type)
 * with anonymous nested members PROMOTED; named bitfields carry their
 * UNIT type; an anonymous bitfield contributes NO name. */
static BlccNode *walk_field_type(BlccParser *p, const char *tag,
                                 const char *field)
{
	int n;
	BlccNode **ms = blcc_tag_members(p, tag, &n);
	int i;

	if (ms == 0 || n == -1) {
		return 0;
	}
	for (i = 0; i < n; i++) {
		BlccNode *m = ms[i];

		if (m->text != 0) {
			if (strcmp(m->text, field) == 0) {
				return m->kids[0];
			}
			continue;
		}
		if (m->imm > 0) {
			continue;      /* anonymous bitfield: no name */
		}
		if (m->kids[0] != 0 && m->kids[0]->kind == BLCC_AST_STRUCT_TYPE) {
			BlccNode *got = walk_field_type(p,
			    m->kids[0]->text, field);

			if (got != 0) {
				return got;
			}
		}
	}
	return 0;
}

static int light_null_ptr_const(BlccParser *p, const BlccNode *node)
{
	__uint128_t bits;
	int sgn;

	return blcc_fold_truthy128(p, node, &bits, &sgn) != 0 && bits == 0;
}

static const char *light_ptr_key(BlccParser *p, BlccNode *ty)
{
	(void)p;
	ty = blcc_unqual(ty);
	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		return ty->text;
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		return ty->text;
	}
	return 0;
}

/* expr_type (parser_core.py:1164): the light type-of-expression. */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node)
{
	BlccNode *ty, *ot;
	BlccSym *sym;

	if (node == 0) {
		return 0;
	}
	if (node->kind == BLCC_AST_INT_LIT) {
		/* M4 W-Z: the mirror TYPES literals — the itype the
		 * lexer pinned (the signed-64 itype spelling is the
		 * T5d-pinned face). */
		if (node->text == 0) {
			return 0;
		}
		return mint_bty(p, node, node->text);
	}
	if (node->kind == BLCC_AST_CHAR_LIT) {
		return mint_bty(p, node, "int");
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
			return mint_bty(p, node, "int");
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
			if (light_null_ptr_const(p, chosen)) {
				return ot;
			}
			if (light_null_ptr_const(p, other)) {
				return ty;
			}
			{
				const char *ka = light_ptr_key(p, ty);
				const char *kb = light_ptr_key(p, ot);

				if (ka != 0 && strcmp(ka, kb) == 0) {
					return ty;
				}
			}
			return mint_ptr(p, node, mint_bty(p, node, "void"));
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
			left = fn_decay_light(p, node->kids[0], left);
			right = fn_decay_light(p, node->kids[1], right);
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
		return arith_ty_light(p, node, left, right);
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
			return walk_field_type(p, ty->text, node->text);
		}
		return 0;
	}
	if (node->kind == BLCC_AST_CALL && node->n_kids >= 1) {
		/* W-AA: the NAMED fn rides the symbol return; every
		 * other callee DELEGATES to call_target_ret — one
		 * home, never a restated decay law. */
		if (node->kids[0]->kind == BLCC_AST_IDENT) {
			sym = blcc_lookup(p, node->kids[0]->text);
			if (sym != 0 && sym->kind == BLCC_SYM_FN) {
				return sym->ty;
			}
		}
		return call_target_ret(p,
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
			return mint_ptr(p, node, ty);
		}
		return 0;
	}
	return 0;
}
