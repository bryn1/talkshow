/*
 * reason: the era fold_const mirror is one arm-table; splitting
 * c/src/data_const.c — the data-home constant engine (era data.py
 * _const + _fold_addr_member + the member rails, T6c card 13863).
 * Answers int | ("lab", label) for a file-scope initializer; every
 * attempt that fails sets a PENDING error (silent) so the era
 * try/except doors (Cast/fold-ice/&*) can swallow it — only the
 * boundary that does not catch (data_bytes.c / data.c) flushes the
 * §8 line. CENSUS: .tmp/T6c-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/parser_int.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern size_t strlen(const char *s);

/* ---- the pending-error carrier (era DiagError the doors CATCH) ------ */
void df_err_set(BlccCodegen *g, BlccNode *at, const char *msg,
                const char *found)
{
	if (!g->d_err) {
		g->d_err = 1;
		g->d_at = at;
		g->d_msg = msg;
		g->d_found = found;
	}
}

void df_err_clear(BlccCodegen *g)
{
	g->d_err = 0;
}

int df_err_flush(BlccCodegen *g)
{
	if (!g->d_err) {
		return 0;
	}
	g->d_err = 0;
	cg_err(g, g->d_at, "sema", g->d_found, g->d_msg);
	return 1;
}

/* ---- the fold door (era _fold_ice: the kernel with an EMPTY
 * const-prop map and the enum scope seeded at _collect) ---------------- */
int df_fold_ice(BlccCodegen *g, BlccNode *n, long *out)
{
	return blcc_fold_truthy(g->fp, n, out);
}

/* era _untype: the Qualified chains are transparent to the shape test. */
const BlccTy *df_untype(const BlccTy *ty)
{
	while (ty != 0 && ty->kind == BLCC_TY_QUAL) {
		ty = ty->inner;
	}
	return ty;
}

