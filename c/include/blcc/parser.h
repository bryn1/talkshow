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
	BlccNode *(*parse_type_cast)(void *ud);   /* cast face: keeps expr typeof */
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
	/* T11-pre29: set only while __auto_type infers its initializer —
	 * the light mirror answers sizeof/alignof (the LP64 size type)
	 * then, and only then; fold callers keep the §2.12 None. */
	int light_sizeof;
	/* T11-pre83: set only while a CAST's type is parsed — an expression
	 * typeof(expr) keeps its TYPE_OF node (golden asm oracle: the
	 * cast-site wrap keys on the spelled type, not the resolved one). */
	int keep_typeof;
	/* T11-pre37: blcc_expr_type_light memo (node pointer -> type).
	 * lt_epoch bumps on every symbol/tag/scope change, so a cached
	 * answer is never served across a scope-table mutation. */
	struct BlccTyCache { const void *key; void *val; int epoch; int ls;
	    int used; } *lt_cache;
	long lt_cap;
	int lt_epoch;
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

/* ---- T5e: the FOLD face (parse_fold.py + memfold.py, c/src/parse_fold.c)
 * blcc_fold_truthy is the era fold_truthy: the full constant kernel
 * (arith/cast-wrap/cond/sizeof/compat/bswap/bit-builtins with the M6l
 * {DOOR-11} width/signedness law). Values ride __int128_t internally
 * (the fold WRAPS at the measured width, never relies on signed
 * overflow); blcc_fold_truthy answers the 64-bit consumer face (the
 * era python int truncated into long exactly as the T5d consumer slots
 * already store), blcc_fold_truthy128 the FULL value (the differential
 * print face; era prints the python int verbatim). blcc_fold_lit is
 * RETIRED — every parse-side site (case labels, array sizes, static
 * asserts, aligned args) rides the era's ONE fold home. */
typedef __int128_t BlccI128;

int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
int blcc_fold_truthy128(BlccParser *p, const BlccNode *n,
                        __uint128_t *bits, int *sgn);

/* The FULL fold-driven light type mirror (era parser_core.expr_type,
 * 1164-1525) — c/src/expr_parser.c. 0 = "no view" (the §2.12 safe
 * direction, never a guessed type). TypeOf/auto arms are DEAD on the C
 * side (§4.9 do-not-use, disclosed). */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *n);
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty);

/* One-law fold homes (the era twins _promote_light/_uac_name_light/
 * TypeMap._wrapw): promote mints arena nodes; uac answers 1 + *name for
 * an integer rank pair, 0 = not nameable. blcc_wrapw is THE wrap law —
 * parser_stmt.c's narrow to_control twin ROUTES through it. */
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty);
int blcc_uac_name_light(const char *ln, const char *rn, const char **out);
int blcc_type_rank(const char *nm);
int blcc_is_unsigned_name(const char *nm);
BlccI128 blcc_wrapw(BlccI128 v, int wbits, int sgn);

/* compat_law.py ONE law text, parser-host face (§2.12/§2.6d). The
 * ArrayType arm's size fold rides the literal door: the era PARSE host
 * has no _fold_ice (a sized-array compat is an era CRASH — the corpus
 * never drives it; disclosed). */
int blcc_ty_eq_strict(BlccParser *p, BlccNode *a, BlccNode *b);
int blcc_types_compat(BlccParser *p, BlccNode *a, BlccNode *b);
int blcc_generic_dup_light(BlccParser *p, const BlccNode *gen);
BlccNode *blcc_lvalue_convert_light(BlccParser *p, BlccNode *ty);
BlccNode *blcc_generic_match_light(BlccParser *p, const BlccNode *gen,
                                   BlccNode *cty);

/* The §2.13/§1-row-19 fold resolvers (era resolve_offsetof +
 * _offsetof_flat + resolve_objsize): the hook hosts wired in
 * blcc_parser_wire (the T5b door faces stay, the §2.13 "unavailable"
 * and -1 arms retire). */
BlccNode *blcc_resolve_offsetof(void *ud, BlccNode *ty,
                                const BlccOffItem *items, int n_items,
                                const Tok *at);
long blcc_resolve_objsize(void *ud, BlccNode *e);

/* memfold.py: THE fold law (visibility, size classes, chunk
 * decomposition, expansion TEXT). The REAL frame/temp/label host is
 * T6a's emitter; the harness drives the law through this stub-host
 * shape, so the pure law AND the expansion text land HERE. door = the
 * host's _fold_const door (literal-only in the harness; answers ok=0
 * where the era door raises). Returns 1 = folded (lines appended),
 * 0 = the CALL path, -1 = the §8 line already emitted. */
typedef struct BlccMemHost {
	BlccCtx *c;
	BlccParser *p;             /* arena + message composer face */
	const char *path;
	char **lines;
	int n_lines, cap_lines;
	int temp_top;
	int label_n;
	int err;                 /* §8 fired: rc -1 */
	const char *err_msg, *err_found;
	int err_line, err_col;
} BlccMemHost;

typedef long (*BlccMemDoor)(void *ud, const BlccNode *n, int *ok);

int blcc_mem_visible(const char *name, int defined);
int blcc_mem_fold(BlccMemHost *h, void *door_ud, BlccMemDoor door,
                  const BlccNode *call);

#endif /* BLCC_PARSER_H */
