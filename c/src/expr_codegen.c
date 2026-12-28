/*
 * c/src/expr_codegen.c — the expression emitter (MC 13792 phase 2 /
 * T7a): era expr_emitter.py's value dispatch — literals, ident, unary,
 * cast, binary (usual arithmetic conversions, signed/unsigned
 * compare/division laws, shifts, pointer +/-), short-circuit,
 * conditional, comma, sizeof/alignof — over the T6b value/call faces.
 * The lvalue tail (assign/assignop/incdec/index/select) is
 * expr_emit_tail.c. DEFERRED LOUD (cg_ice, never silent): i128,
 * float/double arithmetic, bitfields, globals, aggregates,
 * overflow builtins, string literals, compound literals, stmt-expr.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
#include "blcc/parser_int.h"

extern int strcmp(const char *a, const char *b);

/* ---- type view (era _ty on the driven subset) --------------------- */

static const BlccTy *mkb(BlccCodegen *g, const char *name, BlccNode *at)
{
	int bid = blcc_ty_builtin_id(name);

	return bid >= 0 ? blcc_ty_builtin(g->c, bid, g->path, at->line,
	    at->col) : 0;
}

static int is_uns(const BlccTy *ty)
{
	return ty != 0 && blcc_ty_is_unsigned(ty);
}

static int is_i128t(const BlccTy *ty)
{
	return ty != 0 && blcc_ty_is_i128(ty);
}

/* era _promote: narrow integer types -> int. */
static const BlccTy *promote(BlccCodegen *g, const BlccTy *ty, BlccNode *at)
{
	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_TY_BUILTIN
	    && (ty->bid == BLCC_B_CHAR || ty->bid == BLCC_B_SIGNED_CHAR
	        || ty->bid == BLCC_B_UNSIGNED_CHAR || ty->bid == BLCC_B_SHORT
	        || ty->bid == BLCC_B_UNSIGNED_SHORT || ty->bid == BLCC_B_BOOL)) {
		return mkb(g, "int", at);
	}
	return ty;
}

/* era _uac over promoted types. */
static const BlccTy *uac(BlccCodegen *g, const BlccTy *lt, const BlccTy *rt,
    BlccNode *at)
{
	const BlccTy *a;

	if (lt == 0 || rt == 0) {
		return 0;
	}
	a = promote(g, cg_decay(g, lt), at);
	const BlccTy *b = promote(g, cg_decay(g, rt), at);
	int ua, ub, ra, rb;

	if (a->kind != BLCC_TY_BUILTIN || b->kind != BLCC_TY_BUILTIN
	    || is_i128t(a) || is_i128t(b) || cg_ty_is_fp(a) || cg_ty_is_fp(b)) {
		return 0;
	}
	if (a->bid == b->bid) {
		return a;
	}
	ua = is_uns(a);
	ub = is_uns(b);
	ra = blcc_ty_rank(a);
	rb = blcc_ty_rank(b);
	if (ua == ub) {
		return ra >= rb ? a : b;
	}
	if (ua) {
		return rb >= ra ? a : b; /* unsigned rank >= signed: unsigned */
	}
	return ra >= rb ? b : a;
}

/* era _common_ty: 0 for pointer ops (no scalar wrap). */
const BlccTy *common_ty(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *lt = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	const BlccTy *rt = cg_decay(g, cg_expr_ty(g, n->kids[1]));

	if (lt == 0 || rt == 0) {
		return 0;
	}
	if (lt->kind == BLCC_TY_PTR || rt->kind == BLCC_TY_PTR) {
		return 0;
	}
	return uac(g, lt, rt, n);
}

static const BlccTy *member_ty(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *bt = cg_decay(g, cg_expr_ty(g, n->kids[0]));

	BlccTyLayout out;

	if (bt == 0) {
		return 0;
	}
	if (n->imm != 0) {
		if (bt->kind != BLCC_TY_PTR) {
			return 0;
		}
		bt = cg_decay(g, bt->inner);
	}
	while (bt->kind == BLCC_TY_QUAL) {
		bt = bt->inner; /* era W-X: the door unwraps */
	}
	if (bt->kind != BLCC_TY_STRUCT) {
		return 0;
	}
	if (blcc_ty_layout(&g->tm, bt, 0, &out) != 0) {
		return 0;
	}
	{
		BlccSD *sd = cg_sd_find(g, bt->tag);
		int i;

		if (sd != 0) {
			for (i = 0; i < sd->n; i++) {
				if (sd->ms[i].name != 0
				    && strcmp(sd->ms[i].name, n->text) == 0) {
					return sd->ms[i].ty;
				}
			}
		}
	}
	return 0;
}

