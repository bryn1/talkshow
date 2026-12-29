/*
 * reason: the address-root law (era _fold_addr_member + _static_self_root/
 * _static_sibling) split out of data_const.c (T11-pre32, MC 13950):
 * df_root/df_fold_addr/df_member_off/df_scale are the ONE root+offset
 * home for df_const; the engine stays in data_const.c.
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

/* era _static_self_root/_static_sibling + globals: resolve a bare name
 * to the VarDecl and emitted symbol (st_obj symbols carry ".N"). Self
 * first (the object being emitted), then a UNIQUE st_obj base match,
 * then a file-scope global. */
int df_root(BlccCodegen *g, const char *name, const char **sym,
                   BlccNode **node)
{
	int i, cnt = -1;

	if (g->df_self != 0) {
		const char *dot = 0;
		const char *p = g->df_self;

		while (*p != '\0') {
			if (*p == '.') {
				dot = p;
			}
			p++;
		}
		if (dot != 0 && (size_t)(dot - g->df_self) == strlen(name)
		    && strncmp(g->df_self, name, strlen(name)) == 0) {
			for (i = 0; i < g->n_sto; i++) {
				if (strcmp(g->st_obj[i]->text, g->df_self) == 0) {
					*sym = g->df_self;
					*node = g->st_obj[i];
					return 1;
				}
			}
		}
	}
	if (g->df_self != 0) {
		/* era _fold_siblings group law, declaration-order twin:
		 * within the emitting function's OWN group only, the last
		 * same-base static at or before the object being emitted
		 * wins (shadowed duplicates resolve to the inner one; a
		 * later sibling is not yet visible). */
		int hi = -1;
		long grp = 0;

		for (i = 0; i < g->n_sto; i++) {
			if (strcmp(g->st_obj[i]->text, g->df_self) == 0) {
				hi = i;
				grp = g->sto_grp ? g->sto_grp[i] : 0;
				break;
			}
		}
		for (i = hi; i >= 0 && (g->sto_grp == 0 || g->sto_grp[i] == grp); i--) {
			const char *t = g->st_obj[i]->text;
			size_t ln = strlen(name);

			if (strncmp(t, name, ln) == 0 && t[ln] == '.') {
				*sym = t;
				*node = g->st_obj[i];
				return 1;
			}
		}
	}
	for (i = 0; i < g->n_sto; i++) {
		const char *t = g->st_obj[i]->text;
		size_t ln = strlen(name);

		if (strncmp(t, name, ln) == 0 && t[ln] == '.') {
			if (cnt < 0) {
				*sym = t;
				*node = g->st_obj[i];
				cnt = 1;
			} else {
				cnt = 0;    /* ambiguous base: refuse */
			}
		}
	}
	if (cnt == 1) {
		return 1;
	}
	i = df_gl_find(g, name);
	if (i >= 0) {
		*sym = name;
		*node = g->gl_node[i];
		return 1;
	}
	return 0;
}

/* era _member_off_ty (moved with the split):
/* ---- the address-member chain (era _fold_addr_member) ---------------- */

/* era _member_off_ty: the offset of a (possibly PROMOTED) member name
 * and its declared type. Returns 0 for a bitfield/unknown (era None). */
int df_member_off(BlccCodegen *g, const BlccTy *sty,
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
int df_fold_addr(BlccCodegen *g, BlccNode *n, const char **lab,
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
	{
		BlccNode *root;

		if (!df_root(g, cur->text, lab, &root)) {
			return 0;
		}
		bty = cg_conv_ty(g, root->kids[0]);
	}
	(void)i;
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
	(void)cur;
	*off = o;
	*ty = bty;
	return 1;
}

/* era _scaled: the ADDRESS-ARITHMETIC law — a lab +/- int scales by
 * the pointee/element size, functions by 1, an unproven type LOUDs. */
int df_scale(BlccCodegen *g, const BlccTy *ty, long *out)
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
int lab_sym_eq(const char *a, const char *b)
{
	int i = 0;

	while (a[i] != '\0' && a[i] != '+' && a[i] == b[i]) {
		i++;
	}
	return (a[i] == '\0' || a[i] == '+') && (b[i] == '\0' || b[i] == '+');
}

long lab_off_of(const char *s)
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

