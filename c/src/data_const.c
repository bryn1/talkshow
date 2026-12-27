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
static int df_fold_ice(BlccCodegen *g, BlccNode *n, long *out)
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

/* ---- the address-member chain (era _fold_addr_member) ---------------- */

/* era _member_off_ty: the offset of a (possibly PROMOTED) member name
 * and its declared type. Returns 0 for a bitfield/unknown (era None). */
static int df_member_off(BlccCodegen *g, const BlccTy *sty,
                         const char *name, long *off,
                         const BlccTy **ty)
{
	BlccTyLayout lay;
	BlccSD *sd;
	int i;

	sty = df_untype(sty);
	if (sty == 0 || sty->kind != BLCC_TY_STRUCT) {
		return 0;
	}
	if (blcc_ty_layout(&g->tm, sty, sty, &lay) != 0) {
		return 0;
	}
	for (i = 0; i < lay.n_offs; i++) {
		if (strcmp(lay.offs[i].name, name) == 0) {
			*off = lay.offs[i].off;
			break;
		}
	}
	if (i == lay.n_offs) {
		return 0;
	}
	for (i = 0; i < lay.n_bits; i++) {
		if (strcmp(lay.bits[i].name, name) == 0) {
			return 0;       /* a bitfield carries no addressable type */
		}
	}
	sd = cg_sd_find(g, sty->tag);
	if (sd == 0 || sd->n < 0) {
		return 0;
	}
	/* era _promoted_member_type: declaration order, bitfields skipped,
	 * anonymous aggregates descended. */
	for (i = 0; i < sd->n; i++) {
		const BlccTy *mt = df_untype(sd->ms[i].ty);
		if (sd->ms[i].width >= 0) {
			continue;
		}
		if (sd->ms[i].name != 0 && strcmp(sd->ms[i].name, name) == 0) {
			*ty = sd->ms[i].ty;
			return 1;
		}
		if (sd->ms[i].name == 0 && mt != 0
		    && mt->kind == BLCC_TY_STRUCT) {
			BlccSD *nsd = cg_sd_find(g, mt->tag);
			int k;

			if (nsd == 0) {
				continue;
			}
			for (k = 0; k < nsd->n; k++) {
				if (nsd->ms[k].width < 0 && nsd->ms[k].name != 0
				    && strcmp(nsd->ms[k].name, name) == 0) {
					*ty = nsd->ms[k].ty;
					return 1;
				}
			}
		}
	}
	return 0;
}

/* era _fold_addr_member: Select/Index chains over a global root, the
 * offset accumulated through the ONE layout rail. Returns 0 = soft
 * (the caller keeps its arms/LOUD); on success fills lab/off. */
static int df_fold_addr(BlccCodegen *g, BlccNode *n, const char **lab,
                        long *off, const BlccTy **ty)
{
	BlccNode *chain[16];
	BlccNode *cur;
	const BlccTy *bty;
	long o = 0;
	int nch = 0, i;

	for (cur = n; nch < 16; ) {
		if (cur->kind == BLCC_AST_SELECT || cur->kind == BLCC_AST_INDEX) {
			chain[nch++] = cur;
			cur = cur->kids[0];
			continue;
		}
		break;
	}
	if (nch == 0) {
		return 0;
	}
	if (cur->kind != BLCC_AST_IDENT) {
		return 0;
	}
	i = df_gl_find(g, cur->text);
	if (i < 0) {
		return 0;
	}
	bty = cg_conv_ty(g, g->gl_node[i]->kids[0]);
	if (g->fail) {
		return 0;
	}
	for (i = nch - 1; i >= 0; i--) {
		BlccNode *c = chain[i];

		if (c->kind == BLCC_AST_SELECT) {
			long mo;
			const BlccTy *mt;

			if (c->imm != 0) {
				return 0;   /* arrow: era soft (pointer base) — DEFERRED */
			}
			if (!df_member_off(g, bty, c->text, &mo, &mt)) {
				return 0;
			}
			o += mo;
			bty = mt;
			continue;
		}
		{
			long idx;
			const BlccTy *inner;
			long esz;

			if (df_fold_ice(g, c->kids[1], &idx) == 0) {
				return 0;
			}
			bty = df_untype(bty);
			if (bty == 0 || bty->kind != BLCC_TY_ARRAY) {
				return 0;
			}
			inner = df_untype(bty->inner);
			esz = cg_size(g, inner, 0);
			if (g->fail) {
				return 0;
			}
			o += idx * esz;
			bty = inner;
		}
	}
	*lab = cur->text;
	*off = o;
	*ty = bty;
	return 1;
}

/* era _scaled: the ADDRESS-ARITHMETIC law — a lab +/- int scales by
 * the pointee/element size, functions by 1, an unproven type LOUDs. */
static int df_scale(BlccCodegen *g, const BlccTy *ty, long *out)
{
	ty = df_untype(ty);
	if (ty == 0) {
		return -1;
	}
	if (ty->kind == BLCC_TY_ARRAY || ty->kind == BLCC_TY_PTR) {
		long sz = cg_size(g, df_untype(ty->inner), 0);

		if (g->fail) {
			g->fail = 0;
			return -1;
		}
		*out = sz;
		return 0;
	}
	if (ty->kind == BLCC_TY_FUNC || ty->kind == BLCC_TY_BUILTIN) {
		*out = 1;
		return 0;
	}
	return -1;
}

/* the lab symbol of "name+OFF": the identifier before the first '+'. */
static int lab_sym_eq(const char *a, const char *b)
{
	int i = 0;

	while (a[i] != '\0' && a[i] != '+' && a[i] == b[i]) {
		i++;
	}
	return (a[i] == '\0' || a[i] == '+') && (b[i] == '\0' || b[i] == '+');
}

static long lab_off_of(const char *s)
{
	const char *p = s;
	long v = 0;

	while (*p != '\0' && *p != '+') {
		p++;
	}
	if (*p != '+') {
		return 0;
	}
	p++;
	while (*p != '\0') {
		v = v * 10 + (*p - '0');
		p++;
	}
	return v;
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
			int gi = df_gl_find(g, n->text);

			if (gi >= 0) {
				const BlccTy *ty = cg_conv_ty(g, g->gl_node[gi]->kids[0]);

				if (df_untype(ty) != 0
				    && df_untype(ty)->kind == BLCC_TY_ARRAY) {
					out->is_lab = 1;   /* the T+10b decay door */
					out->lab = n->text;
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
			int gi = df_gl_find(g, op->text);

			if (gi >= 0) {
				const BlccTy *ot = cg_conv_ty(g,
				    g->gl_node[gi]->kids[0]);

				if (g->fail) {
					return 0;
				}
				out->is_lab = 1;
				out->lab = op->text;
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
				if (n->text[0] == '+' && n->text[1] == '\0') {
					if (lv.is_lab && !rv.is_lab) {
						long sc;

						if (df_scale(g, lv.ty, &sc) == 0) {
							out->is_lab = 1;
							out->ty = lv.ty;
							out->lab = cg_fmt(c, "%s+%ld", lv.lab,
							     rv.v * sc + lab_off_of(lv.lab));
							return 1;
						}
					} else if (rv.is_lab && !lv.is_lab) {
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
