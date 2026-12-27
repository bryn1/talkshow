/*
 * c/src/ast.c — the C AST constructors + the ONE walker (DESIGN-v2
 * §4.2; M8 T3, MC 13792). The kind inventory mirrors blcc/ast.py's
 * Node subclasses EXACTLY (tests/test_c_rewrite_lexer.py checks both
 * directions against the python module); the position triple is pinned
 * at construction (era Node base); every byte lands in the caller's
 * arena (§4.1/§4.9 — child vectors grow by copy-doubling, bump law).
 * T3 ports constructors ONLY: no parser mints these yet (T5), so the
 * per-kind field refinement behind the generic payload slots happens
 * at T5 (the §4.2 prose ellipsis). §4.9: no libc, no struct
 * assignment (field-wise init throughout), variadic via the M2 stdarg
 * builtins like the §4.1 diagnostic face.
 */
#include "blcc/ast.h"

/* extern face: blcc.h carries size_t + the arena (via the umbrella). */

static const char *const KIND_NAME[BLCC_AST_N] = {
	"BuiltinType", "PtrType", "FuncType", "ArrayType", "StructType",
	"TopAsm", "TranslationUnit", "StructDecl", "EnumDecl",
	"TypedefDecl", "FuncDecl", "VarDecl", "InitList", "Desig",
	"CompoundLit", "ZeroFill", "Compound", "ExprStmt", "If", "While",
	"DoWhile", "For", "Break", "Continue", "Return", "Switch",
	"Qualified", "Generic", "StmtExpr", "TypeOf", "Goto",
	"ComputedGoto", "Label", "LabelDecl", "LabelAddr", "BcpDeferred",
	"Case", "CaseRange", "Default", "AsmOperand", "AsmStmt", "IntLit",
	"CharLit", "FloatLit", "StrLit", "WStrLit", "Ident", "Unary",
	"Binary", "Assign", "AssignOp", "IncDec", "Cast", "Sizeof",
	"Alignof", "Overflow", "Cond", "Comma", "Call", "Select", "Index"
};

const char *blcc_ast_kind_name(int kind)
{
	if (kind < 0 || kind >= BLCC_AST_N) {
		return 0;
	}
	return KIND_NAME[kind];
}

BlccNode *blcc_ast_new(BlccCtx *c, int kind, ...)
{
	BlccNode *n;
	__builtin_va_list ap;

	n = blcc_arena_alloc(&c->arena, sizeof(BlccNode));
	if (n == 0) {
		return 0; /* the §4.1 ICE already emitted + halted */
	}
	__builtin_va_start(ap, kind);
	n->kind = kind;
	n->file = __builtin_va_arg(ap, int);
	n->line = __builtin_va_arg(ap, int);
	n->col = __builtin_va_arg(ap, int);
	__builtin_va_end(ap);
	n->kids = 0;
	n->n_kids = 0;
	n->kid_cap = 0;
	n->text = 0;
	n->len = 0;
	n->imm = 0;
	n->attrs = 0;  /* T6a (card 13844): the era Node.attrs face */
	n->n_attrs = 0;
	return n;
}

/* Append in ORDER (era child lists); grow by arena copy-doubling.
 * Pointer rows copied field-wise — the §4.9 no-struct-assignment law
 * would not bite a BlccNode* row, but the discipline is the file's. */
void blcc_ast_add(BlccCtx *c, BlccNode *parent, BlccNode *kid)
{
	if (parent->n_kids == parent->kid_cap) {
		long cap = (parent->kid_cap != 0) ? parent->kid_cap * 2 : 4;
		BlccNode **q = blcc_arena_alloc(&c->arena,
		                                (size_t)cap * sizeof(BlccNode *));
		long i = 0;

		while (i < parent->n_kids) {
			q[i] = parent->kids[i];
			i++;
		}
		parent->kids = q;
		parent->kid_cap = cap;
	}
	parent->kids[parent->n_kids] = kid;
	parent->n_kids++;
}

/* §4.2: the ONE walker — preorder, children in append order; a non-zero
 * cb result STOPS the walk and IS the return (fold/codegen passes use
 * the stop to bail on their first diagnostic). */
int blcc_ast_walk(BlccNode *root, BlccAstCb cb, void *ud)
{
	long i;
	int r = cb(root, ud);

	if (r != 0) {
		return r;
	}
	i = 0;
	while (i < root->n_kids) {
		r = blcc_ast_walk(root->kids[i], cb, ud);
		if (r != 0) {
			return r;
		}
		i++;
	}
	return 0;
}