const BlccTy *cg_expr_ty(BlccCodegen *g, BlccNode *n)
{
	int known;

	switch (n->kind) {
	case BLCC_AST_INT_LIT:
	case BLCC_AST_CHAR_LIT:
		return mkb(g, "int", n);
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);
		int gi;

		if (l != 0) {
			return l->ty;
		}
		/* T11-pre: a file-scope object types through the
		 * data-layer registry. */
		gi = df_gl_find(g, n->text);
		if (gi >= 0 && g->gl_node[gi]->n_kids > 0) {
			return cg_conv_ty(g, g->gl_node[gi]->kids[0]);
		}
		/* T11-pre: a function designator types as its
		 * pointer-to-function view. */
		{
			BlccNode *fd = cg_sig_get(g, n->text);

			if (fd != 0 && fd->n_kids > 0) {
				const BlccTy *ft = cg_conv_ty(g, fd->kids[0]);

				return ft != 0
				    ? blcc_ty_ptr(g->c, ft, g->path,
				        n->line, n->col) : 0;
			}
		}
		return 0;
	}
	case BLCC_AST_CAST:
		return n->n_kids > 0 ? cg_conv_ty(g, n->kids[0]) : 0;
	case BLCC_AST_UNARY:
		if (strcmp(n->text, "!") == 0) {
			return mkb(g, "int", n);
		}
		if (strcmp(n->text, "&") == 0) {
			const BlccTy *o = cg_expr_ty(g, n->kids[0]);

			return o != 0 ? blcc_ty_ptr(g->c, o, g->path,
			    n->line, n->col) : 0;
		}
		if (strcmp(n->text, "*") == 0) {
			const BlccTy *o = cg_expr_ty(g, n->kids[0]);

			/* T11-pre: untypeable operand answers 0 (era None
			 * direction), never a NULL decay deref. */
			if (o == 0) {
				return 0;
			}
			o = cg_decay(g, o);
			while (o->kind == BLCC_TY_QUAL) {
				o = o->inner;
			}
			if (o->kind != BLCC_TY_PTR) {
				return 0;
			}
			o = o->inner;
			while (o->kind == BLCC_TY_QUAL) {
				o = o->inner;
			}
			return o;
		}
		return n->n_kids > 0 ? cg_expr_ty(g, n->kids[0]) : 0;
	case BLCC_AST_BINARY: {
		const BlccTy *lt = cg_expr_ty(g, n->kids[0]);
		const BlccTy *ct;

		if (strcmp(n->text, "&&") == 0 || strcmp(n->text, "||") == 0
		    || strcmp(n->text, "==") == 0 || strcmp(n->text, "!=") == 0
		    || strcmp(n->text, "<") == 0 || strcmp(n->text, "<=") == 0
		    || strcmp(n->text, ">") == 0 || strcmp(n->text, ">=") == 0) {
			return mkb(g, "int", n);
		}
		if (strcmp(n->text, "<<") == 0 || strcmp(n->text, ">>") == 0) {
			return promote(g, cg_decay(g, lt), n);
		}
		ct = common_ty(g, n);
		if (ct != 0) {
			return ct;
		}
		return lt; /* pointer +/- : the pointer side */
	}
	case BLCC_AST_COMMA:
		return n->n_kids > 1 ? cg_expr_ty(g, n->kids[1]) : 0;
	case BLCC_AST_COND:
		if (n->n_kids < 3) {
			return 0;
		}
		return uac(g, cg_expr_ty(g, n->kids[1]),
		    cg_expr_ty(g, n->kids[2]), n);
	case BLCC_AST_ASSIGN:
	case BLCC_AST_ASSIGN_OP:
		return n->n_kids > 0 ? cg_expr_ty(g, n->kids[0]) : 0;
	case BLCC_AST_INCDEC:
		return n->n_kids > 0 ? cg_expr_ty(g, n->kids[0]) : 0;
	case BLCC_AST_INDEX: {
		const BlccTy *raw = cg_expr_ty(g, n->kids[0]);
		const BlccTy *bt = raw != 0 ? cg_decay(g, raw) : 0;
		const BlccTy *in;

		if (bt == 0 || bt->kind != BLCC_TY_PTR) {
			return 0;
		}
		in = bt->inner;
		return in->kind == BLCC_TY_ARRAY ? in->inner : in;
	}
	case BLCC_AST_SELECT:
		return member_ty(g, n);
	case BLCC_AST_CALL:
		known = 0;
		(void)cg_scalar_ty(g, n, &known);
		return cg_scalar_ty(g, n, &known);
	case BLCC_AST_SIZEOF:
	case BLCC_AST_ALIGNOF:
		return mkb(g, "unsigned long", n);
	case BLCC_AST_STR_LIT: {
		const BlccTy *ch = mkb(g, "char", n);

		return ch != 0 ? blcc_ty_ptr(g->c, ch, g->path, n->line,
		    n->col) : 0;
	}
	case BLCC_AST_WSTR_LIT: {
		const BlccTy *sh = mkb(g, "short", n);

		return sh != 0 ? blcc_ty_ptr(g->c, sh, g->path, n->line,
		    n->col) : 0;
	}
	case BLCC_AST_STMT_EXPR:
		return (n->imm & 1) && n->n_kids > 0
		    ? cg_expr_ty(g, n->kids[n->n_kids - 1]) : 0;
	case BLCC_AST_TYPE_OF:
		return n->n_kids > 0 ? cg_expr_ty(g, n->kids[0]) : 0;
	default:
		return 0;
	}
}

