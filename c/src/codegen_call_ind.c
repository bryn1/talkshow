/*
 * c/src/codegen_call_ind.c — indirect-call type resolution
 * (era _ex_call_ind type doors, expr_emitter.py 1235-1330):
 * unwrap_func / expr_type_node / cg_func_type_of, split from
 * codegen_call.c at the T11-pre21 hygiene split (that file's
 * one staging block + dispatch stay together; this resolver is
 * the second concern). §4.9: no libc includes.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* Resolve the lazy TYPE_OF / QUALIFIED spine of an AST type node to its
 * concrete shape (era _untype). The cast face keeps expression typeof
 * nodes (T11-pre83), so the callable doors must materialize them here. */
static BlccNode *ast_untype(BlccCodegen *g, BlccNode *ty)
{
	int guard = 0;

	while (ty != 0 && guard++ < 16) {
		if (ty->kind == BLCC_AST_QUALIFIED) {
			ty = ty->kids[0];
			continue;
		}
		if (ty->kind == BLCC_AST_TYPE_OF) {
			BlccNode *m = blcc_expr_type_light(g->fp, ty);

			if (m == 0 || m == ty) {
				return 0;
			}
			ty = m;
			continue;
		}
		break;
	}
	return ty;
}

/* Unwrap QUALIFIED; if PTR, unwrap its pointee too. Answers FUNC_TYPE. */
static BlccNode *unwrap_func(BlccCodegen *g, BlccNode *ty)
{
	ty = ast_untype(g, ty);
	if (ty != 0 && ty->kind == BLCC_AST_PTR_TYPE) {
		ty = ast_untype(g, ty->kids[0]);
	}
	return ty != 0 && ty->kind == BLCC_AST_FUNC_TYPE ? ty : 0;
}

/* A FUNC_DECL (sig table) is not a type node: ret in kids[0],
 * params in kids[1..], body as the last kid when imm bit4
 * (has_body) is set; variadic rides imm bit1. Synthesize the
 * FUNC_TYPE shape the callable doors expect (ret, params;
 * imm bit0 = variadic), sharing the decl's kid nodes. */
static BlccNode *func_type_from_decl(BlccCodegen *g, BlccNode *fd)
{
	BlccNode *ft;
	long last, i;

	ft = blcc_ast_new(g->c, BLCC_AST_FUNC_TYPE, fd->file, fd->line,
	    fd->col);
	if (ft == 0) {
		return 0;
	}
	last = (fd->imm & (1L << 4)) ? fd->n_kids - 1 : fd->n_kids;
	for (i = 0; i < last; i++) {
		blcc_ast_add(g->c, ft, fd->kids[i]);
	}
	ft->imm = (fd->imm >> 1) & 1;
	return ft;
}

/* The AST type node of an expression, for the callable doors the
 * BlccTy view cannot carry (FUNC params ride the AST node only). */
