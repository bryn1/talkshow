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

/* ---- T5c: the DECLARATION face (parser_core.py slice A) ----------------
 * BlccParser is the era Parser instance: the scope stack (typedef/var/
 * fn/enum symbols), the tag-identity namespaces (file-scope name ==
 * identity; block-scope minted identities, W-Q), the fn re-declaration
 * ledger, the packed-enum registry, the pending Struct/EnumDecl list
 * the type parsers fill, and the FT-adjacency flag. It OWNS the
 * BlccExpr and fills its hooks with the REAL host (the T5b fixture
 * face is superseded ON THIS SURFACE only — mode `expr` keeps its
 * fixture table untouched): is_typename/parse_type/callable_known/
 * expr_type/fold_truthy/parse_init/norm_init all answer here.
 * DEFERRED (disclosed in .tmp/T5c-evidence.md): the NAME rail
 * (typedef-carried aligned/packed retype), mode RETYPE on the typedef
 * owner, __auto_type, typeof(expr), the asm bind suffix (LOUD ported;
 * the register-bind accept rides T5d+), function BODIES (statements
 * are T5d), the _ext_refs TU-end bind (invisible to the AST face). */

enum { BLCC_SYM_TYPEDEF = 0, BLCC_SYM_VAR, BLCC_SYM_FN, BLCC_SYM_ENUM };

typedef struct BlccSym {
	const char *name;
	int kind;                /* BLCC_SYM_* */
	BlccNode *ty;            /* typedef/var type; fn: the RETURN type */
	BlccNode *fty;           /* fn: the declarator FuncType (W17b) */
	long val;                /* enum constant value */
} BlccSym;

typedef struct BlccScope {
	BlccSym *syms;
	int n, cap;
} BlccScope;

/* One captured __attribute__ entry (the W2.5 sink face): nm lives
 * underscore-stripped ("aligned"/"packed"/"section"/"alias"/"mode"/
 * "fallthrough"/"used"/"weak"); `arg` carries aligned's folded
 * argument (0 = bare aligned → 16); `str` carries alias/section's
 * string target and mode's lower-cased mode name. */
typedef struct BlccAttr {
	const char *nm;
	BlccNode *arg;
	const char *str;
} BlccAttr;

typedef struct BlccAttrSink {
	BlccAttr *a;
	int n, cap;
} BlccAttrSink;

/* One fn ledger entry: keys are the _skey strings; keys==0 is the
 * old-style `()` (NO parameter information, W3 law). */
typedef struct BlccFnDecl {
	const char *name;
	const char *ret_key;
	const char *param_key;   /* 0 = no_proto */
	int variadic, is_static;
} BlccFnDecl;

typedef struct BlccParser {
	BlccCtx *c;
	BlccTS s;
	const char *path;        /* the §8 file face ("e.c") */
	BlccExpr expr;
	BlccExprHooks hooks;     /* expr.hooks points here (ud = p) */

	BlccScope *scopes;       /* index 0 = file scope */
	int n_scopes, cap_scopes;
	/* tag namespaces: identity strings are arena-minted; a tag DEFINES
	 * = member wrappers ride STRUCT_DECL nodes, but the layout mirror
	 * reads this table (era struct_tags). m==0 + declared=1 = the
	 * W-Q block forward (incomplete, present). */
	struct BlccTagEnt { const char *ident; BlccNode **m; int m_n; } *tags;
	int n_tags, cap_tags;
	BlccScope tag_scopes[24];  /* name -> identity (string in syms[].name
	                              slot: identity rides the ty slot) */
	int n_tag_scopes;
	struct BlccFileTag { const char *name; } *file_tags;
	int n_file_tags, cap_file_tags;
	BlccAttrSink tag_attrs;    /* identity -> layout attrs (M42) */

	BlccFnDecl *fns;
	int n_fns, cap_fns;

	struct BlccPacked { const char *tag; const char *tyname; } *packed;
	int n_packed, cap_packed;

	BlccNode **pending;      /* Struct/EnumDecls made by the type parsers */
	int n_pending, cap_pending;

	int anon_n, blk_tag_n;
	int bare_type_ok;        /* a tag/enum definition just read */
	int ft_run;              /* FT attribute-decl adjacency (W-K F-1) */
	int switch_depth;
	int params_variadic, params_no_proto;   /* parse_params side channel */
	int scope_lim;           /* scopes capacity backing store in use */

	/* T5d (era _ext_refs, W-U): extern-local references the TU never
	 * declared, recorded FIRST-WINS (era setdefault), BOUND at TU end
	 * (blcc_parse_tu). The width/signedness of every open switch's
	 * CONTROL (era _case_ctrl_ws; a 0-width slot = un-converted). */
	struct BlccExtRef { const char *name; int line, col; BlccNode *ty; }
		*ext_refs;
	int n_ext_refs, cap_ext_refs;
	long *case_w;
	int *case_s;
	int n_case_w, cap_case_w, cap_case_s;
} BlccParser;