/* ---- store (era _store, scalar face) ------------------------------ */

static const char *reg_of(int sz, const char *src)
{
	if (sz == 1) {
		return strcmp(src, "c") == 0 ? "%cl" : "%al";
	}
	if (sz == 2) {
		return strcmp(src, "c") == 0 ? "%cx" : "%ax";
	}
	if (sz == 4) {
		return strcmp(src, "c") == 0 ? "%ecx" : "%eax";
	}
	return strcmp(src, "c") == 0 ? "%rcx" : "%rax";
}

void cg_expr_store(BlccCodegen *g, const BlccTy *ty, const char *mem,
    const char *src, BlccNode *at)
{
	const BlccTy *d = cg_decay(g, ty);
	long sz;

	if (is_i128t(d)) {
		cg_ice(g, "store i128 (T7a deferred)");
		return;
	}
	if (d->kind == BLCC_TY_STRUCT) {
		cg_ice(g, "store struct (T7a deferred)");
		return;
	}
	sz = cg_size(g, d, at);
	if (sz < 0 || (sz != 1 && sz != 2 && sz != 4 && sz != 8)) {
		return; /* cg_size already failed, or a 0-byte object */
	}
	if (d->kind == BLCC_TY_BUILTIN && d->bid == BLCC_B_BOOL) {
		cg_e(g, cg_fmt(g->c, "testq %s, %s", reg_of(8, src),
		    reg_of(8, src)));
		cg_e(g, cg_fmt(g->c, "setne %s", reg_of(1, src)));
	}
	cg_e(g, cg_fmt(g->c, "%s %s, %s",
	    sz == 1 ? "movb" : sz == 2 ? "movw" : sz == 4 ? "movl" : "movq",
	    reg_of(sz, src), mem));
}

/* ---- dispatch (era _emit_expr) ------------------------------------ */

