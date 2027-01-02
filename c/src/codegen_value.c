/*
 * c/src/codegen_value.c — the RESTRICTED VALUE FACE of CODEGEN-TEXT
 * (MC 13792 phase 2 / card 13857, T6b): the local-slot lookup, the
 * scalar-type view, the era _load/_conv/_fp_guard tables and the
 * value/address/truth faces over the driven subset (split from
 * codegen_call.c at the era seam _ex_* vs _stage_call; the staging
 * law lives there). CENSUS: .tmp/T6b-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* ---- local-slot lookup (era fn.locals dict: last binding wins) ----- */

const BlccLoc *cg_loc_find(BlccCodegen *g, const char *name)
{
	int i, j;

	if (name == 0) {
		return 0;
	}

	for (i = g->n_loc - 1; i >= 0; i--) {
		if (g->loc[i].name != 0 && strcmp(g->loc[i].name, name) == 0) {
			/* T11-pre2: a binding made after the splice
			 * entry (a body-local shadow) wins; only a
			 * pre-splice hit falls through to the alpha
			 * rename of the callee param. */
			if (i < g->inl_base) {
				/* newest splice wins: the table is
				 * appended per splice (never reset),
				 * so a stale same-name mapping from
				 * an earlier splice must not shadow
				 * the current one. During arg emission
				 * only OUTER splices' entries (j <
				 * inl_arg_n) may rename: this splice's
				 * params are not in scope for its args. */
				int jtop = g->inl_arg ? g->inl_arg_n : g->inl_n;
				for (j = jtop - 1; j >= 0; j--) {
					if (strcmp(g->inl_from[j],
					    name) == 0) {
						return cg_loc_find(g,
						    g->inl_to[j]);
					}
				}
			}
			return &g->loc[i];
		}
	}
	/* No direct hit: rename lookup, same outer-only bound
	 * during arg emission as the pre-splice-hit case. */
	for (j = (g->inl_arg ? g->inl_arg_n : g->inl_n) - 1; j >= 0; j--) {
		if (strcmp(g->inl_from[j], name) == 0) {
			return cg_loc_find(g, g->inl_to[j]);
		}
	}
	return 0;
}

/* ---- function-scope statics (era fn.statics: last binding wins) ----- */

const BlccStatic *cg_static_find(BlccCodegen *g, const char *name)
{
	int i;
	long v;

	if (cg_nc_get(g, name, 2, &v))
		return (const BlccStatic *)v;
	for (i = g->n_st - 1; i >= 0; i--) {
		if (g->st[i].name != 0 && strcmp(g->st[i].name, name) == 0) {
			cg_nc_put(g, name, 2, (long)&g->st[i]);
			return &g->st[i];
		}
	}
	cg_nc_put(g, name, 2, 0);
	return 0;
}

void cg_static_bind(BlccCodegen *g, const char *name, const char *sym,
                    const BlccTy *ty, const BlccNode *aty)
{
	if (g->n_st == g->cap_st) {
		int nc = g->cap_st ? g->cap_st * 2 : 8;
		BlccStatic *nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(BlccStatic) * (size_t)nc);
		int i;

		if (nv == 0) {
			return;
		}
		for (i = 0; i < g->n_st; i++) {
			nv[i] = g->st[i];
		}
		g->st = nv;
		g->cap_st = nc;
	}
	g->st[g->n_st].name = name;
	g->st[g->n_st].sym = sym;
	g->st[g->n_st].ty = ty;
	g->st[g->n_st].aty = aty;
	g->n_st++;
	g->nc_gen++; /* T11-pre37: name memo */
}

static int ty_unsigned(const BlccTy *ty)
{
	return ty->kind == BLCC_TY_BUILTIN
	    && (ty->bid == BLCC_B_UNSIGNED_CHAR
	        || ty->bid == BLCC_B_UNSIGNED_SHORT
	        || ty->bid == BLCC_B_UNSIGNED_INT
	        || ty->bid == BLCC_B_UNSIGNED_LONG
	        || ty->bid == BLCC_B_UNSIGNED_LONG_LONG
	        || ty->bid == BLCC_B_U128);
}

/* era is_unsigned on RAW types (the _load door: signedness of the
 * DECLARED type, before decay). */
static int ty_unsigned_raw(const BlccTy *ty)
{
	while (ty != 0 && ty->kind == BLCC_TY_QUAL) {
		ty = ty->inner; /* top-level quals drop (lvalue conv.) */
	}
	return ty_unsigned(ty);
}

/* the value TYPE of the ported expression shapes (era _ty on the
 * restricted faces; *known = 0: no answer — the enum/global tables
 * ride the data face (T6c/T7 census)). */
