/*
 * c/include/blcc/parser_int.h — the parser-row's INTERNAL shared surface
 * (DESIGN-v2 §3 PARSER-SEMA row; HY2 sweep, MC 13792 phase 2 / card 13841):
 * the row's shared typedefs, macros and cross-TU declarations, one home —
 * the token.h/preprocessor.h include idiom. Public faces stay in
 * blcc/parser.h; THIS header is never installed beyond the row's TUs.
 */
#ifndef BLCC_PARSER_INT_H
#define BLCC_PARSER_INT_H

#include "blcc/parser.h"
#include "blcc/diagnostic.h"

#define NELEMS(a) ((int)(sizeof(a) / sizeof((a)[0])))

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

/* Argument/child vectors: arena copy-doubling (blcc_ast_add's growth
 * law; no free, §4.9). v[0] stable until the first grow. */
typedef struct { BlccNode **v; int n, cap; } NodeVec;

BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode *blcc_unqual(BlccNode *ty);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);

const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
const char *blcc_tokname(BlccParser *p, const Tok *t);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *mid, const char *post);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *pos);
BlccNode *blcc_unqual(BlccNode *ty);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
long blcc_type_size_of(const char *name);
int blcc_block_push(BlccParser *p);
void blcc_block_pop(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int blcc_attr_decl_law(BlccParser *p, BlccAttrSink *sink, int at_file,
                       const Tok *pos, int prev_ft);
int blcc_parse_static_assert(BlccParser *p);   /* consumes the kw itself */
int blcc_at_extension(BlccParser *p);

typedef struct BlccArr {
	BlccNode **v;
	int n, cap;
} BlccArr;

typedef struct BlccLbl {
	int kind;              /* 0 case, 1 range, 2 default */
	long lo, hi;
	Tok *tok;
} BlccLbl;

const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
int blcc_tag_packed(BlccParser *p, const char *ident);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
long blcc_calign(BlccParser *p, BlccNode *ty);
long blcc_type_size_of(const char *name);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);

/* The light-mirror face (c/src/expr_parser.c — these era homes live IN
 * the mirror file; the fold rides them, never restates them). */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *n);
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty);
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty);
int blcc_uac_name_light(const char *ln, const char *rn, const char **out);

typedef __int128_t I128;
typedef unsigned __int128 U128;

/* T11-pre83: a cast keeps a BARE expression typeof(expr) as a lazy
 * TYPE_OF node, but parse-time scopes are gone when the later fold
 * re-types the cast. Capture the light-mirror resolution on the node
 * (pointer << 1, bit 0 stays the __auto_type marker) so fold-time
 * callers see the same type without materializing the node. */
BlccNode *blcc_tyof_resolved(const BlccNode *n);
void blcc_tyof_set_resolved(BlccNode *n, BlccNode *ty);

/* ---- the era python-int value: (bits, sgn) canonical -------------------
 * sgn==1: the era value is the SIGN-EXTENDED pattern; sgn==0: the era
 * value is the raw unsigned pattern (non-negative). Every fold answer
 * lands here; printers/consumers read the same canonical. */
typedef struct { U128 b; int sgn; } Fv;

#define MASK64 (~(U128)0 >> 64)

/* _offsetof_flat: [(name, byte-offset, type)] with the anonymous nested
 * members PROMOTED and every union member at the base (FINDING c2-F1).
 * _malign_f = the packed-LOWERS law with NO member raise (the C member
 * wrappers carry no attrs — the T5c-disclosed layout-attr rail row;
 * the corpus never drives an attr-railed layout through the parse
 * fold; the rails are the DEFERRED T6c row). */
typedef struct {
	const char *nm;
	long off;
	BlccNode *ty;
} FlatItem;

typedef struct {
	FlatItem *v;
	int n, cap;
} FlatVec;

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

/* era (qual, tok) pair list. */
typedef struct { const char *q; const Tok *t; } QualPair;

typedef struct {
	int kind;          /* 0 ptr, 1 arr, 2 fn */
	Tok *pos;          /* '*' / '[' / '(' token */
	BlccNode *size;    /* arr */
	BlccNode **params; /* fn: param wrappers */
	int n_params;
	int variadic, no_proto;
} DeclOp;

typedef struct { DeclOp *a; int n, cap; } OpChain;

/* the fold scratch (the era _ff_why attr; HY2: exported off1->off2) */
extern const char *pf_ff_why;

/* the decl walk out-vector (era ONE non-reentrant face; HY2
 * the typedef TU, externed for the walk) */
extern BlccNode **pd_g_out;
extern int pd_g_out_n;
extern int pd_g_out_cap;

/* row token faces (macro text copied verbatim from parser_stmt.c/
 * parser_decl.c — the shared definitions are token-identical). */

void pd_o_add(BlccParser *p, BlccNode *n);
Tok *pd_acc_kw(BlccParser *p, const char *w);
int pd_at_kw2(BlccParser *p, const char *a, const char *b);
Tok *pd_expect_punct(BlccParser *p, const char *text);
BlccNode *pd_parse_base_type(BlccParser *p, BlccAttrSink *sink,
                                 int take_wrap);
int pd_parse_declarator(BlccParser *p, BlccNode *base, const char *ctx,
                            BlccAttrSink *sink, const char **name,
                            BlccNode **ty, int *is_fn);
BlccNode *pd_parse_initializer(BlccParser *p);
BlccNode *pd_norm_init_c(BlccParser *p, BlccNode *ty_in,
                             BlccNode *init_in, const Tok *at, int lit);
BlccNode *pd_complete_unsized(BlccParser *p, BlccNode *ty,
                                  BlccNode *init, const Tok *at);
BlccNode *pd_complete_desig_char_rows(BlccParser *p, BlccNode *ty,
                                          BlccNode *init, const Tok *at);
void pd_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                        BlccNode *ty);
int pd_fn_spine_law(BlccParser *p, const char *name, BlccNode *fty,
                        int is_static, const Tok *pos);
int pd_parse_typedef(BlccParser *p, BlccAttrSink *pre_sink);

/* cross-TU row faces ride per-file extern blocks (the row's existing
 * idiom) next to their users — see the split TUs themselves.
 */
#endif /* BLCC_PARSER_INT_H */
