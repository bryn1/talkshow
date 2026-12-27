/*
 * c/include/blcc/ast.h — the AST mirror of blcc/ast.py for the C engine
 * (DESIGN-v2 §4.2; M8 T3, MC 13792). T3 ports the CONSTRUCTORS ONLY
 * (PLAN T3 step 3: no parser, no preprocessor): the kind inventory
 * mirrors every blcc/ast.py Node subclass EXACTLY (tests leg checks
 * both directions), every node carries the era Node-base position law
 * (file:line:col pinned at construction), all storage is the caller's
 * arena (§4.1/§4.9), and the ONE walker serves the fold + codegen
 * passes (§4.2). The §4.2 prose shapes (BlccTu/BlccFuncDecl { name,
 * params, body, ... }) refine at T5 behind these generic payload slots;
 * the ellipsis in that prose is the refinement seam, stated in
 * T3-evidence.
 */
#ifndef BLCC_AST_H
#define BLCC_AST_H

#include "blcc.h"

/* One kind per blcc/ast.py Node subclass (61; declaration order).
 * blcc_ast_kind_name answers the era CLASS NAME so the mirror stays
 * mechanically checkable against the python module. */
enum BlccAstKind {
	BLCC_AST_BUILTIN_TYPE, BLCC_AST_PTR_TYPE, BLCC_AST_FUNC_TYPE,
	BLCC_AST_ARRAY_TYPE, BLCC_AST_STRUCT_TYPE, BLCC_AST_TOP_ASM,
	BLCC_AST_TRANSLATION_UNIT, BLCC_AST_STRUCT_DECL, BLCC_AST_ENUM_DECL,
	BLCC_AST_TYPEDEF_DECL, BLCC_AST_FUNC_DECL, BLCC_AST_VAR_DECL,
	BLCC_AST_INIT_LIST, BLCC_AST_DESIG, BLCC_AST_COMPOUND_LIT,
	BLCC_AST_ZERO_FILL, BLCC_AST_COMPOUND, BLCC_AST_EXPR_STMT,
	BLCC_AST_IF, BLCC_AST_WHILE, BLCC_AST_DO_WHILE, BLCC_AST_FOR,
	BLCC_AST_BREAK, BLCC_AST_CONTINUE, BLCC_AST_RETURN, BLCC_AST_SWITCH,
	BLCC_AST_QUALIFIED, BLCC_AST_GENERIC, BLCC_AST_STMT_EXPR,
	BLCC_AST_TYPE_OF, BLCC_AST_GOTO, BLCC_AST_COMPUTED_GOTO,
	BLCC_AST_LABEL, BLCC_AST_LABEL_DECL, BLCC_AST_LABEL_ADDR,
	BLCC_AST_BCP_DEFERRED, BLCC_AST_CASE, BLCC_AST_CASE_RANGE,
	BLCC_AST_DEFAULT, BLCC_AST_ASM_OPERAND, BLCC_AST_ASM_STMT,
	BLCC_AST_INT_LIT, BLCC_AST_CHAR_LIT, BLCC_AST_FLOAT_LIT,
	BLCC_AST_STR_LIT, BLCC_AST_WSTR_LIT, BLCC_AST_IDENT,
	BLCC_AST_UNARY, BLCC_AST_BINARY, BLCC_AST_ASSIGN, BLCC_AST_ASSIGN_OP,
	BLCC_AST_INCDEC, BLCC_AST_CAST, BLCC_AST_SIZEOF, BLCC_AST_ALIGNOF,
	BLCC_AST_OVERFLOW, BLCC_AST_COND, BLCC_AST_COMMA, BLCC_AST_CALL,
	BLCC_AST_SELECT, BLCC_AST_INDEX,
	BLCC_AST_N /* count sentinel, never a node kind */
};

/* Node: kind + the era Node-base location law + the child vector (the
 * grammar's edge face; T5 mints and links in era child order) + the
 * generic payload slots (name/string spelling, decoded-text face,
 * integer/char value) for the shapes that carry them.
 * T6a (card 13844): the era Node.attrs face lands — the decl node's
 * `__attribute__` list the codegen emitters consume (section placement,
 * weak/used liveness roots, aligned slot raise). The record itself is
 * the parser BlccAttr (one mechanism, defined in parser.h; the tag is
 * declared here so the leaf stays include-clean). */
struct BlccAttr;
typedef struct BlccNode {
	int kind;
	int file, line, col;
	struct BlccNode **kids;
	long n_kids, kid_cap;
	const char *text; /* name/spelling; arena; NULL when the shape has none */
	size_t len;       /* text bytes */
	const struct BlccAttr *attrs; /* era Node.attrs; arena vector */
	int n_attrs;
	__int128_t imm;   /* T3g: INT/CHAR literal values = the era value
	                   * EXACT (the §4.9-pinned i128 spelling of the era
	                   * python int; Tok.imm carries the masked-64
	                   * non-negative pattern, so a source literal mints
	                   * positive and the host-minted objsize -1
	                   * sentinel stays -1 — the T5f collision proof,
	                   * resolved). Flag/width payloads on other kinds
	                   * ride this slot as plain small ints (the long
	                   * faces read them (long); the serializer faces
	                   * keep the era _m64/split print, bytes unchanged). */
} BlccNode;

/* §4.2 constructor. The variadic face is PINNED here (refuse-don't-
 * guess): `...` is exactly (int file, int line, int col) — the era
 * Node-base triple. Arena-owned; all fields start empty. */
BlccNode *blcc_ast_new(BlccCtx *c, int kind, ...);

/* Append kid to parent (era child ORDER = append order). Grows the
 * child vector by arena copy-doubling; earlier bytes stay arena-owned
 * (bump law: never freed, never reused). */
void blcc_ast_add(BlccCtx *c, BlccNode *parent, BlccNode *kid);

/* The era class name (e.g. "TranslationUnit"); NULL outside the enum. */
const char *blcc_ast_kind_name(int kind);

/* §4.2: ONE walker serves fold + codegen. Preorder, children in append
 * order; a non-zero cb result STOPS the walk and IS the return; a full
 * walk returns 0. */
typedef int (*BlccAstCb)(BlccNode *n, void *ud);
int blcc_ast_walk(BlccNode *root, BlccAstCb cb, void *ud);

#endif /* BLCC_AST_H */