const BlccTy *cg_scalar_ty(BlccCodegen *g, BlccNode *n, int *known)
{
	*known = 1;
	if (n->kind == BLCC_AST_INT_LIT) {
		return blcc_ty_builtin(g->c, BLCC_B_INT, g->path, n->line,
		    n->col);
	}
	if (n->kind == BLCC_AST_IDENT) {
		const BlccLoc *l = cg_loc_find(g, n->text);

		if (l != 0) {
			return l->ty;
		}
		*known = 0;
		return 0;
	}
	if (n->kind == BLCC_AST_UNARY && n->n_kids > 0) {
		/* '&' yields a pointer and '*' dereferences (era _ty
		 * unary arms); the operand's bare type is wrong for
		 * both — e.g. &struct X is a pointer, not a struct,
		 * so the variadic extra check must not fire on it. */
		if (n->text != 0 && (strcmp(n->text, "&") == 0
		    || strcmp(n->text, "*") == 0)) {
			*known = 1;
			return cg_expr_ty(g, n);
		}
		/* the arithmetic result carries the operand's type
		 * (era _ty on the unary arms) */
		return cg_scalar_ty(g, n->kids[0], known);
	}
	if (n->kind == BLCC_AST_CALL) {
		BlccNode *fd = n->n_kids > 0
		    && n->kids[0]->kind == BLCC_AST_IDENT
		    ? cg_sig_get(g, n->kids[0]->text) : 0;

		if (fd != 0) {
			return cg_conv_ty(g, fd->kids[0]);
		}
		/* __builtin_va_arg(ap, TYPE): the value type IS the
		 * TYPE argument (kids[2] — the codegen_call_builtin
		 * arm's layout); dereferencing it (`*__builtin_va_arg
		 * (args, int *) = ...`, the %n arm) types through
		 * here, and without it cg_expr_ty answers 0 and the
		 * assign ICEs (T11-pre49). */
		if (n->n_kids >= 3 && n->kids[0]->kind == BLCC_AST_IDENT
		    && n->kids[0]->text != 0
		    && strcmp(n->kids[0]->text, "__builtin_va_arg") == 0) {
			return cg_conv_ty(g, n->kids[2]);
		}
		/* era _ty Call INTRINSIC_FOLDS (undeclared spellings):
		 * bswap/ctz/clz/ffs answer int, bswap64 unsigned long —
		 * the codegen builtin_bit arms' result types. */
		if (n->n_kids > 0 && n->kids[0]->kind == BLCC_AST_IDENT) {
			const char *nm = n->kids[0]->text;

			if (nm != 0 && (strcmp(nm, "__builtin_bswap64") == 0
			    || strcmp(nm, "__builtin_bswap16") == 0
			    || strcmp(nm, "__builtin_bswap32") == 0
			    || strcmp(nm, "__builtin_ctz") == 0
			    || strcmp(nm, "__builtin_ctzll") == 0
			    || strcmp(nm, "__builtin_clz") == 0
			    || strcmp(nm, "__builtin_clzll") == 0
			    || strcmp(nm, "__builtin_ffs") == 0)) {
				int bid = blcc_ty_builtin_id(
				    strcmp(nm, "__builtin_bswap64") == 0
				        ? "unsigned long" : "int");

				return bid >= 0 ? blcc_ty_builtin(g->c, bid,
				    g->path, n->line, n->col) : 0;
			}
		}
		/* indirect: ret = Ptr(Func(ret)) of the callee type */
		if (n->n_kids > 0) {
			const BlccTy *t = cg_decay(g, cg_expr_ty(g, n->kids[0]));

			while (t != 0 && t->kind == BLCC_TY_QUAL) {
				t = t->inner;
			}
			if (t != 0 && t->kind == BLCC_TY_PTR) {
				const BlccTy *f = t->inner;

				while (f != 0 && f->kind == BLCC_TY_QUAL) {
					f = f->inner;
				}
				if (f != 0 && f->kind == BLCC_TY_FUNC) {
					return f->inner;
				}
			}
		}
		*known = 0;
		return 0;
	}
	*known = 0;
	return 0;
}

/* ---- era _load (codegen_core.py 687-725) --------------------------- */

static void cg_load_x(BlccCodegen *g, const BlccTy *ty, const char *mem,
                      BlccNode *at, int force_signed)
{
	const BlccTy *d = cg_decay(g, ty);
	long sz;
	int uns;

	if (blcc_ty_is_i128(d)) {
		/* era W-B: the 128-bit CONTENT load IS the address (the
		 * aggregate idiom; bits move only through the i128 arms) */
		if (strcmp(mem, "(%rax)") != 0) {
			cg_e(g, cg_fmt(g->c, "leaq %s, %%rax", mem));
		}
		return;
	}
	sz = cg_size(g, d, at);
	if (g->fail) {
		return;
	}
	uns = !force_signed && ty_unsigned_raw(ty) && sz < 8;
	if (sz == 0) {
		/* the EMPTY struct has no content: the determinate 0
		 * (era W-S measured posture) */
		cg_e(g, "movq $0, %rax");
		return;
	}
	if (sz == 1) {
		cg_e(g, uns ? cg_fmt(g->c, "movzbq %s, %%rax", mem)
		           : cg_fmt(g->c, "movsbq %s, %%rax", mem));
	} else if (sz == 2) {
		cg_e(g, uns ? cg_fmt(g->c, "movzwq %s, %%rax", mem)
		           : cg_fmt(g->c, "movswq %s, %%rax", mem));
	} else if (sz == 4) {
		cg_e(g, cg_fmt(g->c, "movl %s, %%eax", mem)); /* §4 32-bit op */
		if (!uns) {
			cg_e(g, "movslq %eax, %rax"); /* re-intern negatives */
		}
	} else if (sz == 8) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", mem));
	} else {
		cg_err(g, at, "sema", "load",
		    cg_fmt(g->c, "cannot load a %ld-byte value (\xc2\xa7" "4)",
		        sz));
	}
}

