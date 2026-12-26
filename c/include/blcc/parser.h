/*
 * c/include/blcc/parser.h — the EXPRESSION-PARSER face (DESIGN-v2 §3
 * PARSER-SEMA row, §4.4; M8 T5b, MC 13792 card 13832). Port surface:
 * blcc/expr_parser.py (934 at gate) — precedence climbing + casts +
 * unary + postfix + the §2 builtin-call intercepts, producing ast
 * expression nodes. Expressions ONLY: declarations/statements ride the
 * hooks below and land at T5c/T5d (the era injects the SAME hook set —
 * parser_core.py:87-94 constructs the ExprParser with ten callables;
 * this struct is that construction face, the C-subset answer to
 * Python closures). The loud-rejection law (ARCHITECTURE §5) ports
 * construct-by-construct: every era DiagError site speaks its sentence
 * byte-exactly through blcc_diag and returns 0 (the raise's abort
 * semantics: callers propagate 0 immediately, never past it).
 * §4.4's `blcc_parse` sketch is the T5c entry this half will join; the
 * ellipsis refines exactly as T5a's did (evidence .tmp/T5b-evidence.md).
 */
#ifndef BLCC_PARSER_H
#define BLCC_PARSER_H

#include "blcc.h"
#include "token.h"
#include "ast.h"

/* BlccTS — the era TokenStream face (blcc/lex_model.py:54-93) ported
 * verbatim: peek clamps at the LAST token (the stream always ends with
 * eof, token.h), next never advances past eof. T5c/T5d reuse these
 * stream helpers — ONE mechanism, the expression half minted it here.
 * expect_* speak the era sentence ("expected '<text>'" / "expected an
 * identifier", phase-arg) at the offending token through the owning
 * BlccExpr's §8 channel (the era DiagError read tok.file; the C Tok
 * carries a slot, so the channel answers through e->path — the T3
 * pinning restated) and return 0; on success they return the token. */
typedef struct BlccTS {
	Tok *toks;
	int n;
	int i;
} BlccTS;

struct BlccExpr;

Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_at_punct(BlccTS *s, const char *text);
int blcc_ts_accept_punct(BlccTS *s, const char *text);
Tok *blcc_ts_expect_punct(struct BlccExpr *e, const char *phase,
                          const char *text);
Tok *blcc_ts_expect_id(struct BlccExpr *e, const char *phase);

/* One __builtin_offsetof chain entry (era chain item: a member name, a
 * folded constant index, or the W-J ("dyn", node) arm). Exactly one
 * field is set; order is the era append order. */
typedef struct BlccOffItem {
	const char *name;
	long val;
	BlccNode *dyn;
} BlccOffItem;

/* The host-knowledge hooks — the parser_core.py:87-94 inject face.
 * Every entry receives `ud` (the owning Parser until T5c; the
 * differential harness's fixture table in tests). Semantics mirror the
 * era callables exactly (see expr_parser.c for each ported law site):
 *   is_typename      — the era Parser.is_typename (scope typedef test)
 *   parse_type       — the era parse_type; returns an AST TYPE node
 *                      (BuiltinType/PtrType/Qualified/StructType/…),
 *                      or 0 with the §8 line already emitted
 *   callable_known   — the era callable_known (tables + scope "fn")
 *   expr_type        — the era LIGHT mirror expr_type: an AST type node
 *                      or 0 = "no view" (never a guessed type)
 *   parse_stmt_expr  — T5d; NULL = the bare harness (a `({...})` door
 *                      answers the era's "expected an expression")
 *   fold_truthy      — the era fold_truthy (§2.6); answers 1 + *out,
 *                      or 0 for the era None
 *   fold_offset      — T5e layout fold; NULL answers the era
 *                      "unavailable (§2.13)" door, ported below
 *   parse_init       — T5c brace-init; NULL = no compound literals
 *   norm_init        — the §1 row 10 normalization riding parse_init
 *   objsize          — §1 row 19 resolve; NULL answers the era -1 arm
 *                      (the differential defers the fold face to T5e)
 *   volatile_final   — §2.4e L5 qualifier view; NULL = the era default
 *                      (always False) */
typedef struct BlccExprHooks {
	void *ud;
	int (*is_typename)(void *ud, const char *name);
	BlccNode *(*parse_type)(void *ud);
	int (*callable_known)(void *ud, const char *name);
	BlccNode *(*expr_type)(void *ud, const BlccNode *n);
	BlccNode *(*parse_stmt_expr)(void *ud, const Tok *open);
	int (*fold_truthy)(void *ud, const BlccNode *n, long *out);
	BlccNode *(*fold_offset)(void *ud, BlccNode *ty,
	                         const BlccOffItem *items, int n_items,
	                         const Tok *at);
	BlccNode *(*parse_init)(void *ud);
	BlccNode *(*norm_init)(void *ud, BlccNode *ty, BlccNode *init,
	                       const Tok *at);
	long (*objsize)(void *ud, BlccNode *n);
	int (*volatile_final)(void *ud, const BlccNode *n);
} BlccExprHooks;

/* The parser-half state (era ExprParser instance face: stream + the
 * GNU-fold windows `_lenient_calls` / `_choose_folded`, save/restore
 * law ported in expr_parser.c). `path` names the §8 channel's file
 * face: era tokens carry the file STRING (token.h: the C Tok carries a
 * slot and diagnostics answer through BlccSrc.path — same pinning as
 * the T3 lexer face, single-file until the T4 #line universe joins). */
typedef struct BlccExpr {
	BlccCtx *c;
	BlccTS s;
	const char *path;
	const BlccExprHooks *h;
	int lenient_calls;
	int choose_folded;
} BlccExpr;

void blcc_expr_init(BlccExpr *e, BlccCtx *c, Tok *toks, int n,
                    const char *path, const BlccExprHooks *h);

/* The two pinned entries. blcc_expr_assign = the era parse_expression
 * (assignment/conditional level, right-associative, §1c AMENDMENT v4.2
 * law: `?:` is the entry level's operator and its THIRD operand takes
 * no assignment). blcc_expr_comma = the era parse_comma_expression,
 * the C grammar's `expression` nonterminal (M4 W-G PROMOTION: the
 * comma rides every expression slot; value = RIGHT, LEFT sequenced).
 * Both return 0 with the §8 diagnostic already emitted. */
BlccNode *blcc_expr_assign(BlccExpr *e);
BlccNode *blcc_expr_comma(BlccExpr *e);

/* blcc/types/what.py ported (the §8 literal-naming law: the offending
 * CONSTRUCT as found '...', never a class name). The expression arms
 * live HERE (the PARSER-SEMA row); the BlccTy-facing TYPE arms live in
 * types.c's ty_what (T5a) — one era module, per-face payload dispatch,
 * named in .tmp/T5b-evidence.md. Arena-owned for the composed arms
 * ("<op> expression", "struct <tag>"); static literals otherwise. */
const char *blcc_expr_what(BlccCtx *c, const BlccNode *n);

#endif /* BLCC_PARSER_H */