/* Init seeds the era __init__ face (§2.7 predefined typedefs, the
 * __va_list_tag members, empty scopes/tag namespaces); toks/n is the
 * stream the expression half joins through the real hooks. */
void blcc_parser_init(BlccParser *p, BlccCtx *c, Tok *toks, int n,
                      const char *path);

/* One declaration statement (era parse_decl): appends *out nodes on rc
 * 0 (a bare tag definition / static assert may yield ZERO — the era
 * out-list is empty there, RC stays 0); rc 2 = the §8 line emitted,
 * the era raise's abort face (the differential harness restarts the
 * script line, the era walk never resumes). */
int blcc_parse_decl(BlccParser *p, int at_file, BlccNode ***out,
                    int *n_out);

/* era starts_decl (the statement-walker's question; T5d rides it). */
int blcc_starts_decl(BlccParser *p);

/* The two expression-host folds the C face answers LITERAL-ONLY (+
 * negated literals): the differential corpus drives fold controls as
 * literals exclusively (T5b's fold-posture law, this card's pinned
 * arms ml10/bf5). Answers 1 + *out, or 0 = the era None. */
int blcc_fold_lit(BlccParser *p, const BlccNode *n, long *out);

/* T5c: shared helpers between parser.c and parser_decl.c (and the
 * harness seam in test_main.c). */
int blcc_at_attr(BlccParser *p);
int blcc_is_typename(BlccParser *p, const char *name);
int blcc_callable_known(BlccParser *p, const char *name);
void blcc_sink_add(BlccParser *p, BlccAttrSink *s, const char *nm,
                   BlccNode *arg, const char *str);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);
int blcc_scope_push(BlccParser *p);
void blcc_scope_pop(BlccParser *p);
int blcc_block_push(BlccParser *p);
void blcc_block_pop(BlccParser *p);

/* ---- T5d: the STATEMENT face (parser_core.py slice B, parser_stmt.c) ---
 * blcc_parse_function_body opens the `{`, seeds the params into the new
 * block scope, runs the W-T block loop, injects the W-N __func__ object
 * when the body names it, and CLOSES the '}'; the caller adds the
 * Compound as the FuncDecl's LAST kid (imm bit 4 marks has_body).
 * blcc_parse_block_item answers one block item (declaration face for a
 * decl, the statement dispatcher otherwise). blcc_parse_statement is the
 * era dispatcher (0 = the §8 line already emitted). blcc_parse_tu builds
 * the TranslationUnit (file asm, the W-L trailing drain, the W-U extern
 * bind). The two hook faces wire into BlccExprHooks in blcc_parser_wire:
 * the `({` group host and the §2.4e volatile-final question (the law
 * rides expr_parser.c, the qualifier view lives in parser_stmt.c).
 * blcc_ext_ref_add is the era setdefault recorder (FIRST wins). */
BlccNode *blcc_parse_function_body(BlccParser *p, BlccNode *fty,
                                   const char *fn_name);
int blcc_parse_block_item(BlccParser *p, BlccNode ***out, int *n_out);
BlccNode *blcc_parse_statement(BlccParser *p);
int blcc_parse_tu(BlccParser *p, BlccNode **out);
BlccNode *blcc_stmt_expr_host(void *ud, const Tok *open);
int blcc_vol_final_host(void *ud, const BlccNode *n);
void blcc_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                      BlccNode *ty);

#endif /* BLCC_PARSER_H */