void cg_load(BlccCodegen *g, const BlccTy *ty, const char *mem,
             BlccNode *at)
{
	cg_load_x(g, ty, mem, at, 0);
}

/* T11-pre88: the oracle's _load on a raw TypeOf node answers signed
 * (is_unsigned(TypeOf) is False) — used by a lazy-TypeOf register-asm
 * bind read (the oracle's _asm_c_read). */
void cg_load_lazy(BlccCodegen *g, const BlccTy *ty, const char *mem,
                  BlccNode *at)
{
	cg_load_x(g, ty, mem, at, 1);
}

/* ---- era _convert: the _CONV table (expr_tables.py 12-26) ---------- */

void cg_conv(BlccCodegen *g, const BlccTy *to, BlccNode *at)
{
	const BlccTy *d;

	if (to == 0) {
		return; /* untypeable value: the caller's ICE names it */
	}
	d = cg_decay(g, to);

	if (blcc_ty_is_i128(d)) {
		cg_err(g, at, "sema", "128-bit value",
		    "internal: 128-bit value reached the 64-bit re-intern "
		    "(\xc2\xa7" "4 pair law)");
		return;
	}
	if (d->kind != BLCC_TY_BUILTIN) {
		return; /* pointers, structs, void-value drops: no bytes */
	}
	switch (d->bid) {
	case BLCC_B_INT:
		cg_e(g, "movl %eax, %eax");
		cg_e(g, "movslq %eax, %rax");
		return;
	case BLCC_B_UNSIGNED_INT:
		cg_e(g, "movl %eax, %eax");
		return;
	case BLCC_B_CHAR:
	case BLCC_B_SIGNED_CHAR:
		cg_e(g, "movsbq %al, %rax");
		return;
	case BLCC_B_UNSIGNED_CHAR:
		cg_e(g, "movzbq %al, %rax");
		return;
	case BLCC_B_SHORT:
		cg_e(g, "movswq %ax, %rax");
		return;
	case BLCC_B_UNSIGNED_SHORT:
		cg_e(g, "movzwq %ax, %rax");
		return;
	case BLCC_B_BOOL:
		/* W2: the _Bool conversion IS the 0/1 normalization */
		cg_e(g, "testq %rax, %rax");
		cg_e(g, "setne %al");
		cg_e(g, "movzbl %al, %eax");
		return;
	case BLCC_B_LONG:
	case BLCC_B_UNSIGNED_LONG:
	case BLCC_B_LONG_LONG:
	case BLCC_B_UNSIGNED_LONG_LONG:
	case BLCC_B_VOID:
		return; /* already canonical */
	default:
		cg_err(g, at, "sema", blcc_ty_builtin_name(d->bid),
		    cg_fmt(g->c, "'%s' arithmetic is DEFERRED \xe2\x80\x94 "
		        "storage only (\xc2\xa7" "1 row 14)",
		        blcc_ty_builtin_name(d->bid)));
		return;
	}
}

/* ---- era _fp_guard (expr_emitter.py 196): the §1-row-14 wall ------- */

void cg_fp_guard(BlccCodegen *g, const BlccTy *src, const BlccTy *tgt,
                 BlccNode *at, const char *found)
{
	const BlccTy *sd = src != 0 ? cg_decay(g, src) : 0;
	const BlccTy *td = tgt != 0 ? cg_decay(g, tgt) : 0;
	int sfp = sd != 0 && cg_ty_is_fp(sd);
	int tfp = td != 0 && cg_ty_is_fp(td);

	if ((!sfp && !tfp) || (sfp && tfp && sd->bid == td->bid)) {
		return; /* same-kind storage stays legal (§2.14 v4) */
	}
	cg_err(g, at, "sema", found,
	    "'float'/'double' cast, conversion, call argument or return is "
	    "DEFERRED \xe2\x80\x94 storage only (\xc2\xa7" "1 row 14)");
}

/* ---- the restricted value face (era _emit_expr on the T6b subset) -- */

void cg_val(BlccCodegen *g, BlccNode *n)
{
	cg_expr(g, n); /* T7a: full expression emitter */
}

/* era _emit_addr on the driven shapes: the SOURCE-address law. */
void cg_addr(BlccCodegen *g, BlccNode *n)
{
	cg_ex_addr(g, n); /* T7a lvalue tail */
}

/* era _truth on the non-i128 class (i128.py:140); the pair test T7s. */
void cg_truth(BlccCodegen *g, BlccNode *cond)
{
	int known;
	const BlccTy *ty = cg_scalar_ty(g, cond, &known);

	if (known && ty != 0 && blcc_ty_is_i128(cg_decay(g, ty))) {
		cg_ice(g, "condition i128 (T7)");
		return;
	}
	cg_e(g, "testq %rax, %rax");
}