/* ---- the engine (era _const, ctx "global") ---------------------------- */
int df_const(BlccCodegen *g, BlccNode *n, DfVal *out)
{
	BlccCtx *c = g->c;
	long fv;

	if (n->kind == BLCC_AST_INT_LIT) {
		out->is_lab = 0;
		out->v = (long)n->imm;
		return 1;
	}
	if (n->kind == BLCC_AST_CHAR_LIT) {
		long v = (long)n->imm;

		out->is_lab = 0;
		out->v = v > 127 ? v - 256 : v;
		return 1;
	}
	if (n->kind == BLCC_AST_IDENT) {
		BlccSym *sym = blcc_lookup(g->fp, n->text);

		if (sym != 0 && sym->kind == BLCC_SYM_ENUM) {
			out->is_lab = 0;
			out->v = (long)sym->val;
			return 1;
		}
		{
			const char *sym;
			BlccNode *root;

			if (df_root(g, n->text, &sym, &root)) {
				const BlccTy *ty = cg_conv_ty(g, root->kids[0]);

				if (df_untype(ty) != 0
				    && df_untype(ty)->kind == BLCC_TY_ARRAY) {
					out->is_lab = 1;   /* the T+10b decay door */
					out->lab = sym;
					out->ty = ty;
					return 1;
				}
			}
		}
		if (cg_sig_get(g, n->text) != 0) {
			out->is_lab = 1;
			out->lab = n->text;
			out->ty = 0;               /* a function scales by 1 */
			return 1;
		}
	}
	if (n->kind == BLCC_AST_UNARY && n->text != 0
	    && n->text[0] == '-' && n->text[1] == '\0') {
		DfVal iv;

		if (df_const(g, n->kids[0], &iv) && !iv.is_lab) {
			out->is_lab = 0;
			out->v = -iv.v;
			return 1;
		}
		if (!g->d_err) {
			/* era: the operand answered a label — the arm does not
			 * fire; the walk continues (no pending error to keep). */
		}
	}
	if (n->kind == BLCC_AST_UNARY && n->text != 0
	    && n->text[0] == '&' && n->text[1] == '\0') {
		BlccNode *op = n->kids[0];

		if (op->kind == BLCC_AST_COMPOUND_LIT) {
			out->is_lab = 1;
			out->lab = df_anon(g, op);
			out->ty = 0;
			return g->fail ? 0 : 1;
		}
		if (op->kind == BLCC_AST_UNARY && op->text != 0
		    && op->text[0] == '*' && op->text[1] == '\0') {
			/* &* closure: era returns _const(operand.operand) when it
			 * answers (the double is consumed, not re-walked). */
			DfVal iv;

			if (df_const(g, op->kids[0], &iv)) {
				*out = iv;
				return 1;
			}
			df_err_clear(g);
		}
		if (op->kind == BLCC_AST_IDENT) {
			const char *sym;
			BlccNode *root;

			if (df_root(g, op->text, &sym, &root)) {
				const BlccTy *ot = cg_conv_ty(g, root->kids[0]);

				if (g->fail) {
					return 0;
				}
				out->is_lab = 1;
				out->lab = sym;
				out->ty = ot;
				return 1;
			}
		}
		{
			const char *lab;
			long off;
			const BlccTy *ty;

			if (df_fold_addr(g, op, &lab, &off, &ty)) {
				out->is_lab = 1;
				out->ty = ty;
				out->lab = off == 0 ? lab : cg_fmt(c, "%s+%ld", lab, off);
				return 1;
			}
		}
		if (op->kind == BLCC_AST_IDENT && cg_sig_get(g, op->text) != 0) {
			out->is_lab = 1;
			out->lab = op->text;
			out->ty = 0;
			return 1;
		}
	}
	if (n->kind == BLCC_AST_CAST) {
		/* era _const's Cast door: a pure fold may answer through the
		 * kernel (the wrap law below); a lab passthrough; anything
		 * else falls through to the remaining arms (era: v=None). */
		if (df_fold_ice(g, n, &fv) != 0) {
			out->is_lab = 0;
			out->v = fv;
			return 1;
		}
		df_err_clear(g);
		{
			DfVal iv;

			if (df_const(g, n->kids[1], &iv)) {
				BlccTy *tty;
				const BlccTy *u;

				if (iv.is_lab) {
					*out = iv;
					return 1;
				}
				tty = (BlccTy *)cg_conv_ty(g, n->kids[1]);
				/* CAST kids: [type, operand] (expr_unary) */
				if (g->fail) {
					return 0;
				}
				u = df_untype(tty);
				if (u != 0 && u->kind == BLCC_TY_BUILTIN
				    && u->bid != BLCC_B_VOID) {
					out->is_lab = 0;
					out->v = blcc_wrapw(iv.v, 8 * (int)blcc_ty_size(
					    &g->tm, u, u),
					    blcc_ty_is_unsigned(u));
					return 1;
				}
				*out = iv;
				return 1;
			}
			df_err_clear(g);
		}
	}
	if (n->kind == BLCC_AST_STR_LIT) {
		/* era: no StrLit arm — the walk falls to the final LOUD. */
	}
	if (df_fold_ice(g, n, &fv) != 0) {
		out->is_lab = 0;
		out->v = fv;
		return 1;
	}
	df_err_clear(g);
	if (n->kind == BLCC_AST_BINARY && n->text != 0
	    && (n->text[0] == '&' || n->text[0] == '|')
	    && n->text[1] == '\0') {
		/* zero-identity: `x & 0` IS 0, `x | 0` IS x, for any x
		 * (era _fold_ice's mask law; the shared fold refused). */
		DfVal a, b;
		int oka = df_const(g, n->kids[0], &a);
		int okb = df_const(g, n->kids[1], &b);

		if (!oka) {
			df_err_clear(g);
		}
		if (!okb) {
			df_err_clear(g);
		}
		if (oka && okb && !a.is_lab && !b.is_lab) {
			out->is_lab = 0;
			out->v = n->text[0] == '&' ? (a.v & b.v) : (a.v | b.v);
			return 1;
		}
		if (n->text[0] == '&' && ((oka && !a.is_lab && a.v == 0)
		    || (okb && !b.is_lab && b.v == 0))) {
			out->is_lab = 0;
			out->v = 0;
			return 1;
		}
		if (n->text[0] == '|'
		    && ((oka && !a.is_lab && a.v == 0) || (okb && !b.is_lab && b.v == 0))) {
			*out = oka && !a.is_lab && a.v == 0 ? b : a;
			return 1;
		}
	}
	if (n->kind == BLCC_AST_BINARY && n->text != 0) {
		DfVal lv, rv;
		int lok = df_const(g, n->kids[0], &lv);

		if (!lok) {
			df_err_clear(g);
		}
		{
			int rok = lok ? df_const(g, n->kids[1], &rv) : 0;

			if (!rok) {
				df_err_clear(g);
			}
			if (lok && rok) {
				if (lv.is_lab && rv.is_lab
				    && n->text[0] == '-' && n->text[1] == '\0'
				    && lab_sym_eq(lv.lab, rv.lab)) {
					out->is_lab = 0;
					out->v = lab_off_of(lv.lab) - lab_off_of(rv.lab);
					return 1;
				}
				if ((n->text[0] == '+' || n->text[0] == '-')
				    && n->text[1] == '\0') {
					if (lv.is_lab && !rv.is_lab) {
						long sc;

						if (df_scale(g, lv.ty, &sc) == 0) {
							out->is_lab = 1;
							out->ty = lv.ty;
							out->lab = cg_fmt(c, "%s+%ld", lv.lab,
							     (n->text[0] == '+' ? rv.v : -rv.v)
							     * sc + lab_off_of(lv.lab));
							return 1;
						}
					} else if (n->text[0] == '+'
						    && rv.is_lab && !lv.is_lab) {
						long sc;

						if (df_scale(g, rv.ty, &sc) == 0) {
							out->is_lab = 1;
							out->ty = rv.ty;
							out->lab = cg_fmt(c, "%s+%ld", rv.lab,
							     lv.v * sc + lab_off_of(rv.lab));
							return 1;
						}
					}
				}
			}
		}
	}
	/* decay half (era W-AK): a SELECT/INDEX chain into an ARRAY-typed
	 * member of a root object is an address constant. */
	if (n->kind == BLCC_AST_SELECT || n->kind == BLCC_AST_INDEX) {
		const char *lab;
		long off;
		const BlccTy *ty;

		if (df_fold_addr(g, n, &lab, &off, &ty)
		    && df_untype(ty) != 0
		    && df_untype(ty)->kind == BLCC_TY_ARRAY) {
			out->is_lab = 1;
			out->ty = ty;
			out->lab = off == 0 ? lab : cg_fmt(c, "%s+%ld", lab, off);
			return 1;
		}
		df_err_clear(g);
	}
	if (n->kind == BLCC_AST_COND) {
		/* the POINTER-CONSTANT truth door (m6j-NAMED residual): only a
		 * StrLit test the kernel refused answers 1; a runtime test
		 * keeps the LOUD. pick: GNU elvis (2 kids) rides the TEST. */
		long tv;
		BlccNode *pick;
		int ok = df_fold_ice(g, n->kids[0], &tv) != 0;

		if (!ok && n->kids[0]->kind == BLCC_AST_STR_LIT) {
			tv = 1;
			ok = 1;
		}
		if (ok) {
			pick = (n->n_kids == 2) ? (tv != 0 ? n->kids[0] : n->kids[1])
			    : (tv != 0 ? n->kids[1] : n->kids[2]);
			return df_const(g, pick, out);
		}
	}
	/* era: a stmt-expr anywhere in the walk earns its sentence first. */
	{
		BlccNode *stk[32];
		int top = 0;

		stk[top++] = n;
		while (top > 0) {
			BlccNode *x = stk[--top];
			long k;

			if (x->kind == BLCC_AST_STMT_EXPR) {
				df_err_set(g, n, "braced-group within expression "
				           "allowed only inside a function "
				           "(§2.4d)", "statement expression");
				return 0;
			}
			for (k = 0; k < x->n_kids && top < 30; k++) {
				if (x->kids[k] != 0) {
					stk[top++] = x->kids[k];
				}
			}
		}
	}
	df_err_set(g, n, cg_fmt(c, "%s", "global initializer must be an "
	    "integer/char constant or address-of-global (§4)"),
	    cg_what(n));
	return 0;
}