void cg_expr(BlccCodegen *g, BlccNode *n)
{
	if (g->fail) {
		return;
	}
	switch (n->kind) {
	case BLCC_AST_INT_LIT:
	case BLCC_AST_CHAR_LIT:
		cg_imm(g, (long)n->imm);
		return;
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);
		int gi;

		if (l != 0) {
			if (l->ty->kind == BLCC_TY_ARRAY
			    && l->ty->arrkind == BLCC_ARR_OK) {
				cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax",
				    l->off));
				return;
			}
			cg_load(g, l->ty, cg_fmt(g->c, "%ld(%%rbp)",
			    l->off), n);
			return;
		}
		/* T11-pre: a file-scope object loads rip-relative. */
		gi = df_gl_find(g, n->text);
		if (gi >= 0 && g->gl_node[gi]->n_kids > 0) {
			const BlccTy *ty = cg_conv_ty(g,
			    g->gl_node[gi]->kids[0]);

			if (ty->kind == BLCC_TY_ARRAY
			    && ty->arrkind == BLCC_ARR_OK) {
				cg_e(g, cg_fmt(g->c, "leaq %s(%%rip), %%rax",
				    n->text));
				return;
			}
			cg_load(g, ty, cg_fmt(g->c, "%s(%%rip)", n->text),
			    n);
			return;
		}
		/* T11-pre: a function designator loads its address. */
		if (cg_sig_get(g, n->text) != 0) {
			cg_e(g, cg_fmt(g->c, "leaq %s(%%rip), %%rax",
			    n->text));
			return;
		}
		/* T11-pre: an enum constant folds to its value. */
		{
			BlccSym *sym = blcc_lookup(g->fp, n->text);

			if (sym != 0 && sym->kind == BLCC_SYM_ENUM) {
				cg_imm(g, sym->val);
				return;
			}
		}
		cg_ice(g, "ident global (T7a deferred)");
		return;
	}
	case BLCC_AST_CALL:
		cg_call(g, n);
		return;
	case BLCC_AST_UNARY: {
		const BlccTy *ty;

		if (strcmp(n->text, "&") == 0) {
			cg_ex_addr(g, n->kids[0]);
			return;
		}
		if (strcmp(n->text, "*") == 0) {
			ty = cg_expr_ty(g, n);
			if (ty == 0 || ty->kind == BLCC_TY_ARRAY) {
				cg_expr(g, n->kids[0]); /* array decay */
				return;
			}
			cg_expr(g, n->kids[0]);
			cg_load(g, ty, "(%rax)", n);
			return;
		}
		if (strcmp(n->text, "-") == 0) {
			if (is_i128t(cg_decay(g, cg_expr_ty(g, n->kids[0])))) {
				cg_ice(g, "unary i128 (T7a deferred)");
				return;
			}
			cg_expr(g, n->kids[0]);
			cg_e(g, "negq %rax");
			cg_conv(g, cg_expr_ty(g, n), n);
			return;
		}
		if (strcmp(n->text, "+") == 0) {
			cg_expr(g, n->kids[0]);
			return;
		}
		if (strcmp(n->text, "~") == 0) {
			cg_expr(g, n->kids[0]);
			cg_e(g, "notq %rax");
			return;
		}
		if (strcmp(n->text, "!") == 0) {
			cg_expr(g, n->kids[0]);
			cg_truth(g, n->kids[0]);
			cg_e(g, "sete %al");
			cg_e(g, "movzbq %al, %rax");
			return;
		}
		cg_ice(g, "unary op");
		return;
	}
	case BLCC_AST_CAST: {
		const BlccTy *ty = n->n_kids > 0 ? cg_conv_ty(g, n->kids[0])
		    : 0;

		if (ty == 0 || is_i128t(cg_decay(g, ty))
		    || is_i128t(cg_decay(g, cg_expr_ty(g, n->kids[1])))) {
			cg_ice(g, "cast i128 (T7a deferred)");
			return;
		}
		cg_expr(g, n->kids[1]);
		if (ty->kind == BLCC_TY_BUILTIN) {
			cg_conv(g, ty, n);
		}
		return;
	}
	case BLCC_AST_BINARY:
		ex_binary(g, n);
		return;
	case BLCC_AST_COND:
		ex_cond(g, n);
		return;
	case BLCC_AST_COMMA:
		cg_expr(g, n->kids[0]);
		cg_expr(g, n->kids[1]);
		return;
	case BLCC_AST_SIZEOF:
		if (n->n_kids > 0
		    && (n->kids[0]->kind == BLCC_AST_BUILTIN_TYPE
		        || n->kids[0]->kind == BLCC_AST_PTR_TYPE
		        || n->kids[0]->kind == BLCC_AST_ARRAY_TYPE
		        || n->kids[0]->kind == BLCC_AST_STRUCT_TYPE
		        || n->kids[0]->kind == BLCC_AST_FUNC_TYPE
		        || n->kids[0]->kind == BLCC_AST_QUALIFIED)) {
			const BlccTy *ty = cg_conv_ty(g, n->kids[0]);

			if (ty != 0) {
				cg_imm(g, cg_size(g, ty, n));
			}
			return;
		}
		if (n->n_kids > 0) {
			cg_imm(g, cg_size(g, cg_expr_ty(g, n->kids[0]), n));
		}
		return;
	case BLCC_AST_ALIGNOF:
		if (n->n_kids > 0) {
			cg_imm(g, blcc_ty_align(&g->tm,
			    n->kids[0]->kind == BLCC_AST_BUILTIN_TYPE
			        || n->kids[0]->kind == BLCC_AST_PTR_TYPE
			        || n->kids[0]->kind == BLCC_AST_ARRAY_TYPE
			        || n->kids[0]->kind == BLCC_AST_STRUCT_TYPE
			        || n->kids[0]->kind == BLCC_AST_QUALIFIED
			        ? cg_conv_ty(g, n->kids[0])
			        : cg_expr_ty(g, n->kids[0]), 0));
		}
		return;
	case BLCC_AST_ASSIGN:
	case BLCC_AST_ASSIGN_OP:
	case BLCC_AST_INCDEC:
	case BLCC_AST_INDEX:
	case BLCC_AST_SELECT:
		cg_expr_tail(g, n);
		return;
	case BLCC_AST_STR_LIT:
		cg_e(g, cg_fmt(g->c, "leaq %s(%%rip), %%rax",
		    cg_str_label(g, n->text, n->len)));
		return;
	case BLCC_AST_STMT_EXPR: {
		int i;
		int last = (n->imm & 1) ? n->n_kids - 1 : n->n_kids;

		for (i = 0; i < last; i++) {
			cg_stmt(g, n->kids[i]);
		}
		if (n->imm & 1) {
			cg_expr(g, n->kids[n->n_kids - 1]);
		}
		return;
	}
	default:
		cg_ice(g, "expression kind (T7a deferred)");
		return;
	}
}
