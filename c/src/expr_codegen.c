/*
 * reason: the expression emitter is one dispatch (era _emit_expr);
 * the binary/i128 arms live in expr_binary.c / expr_i128.c.
 * c/src/expr_codegen.c — the expression emitter (MC 13792 phase 2 /
 * T7a): era expr_emitter.py's value dispatch over the T6b faces.
 * The lvalue tail is expr_emit_tail.c; overflow/_Generic live in
 * expr_overflow.c / expr_generic_emit.c. DEFERRED LOUD (cg_ice).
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
/* era _promote: narrow integer types -> int. Top-level qualifiers
 * drop first (era _untype: `const char` params ride the same
 * arithmetic as `char` — QUAL reaching uac read as non-builtin). */
static const BlccTy *promote(BlccCodegen *g, const BlccTy *ty, BlccNode *at)
{
	if (ty == 0) {
		return 0;
	}
	while (ty->kind == BLCC_TY_QUAL) {
		ty = ty->inner;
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

	/* era _uac: i128 rides the same rank ladder (rank 4); fp and
	 * void stay LOUD (0 -> the caller's error, era _err). */
	if (a->kind != BLCC_TY_BUILTIN || b->kind != BLCC_TY_BUILTIN
	    || cg_ty_is_fp(a) || cg_ty_is_fp(b) || a->bid == BLCC_B_VOID
	    || b->bid == BLCC_B_VOID) {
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
		return ra >= rb ? a : b; /* unsigned rank >= signed: unsigned */
	}
	return rb >= ra ? b : a;
}

/* era _common_ty: 0 for pointer ops (no scalar wrap). */
const BlccTy *common_ty(BlccCodegen *g, BlccNode *n)
{
	const BlccTy *lt = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	const BlccTy *rt = cg_decay(g, cg_expr_ty(g, n->kids[1]));

	if (lt == 0 || rt == 0) {
		return 0;
	}
	while (lt->kind == BLCC_TY_QUAL) {
		lt = lt->inner;
	}
	while (rt->kind == BLCC_TY_QUAL) {
		rt = rt->inner;
	}
	if (lt->kind == BLCC_TY_PTR || rt->kind == BLCC_TY_PTR) {
		return 0;
	}
	return uac(g, lt, rt, n);
}

const BlccTy *cg_sd_member(BlccCodegen *g, BlccSD *sd, const char *name);

const BlccTy *cg_sd_member(BlccCodegen *g, BlccSD *sd, const char *name)
{
	int i;

	if (name == 0) {
		return 0;
	}

	if (sd == 0) {
		return 0;
	}
	for (i = 0; i < sd->n; i++) {
		if (sd->ms[i].name != 0 && strcmp(sd->ms[i].name, name) == 0) {
			return sd->ms[i].ty;
		}
		if (sd->ms[i].name == 0 && sd->ms[i].ty != 0
		    && sd->ms[i].ty->kind == BLCC_TY_STRUCT) {
			const BlccTy *r = cg_sd_member(g,
			    cg_sd_find(g, sd->ms[i].ty->tag), name);

			if (r != 0) {
				return r;
			}
		}
	}
	return 0;
}

static const BlccTy *cg_expr_ty_slow(BlccCodegen *g, BlccNode *n);

/* Memoized (T11-pre37): callers re-type the same node several times
 * per emission, and recursive arms re-type subtrees — on the
 * 704 KB-line functions that was quadratic minting of BlccTy
 * nodes. One answer per node per function. */
const BlccTy *cg_expr_ty(BlccCodegen *g, BlccNode *n)
{
	struct BlccCgTyCache *c;
	const BlccTy *r;
	unsigned long h;
	long i;

	if (n == 0)
		return 0;
	if (g->ty_cache == 0) {
		g->ty_cap = 8192;
		g->ty_cache = blcc_arena_alloc(&g->c->arena,
		    sizeof(*g->ty_cache) * (size_t)g->ty_cap);
		if (g->ty_cache == 0)
			return cg_expr_ty_slow(g, n);
	}
	h = ((unsigned long)(const char *)n >> 4) & (unsigned long)(g->ty_cap - 1);
	for (i = 0; i < g->ty_cap; i++) {
		c = &g->ty_cache[(h + (unsigned long)i) & (unsigned long)(g->ty_cap - 1)];
		if (!c->used)
			break;
		if (c->key == n)
			return (const BlccTy *)c->val;
	}
	if (i == g->ty_cap) {
		struct BlccCgTyCache *nc;
		long ncaps, j;
		if (g->ty_cap >= (1L << 20))
			return cg_expr_ty_slow(g, n);
		ncaps = g->ty_cap * 2;
		nc = blcc_arena_alloc(&g->c->arena,
		    sizeof(*nc) * (size_t)ncaps);
		if (nc == 0)
			return cg_expr_ty_slow(g, n);
		for (j = 0; j < g->ty_cap; j++) {
			struct BlccCgTyCache *e = &g->ty_cache[j];
			unsigned long hh;
			long k;
			if (!e->used)
				continue;
			hh = ((unsigned long)(const char *)e->key >> 4)
			    & (unsigned long)(ncaps - 1);
			for (k = 0; k < ncaps; k++) {
				struct BlccCgTyCache *d = &nc[(hh + (unsigned long)k)
				    & (unsigned long)(ncaps - 1)];
				if (!d->used) {
					d->key = e->key;
					d->val = e->val;
					d->used = 1;
					break;
				}
			}
		}
		g->ty_cache = nc;
		g->ty_cap = ncaps;
		return cg_expr_ty(g, n);
	}
	r = cg_expr_ty_slow(g, n);
	c->key = n;
	c->val = (void *)r;
	c->used = 1;
	return r;
}

static const BlccTy *cg_expr_ty_slow(BlccCodegen *g, BlccNode *n)
{
	int known;

	switch (n->kind) {
	case BLCC_AST_INT_LIT:
		/* era _ty IntLit: the lexer's typed suffix/range answer
		 * (n->text = blcc_tok_itype); fall back to int when the
		 * parser minted the literal without one. */
		return n->text != 0 && n->text[0] != 0
		    ? mkb(g, n->text, n) : mkb(g, "int", n);
	case BLCC_AST_CHAR_LIT:
		return mkb(g, "int", n);
	case BLCC_AST_FLOAT_LIT:
		/* era _ty FloatLit: float when the spelling carries an
		 * f/F suffix, else double (Tok carries no bits face). */
		return mkb(g, n->text != 0 && n->len > 0
		    && (n->text[n->len - 1] == 'f' || n->text[n->len - 1] == 'F')
		    ? "float" : "double", n);
	case BLCC_AST_OVERFLOW:
	case BLCC_AST_BCP_DEFERRED:
		/* era _ty: overflow trio and deferred bcp answer int. */
		return mkb(g, "int", n);
	case BLCC_AST_LABEL_ADDR: {
		const BlccTy *v = mkb(g, "void", n);

		return v != 0 ? blcc_ty_ptr(g->c, v, g->path, n->line,
		    n->col) : 0;
	}
	case BLCC_AST_COMPOUND_LIT:
		return n->n_kids > 0 ? cg_conv_ty(g, n->kids[0]) : 0;
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);
		int gi;

		if (l != 0) {
			return l->ty;
		}
		/* §1c: a function-scope static types through its bind
		 * (locals-first, the splice law). */
		{
			const BlccStatic *st = cg_static_find(g, n->text);

			if (st != 0) {
				return st->ty;
			}
		}
		/* T11-pre44: a file-scope register-asm bind types
		 * through its decl type (era type_map rg arm). */
		{
			BlccNode *gbty = cg_global_bind_ty(g, n->text);

			if (gbty != 0) {
				return cg_conv_ty(g, gbty);
			}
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
		/* era _ty Ident: an enum constant answers int. */
		{
			BlccSym *sym = blcc_lookup(g->fp, n->text);

			if (sym != 0 && sym->kind == BLCC_SYM_ENUM) {
				return mkb(g, "int", n);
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
		/* era _binary_ty: pointer - pointer answers long. */
		if (strcmp(n->text, "-") == 0
		    && cg_decay(g, lt) != 0
		    && cg_decay(g, lt)->kind == BLCC_TY_PTR) {
			const BlccTy *rt = cg_decay(g, cg_expr_ty(g, n->kids[1]));

			if (rt != 0 && rt->kind == BLCC_TY_PTR) {
				return mkb(g, "long", n);
			}
		}
		/* era _binary_ty: +/- with a pointer side answers the
		 * pointer side (int + ptr keeps the pointer). */
		if ((strcmp(n->text, "+") == 0 || strcmp(n->text, "-") == 0)
		    && cg_decay(g, lt) != 0
		    && cg_decay(g, lt)->kind == BLCC_TY_PTR) {
			return cg_decay(g, lt);
		}
		if ((strcmp(n->text, "+") == 0 || strcmp(n->text, "-") == 0)) {
			const BlccTy *rt = cg_decay(g, cg_expr_ty(g, n->kids[1]));

			if (rt != 0 && rt->kind == BLCC_TY_PTR) {
				return rt;
			}
		}
		return cg_decay(g, lt); /* era _binary_ty decays both sides
		 * first: pointer +/- answers ptr(element), not ptr(array) */
	}
	case BLCC_AST_COMMA:
		return n->n_kids > 1 ? cg_expr_ty(g, n->kids[1]) : 0;
	case BLCC_AST_COND: {
		/* era _cond_ty: decayed arms first; void arms answer void,
		 * struct arms answer when both tags match, pointer arms
		 * answer the first (void* wins), one pointer arm answers
		 * it; numeric arms ride uac. */
		const BlccTy *lt, *rt;

		if (n->imm & 1) { /* GNU a ?: b: test + tail */
			if (n->n_kids < 2) {
				return 0;
			}
			lt = cg_expr_ty(g, n->kids[0]);
			rt = cg_expr_ty(g, n->kids[1]);
		} else {
			if (n->n_kids < 3) {
				return 0;
			}
			lt = cg_expr_ty(g, n->kids[1]);
			rt = cg_expr_ty(g, n->kids[2]);
		}
		lt = cg_decay(g, lt);
		rt = cg_decay(g, rt);
		if (lt == 0 || rt == 0) {
			return 0;
		}
		if ((lt->kind == BLCC_TY_BUILTIN && lt->bid == BLCC_B_VOID)
		    || (rt->kind == BLCC_TY_BUILTIN && rt->bid == BLCC_B_VOID)) {
			return mkb(g, "void", n);
		}
		if (lt->kind == BLCC_TY_STRUCT || rt->kind == BLCC_TY_STRUCT) {
			return (lt->kind == BLCC_TY_STRUCT
			    && rt->kind == BLCC_TY_STRUCT
			    && lt->tag != 0 && rt->tag != 0
			    && strcmp(lt->tag, rt->tag) == 0) ? lt : 0;
		}
		if (lt->kind == BLCC_TY_PTR || rt->kind == BLCC_TY_PTR) {
			if (lt->kind == BLCC_TY_PTR
			    && lt->inner != 0 && lt->inner->kind == BLCC_TY_BUILTIN
			    && lt->inner->bid == BLCC_B_VOID) {
				return lt;
			}
			if (rt->kind == BLCC_TY_PTR
			    && rt->inner != 0 && rt->inner->kind == BLCC_TY_BUILTIN
			    && rt->inner->bid == BLCC_B_VOID) {
				return rt;
			}
			return lt->kind == BLCC_TY_PTR ? lt : rt;
		}
		return uac(g, lt, rt, n);
	}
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
		/* era _ty Index: the pointee IS the element type
		 * (an array pointee stays an array — multi-dim
		 * indexing decays at the next index, not here). */
		in = bt->inner;
		/* lvalue conversion: top-level qualifiers drop
		 * (era _ty Index through the emitter's untype). */
		while (in->kind == BLCC_TY_QUAL) {
			in = in->inner;
		}
		return in;
	}
	case BLCC_AST_SELECT:
		return cg_member_ty(g, n);
	case BLCC_AST_CALL:
		known = 0;
		(void)cg_scalar_ty(g, n, &known);
		return cg_scalar_ty(g, n, &known);
	case BLCC_AST_SIZEOF:
	case BLCC_AST_ALIGNOF:
		/* era _ty: sizeof/alignof answer signed `long` (not
		 * size_t) — the div signedness law rides on it. */
		return mkb(g, "long", n);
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
		return cg_stmtexpr_ty(g, n);
	case BLCC_AST_TYPE_OF:
		return n->n_kids > 0 ? cg_expr_ty(g, n->kids[0]) : 0;
	case BLCC_AST_GENERIC:
		return cg_generic_ty(g, n);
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
	/* era _store (codegen_core.py): a struct/union <=8 bytes rides the
	 * same size dispatch as scalars (the value law loads <=8 bytes);
	 * sz==0 writes nothing and sz>8 is the §5 loud — both fall through
	 * to the size guard below, matching the oracle. */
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

/* Array test through QUAL wrappers (era _decay sees the bare
 * ArrayType; cg_decay would already have turned it into a PTR).
 * Array PARAMETERS bind decayed in the prologue, so a local array
 * reaching here is a genuine object: leaq its slot. */
static int is_array_ty(BlccCodegen *g, const BlccTy *ty)
{
	(void)g;
	while (ty != 0 && ty->kind == BLCC_TY_QUAL) {
		ty = ty->inner;
	}
	return ty != 0 && ty->kind == BLCC_TY_ARRAY;
}

/* ---- dispatch (era _emit_expr) ------------------------------------ */

void cg_expr(BlccCodegen *g, BlccNode *n)
{
	int parent = g->disc;

	/* W-V one-level law (era _emit_expr): consume the caller's ask
	 * into THIS node's view, then clear the ask so every descent is a
	 * value position unless the handler re-arms it by type law. */
	g->disc = 0;
	g->disc_parent = parent;
	if (g->fail) {
		return;
	}
	switch (n->kind) {
	case BLCC_AST_INT_LIT:
		/* era _imm tests the era python-int VALUE (positive for a
		 * source literal, arbitrary precision), not the wrapped
		 * 64-bit image: a literal in [2^31, 2^64) whose low 32 bits
		 * sign-extend (e.g. 0xffffffff80000000UL) is still movabs
		 * in the oracle, while the wrapped long would pick mov. */
		if (n->imm >= -2147483648 && n->imm < 2147483648) {
			cg_e(g, cg_fmt(g->c, "movq $%ld, %%rax",
			    (long)n->imm));
		} else {
			cg_e(g, cg_fmt(g->c, "movabsq $%ld, %%rax",
			    (long)n->imm));
		}
		return;
	case BLCC_AST_CHAR_LIT: {
		/* era _ex_charlit: the signed-char value (0-255 -> -128..127)
		 * — a high-bit escape emits sign-extended, not 0..255. */
		long v = (long)n->imm;

		cg_imm(g, v > 127 ? v - 256 : v);
		return;
	}
	case BLCC_AST_IDENT: {
		const BlccLoc *l = cg_loc_find(g, n->text);
		int gi;

		if (l != 0) {
			/* T11-pre16 §3.10(b): STABLE bind reads the
			 * register itself; scratch binds load shadow. */
			if (l->reg != 0 && (strcmp(l->reg, "rbx") == 0
			    || strcmp(l->reg, "r12") == 0
			    || strcmp(l->reg, "r13") == 0
			    || strcmp(l->reg, "r14") == 0
			    || strcmp(l->reg, "r15") == 0
			    || strcmp(l->reg, "rsp") == 0
			    || strcmp(l->reg, "rbp") == 0)) {
				cg_e(g, cg_fmt(g->c, "movq %%%s, %%rax",
				    l->reg));
				return;
			}
			if (is_array_ty(g, l->ty)) {
				cg_e(g, cg_fmt(g->c, "leaq %ld(%%rbp), %%rax",
				    l->off));
				return;
			}
			if (l->tyof_lazy) {
				cg_load_lazy(g, l->ty,
				    cg_fmt(g->c, "%ld(%%rbp)", l->off), n);
				return;
			}
			cg_load(g, l->ty, cg_fmt(g->c, "%ld(%%rbp)",
			    l->off), n);
			return;
		}
		/* §1c: a function-scope static loads %rip-relative
		 * through its TU symbol (locals-first, above). */
		{
			const BlccStatic *st = cg_static_find(g, n->text);

			if (st != 0) {
				if (is_array_ty(g, st->ty)) {
					cg_e(g, cg_fmt(g->c,
					    "leaq %s(%%rip), %%rax",
					    st->sym));
					return;
				}
				cg_load(g, st->ty,
				    cg_fmt(g->c, "%s(%%rip)", st->sym), n);
				return;
			}
		}
		/* T11-pre44: a file-scope register-asm bind reads the
		 * register itself (era _asm_c_read stable arm; the
		 * table holds stable binds only). */
		{
			int stable = 0;
			const char *reg = cg_global_bind(g, n->text,
			    &stable);

			if (reg != 0) {
				cg_e(g, cg_fmt(g->c, "movq %%%s, %%rax",
				    reg));
				return;
			}
		}
		/* T11-pre: a file-scope object loads rip-relative. */
		gi = df_gl_find(g, n->text);
		if (gi >= 0 && g->gl_node[gi]->n_kids > 0) {
			const BlccTy *ty = cg_conv_ty(g,
			    g->gl_node[gi]->kids[0]);

			if (is_array_ty(g, ty)) {
				cg_e(g, cg_fmt(g->c, "leaq %s(%%rip), %%rax",
				    n->text));
				return;
			}
			cg_load(g, ty, cg_fmt(g->c, "%s(%%rip)", n->text),
			    n);
			return;
		}
		/* T11-pre64: a bare function designator is an absolute
		 * address load (era _ex_ident sigs arm: `movq $fn, %rax`,
		 * R_X86_64_32S), never rip-relative lea. */
		if (cg_sig_get(g, n->text) != 0) {
			cg_e(g, cg_fmt(g->c, "movq $%s, %%rax", n->text));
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

		if (ty == 0) {
			cg_ice(g, "cast untyped");
			return;
		}
		if (cg_i128_cast(g, n, ty)) {
			return;
		}
		{
			const BlccTy *dty = cg_decay(g, ty);

			if (g->disc_parent && dty != 0
			    && dty->kind == BLCC_TY_BUILTIN
			    && dty->bid == BLCC_B_VOID) {
				/* era _ex_cast (W11): a discarded void cast
				 * drops its operand's value and re-arms the
				 * one-level ask for that operand. */
				g->disc = 1;
			}
		}
		cg_expr(g, n->kids[1]);
		/* era _ex_cast: the cast-site wrap keys on the SPELLED type
		 * node — a typeof(expr) cast converts in its parent context,
		 * never at the cast site (golden asm oracle). */
		if (n->kids[0]->kind != BLCC_AST_TYPE_OF
		    && ty->kind == BLCC_TY_BUILTIN) {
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
	case BLCC_AST_COMMA: {
		int d_keep = g->disc_parent;

		/* era _ex_comma: LEFT is evaluated for its effects only,
		 * RIGHT becomes the value and inherits the caller's view. */
		g->disc = 1;
		cg_expr(g, n->kids[0]);
		g->disc = d_keep;
		cg_expr(g, n->kids[1]);
		return;
	}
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
		int hasv = (n->imm & 1) != 0;
		int last = hasv ? n->n_kids - 1 : n->n_kids;
		int disc = g->disc_parent;

		cg_se_enter(g, n);
		for (i = 0; i < last; i++) {
			cg_stmt(g, n->kids[i]);
		}
		if (hasv) {
			BlccNode *tail = n->kids[n->n_kids - 1];
			int arm = 0;

			/* era _se_run W11: the lifted tail is armed for
			 * discard ONLY when the caller drops the value and
			 * the tail itself is void (judged with the group's
			 * scope alive) or a nested group. */
			if (disc) {
				if (tail->kind == BLCC_AST_STMT_EXPR) {
					arm = 1;
				} else {
					const BlccTy *tty = cg_decay(g,
					    cg_expr_ty(g, tail));

					if (tty != 0
					    && tty->kind == BLCC_TY_BUILTIN
					    && tty->bid == BLCC_B_VOID) {
						arm = 1;
					}
				}
			}
			if (arm) {
				g->disc = 1;
			}
			cg_expr(g, tail);
		}
		cg_se_leave(g);
		return;
	}
	case BLCC_AST_OVERFLOW:
		cg_overflow(g, n);
		return;
	case BLCC_AST_GENERIC:
		cg_generic(g, n);
		return;
	case BLCC_AST_LABEL_ADDR:
		cg_e(g, cg_fmt(g->c, "leaq %s(%%rip), %%rax",
		    cg_label_ref(g, n, n->text)));
		return;
	default:
		cg_ice(g, "expression kind (T7a deferred)");
		return;
	}
}