BlccNode *cg_expr_type_node(BlccCodegen *g, BlccNode *n)
{
	int gi;

	switch (n->kind) {
	case BLCC_AST_CAST:
		return n->n_kids > 0 ? n->kids[0] : 0;
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);
		const BlccStatic *st;

		if (l != 0 && l->aty != 0) {
			return (BlccNode *)l->aty;
		}
		/* function-scope static (era fn.statics): the RAW AST
		 * type node rides the static bind (e.g. a local static
		 * array of function pointers). */
		st = cg_static_find(g, n->text);
		if (st != 0 && st->aty != 0) {
			return (BlccNode *)st->aty;
		}
		gi = df_gl_find(g, n->text);
		if (gi >= 0 && g->gl_node[gi]->n_kids > 0) {
			return g->gl_node[gi]->kids[0];
		}
		/* extern function decl: not in the data-layer globals;
		 * its FUNC_DECL rides the sig table. Without this,
		 * `&f` / `(&f)(...)` and stmt-expr callees ending in
		 * `&<func>` resolve to no type and ICE. */
		{
			BlccNode *fd = cg_sig_get(g, n->text);

			if (fd != 0 && fd->kind == BLCC_AST_FUNC_DECL) {
				return func_type_from_decl(g, fd);
			}
		}
		return 0;
	}
	case BLCC_AST_UNARY: {
		BlccNode *in;

		if (strcmp(n->text, "*") == 0 && n->n_kids > 0) {
			in = cg_expr_type_node(g, n->kids[0]);
			while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
				in = in->kids[0];
			}
			if (in != 0 && in->kind == BLCC_AST_FUNC_TYPE) {
				/* `*f` for a function designator f: the
				 * operand already types as the FuncType
				 * (e.g. `*(&f)`). */
				return in;
			}
			return in != 0 && in->kind == BLCC_AST_PTR_TYPE
			    ? in->kids[0] : 0;
		}
		return n->n_kids > 0 ? cg_expr_type_node(g, n->kids[0]) : 0;
	}
	case BLCC_AST_INDEX: {
		BlccNode *in;

		if (n->n_kids == 0) {
			return 0;
		}
		in = cg_expr_type_node(g, n->kids[0]);
		while (in != 0 && in->kind == BLCC_AST_QUALIFIED) {
			in = in->kids[0];
		}
		if (in != 0 && in->kind == BLCC_AST_ARRAY_TYPE) {
			return in->kids[0];
		}
		if (in != 0 && in->kind == BLCC_AST_PTR_TYPE) {
			return in->kids[0];
		}
		return 0;
	}
	case BLCC_AST_SELECT: {
		const BlccTy *bt = cg_expr_ty(g, n->kids[0]);
		BlccSD *sd;
		int i;

		while (bt != 0 && (bt->kind == BLCC_TY_QUAL
		    || bt->kind == BLCC_TY_PTR)) {
			bt = bt->inner;
		}
		if (bt == 0 || bt->kind != BLCC_TY_STRUCT) {
			return 0;
		}
		sd = cg_sd_find(g, bt->tag);
		if (sd == 0 || sd->node == 0) {
			return 0;
		}
		/* era _ty Select (expr_stmtexpr_ty.c cg_sd_member):
		 * an unnamed member is transparent — recurse into
		 * its synthetic-tag registration. */
		for (i = 0; i < sd->n; i++) {
			if (sd->ms[i].name != 0) {
				if (strcmp(sd->ms[i].name, n->text) == 0) {
					return sd->node->kids[i]->kids[0];
				}
			} else if (sd->ms[i].ty != 0
			    && sd->ms[i].ty->kind == BLCC_TY_STRUCT
			    && sd->ms[i].ty->tag != 0) {
				BlccSD *sub = cg_sd_find(g,
				    sd->ms[i].ty->tag);
				int j;

				if (sub == 0 || sub->node == 0) {
					continue;
				}
				for (j = 0; j < sub->n; j++) {
					if (sub->ms[j].name != 0
					    && strcmp(sub->ms[j].name,
					        n->text) == 0) {
						return sub->node->kids[j]
						    ->kids[0];
					}
				}
			}
		}
		return 0;
	}
	case BLCC_AST_STMT_EXPR:
		/* §2.4(c) (era _ty_stmtexpr): the type of `({…; e;})` is the
		 * type of the final expression, carried as the last kid. */
		return n->n_kids > 0
		    ? cg_expr_type_node(g, n->kids[n->n_kids - 1]) : 0;
	case BLCC_AST_COND:
		return n->n_kids >= 2 ? cg_expr_type_node(g, n->kids[1]) : 0;
	case BLCC_AST_COMMA:
		return n->n_kids > 1 ? cg_expr_type_node(g, n->kids[1]) : 0;
	case BLCC_AST_TYPE_OF:
		/* T11-pre83: a cast type keeps its expression typeof node
		 * (the golden oracle's lazy TypeOf); resolve it here for the
		 * callable doors, mirroring the era _ty(TypeOf). */
		if (n->n_kids > 0) {
			BlccNode *t = cg_expr_type_node(g, n->kids[0]);

			if (t != 0) {
				return t;
			}
		}
		return blcc_expr_type_light(g->fp, n);
	case BLCC_AST_GENERIC:
		return blcc_expr_type_light(g->fp, n);
	default:
		return 0;
	}
}

BlccNode *cg_func_type_of(BlccCodegen *g, BlccNode *n)
{
	BlccNode *ty = cg_expr_type_node(g, n);

	return ty != 0 ? unwrap_func(g, ty) : 0;
}

