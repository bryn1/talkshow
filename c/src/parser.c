/*
 * c/src/parser.c — the era Parser's STATE face (M8 T5c, MC 13792 card
 * 13834): the scope stack and the §6 builtin guard at the ONE define
 * home, lookup/is_typename/callable_known, scope push/pop and the §2.7
 * seeds. The HY2 sweep (card 13841) split the scheduled slice-A faces
 * into the §3-named parser_msg.c (§8 + arena + mint), parser_tag.c
 * (tag namespaces + packed-enum registry), parser_fn.c (fn re-decl
 * ledger) and parser_layout.c (the _csize/_calign mirror). §4.9: no
 * libc — the few usable names are externed below. Declarators/attrs/
 * initializers: parser_decl*.c; laws on statements: parser_stmt*.c.
 */

#include "blcc/parser.h"

#include "blcc/parser_int.h"

/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
void blcc_expr_init(BlccExpr *e, BlccCtx *c, Tok *toks, int n,
                    const char *path, const BlccExprHooks *h);
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at);
BlccSym *blcc_define_fn(BlccParser *p, const char *name, BlccNode *fty,
                        const Tok *pos);
void blcc_sink_add(BlccParser *p, BlccAttrSink *sink, const char *nm,
                   BlccNode *arg, const char *str);
void pm_tag_file_add(BlccParser *p, const char *name);
void blcc_tag_store(BlccParser *p, const char *ident, BlccNode **m, int m_n);
void blcc_parser_init(BlccParser *p, BlccCtx *c, Tok *toks, int n,
                      const char *path);
void blcc_parser_wire(BlccParser *p);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);

/* the file-scope parse-output vector (parser_decl_typedef.c); reset by
 * blcc_parser_init — see the multi-parse RESET law there. */
extern BlccNode **pd_g_out;
extern int pd_g_out_n, pd_g_out_cap;
extern char *strncpy(char *d, const char *s, size_t n);
/* ---- scope table (era scopes: list of dicts, reversed lookup) ----------- */

BlccScope *blcc_cur_scope(BlccParser *p)
{
	return &p->scopes[p->n_scopes - 1];
}
BlccSym *blcc_lookup(BlccParser *p, const char *name)
{
	int i, j;

	for (i = p->n_scopes - 1; i >= 0; i--) {
		BlccScope *sc = &p->scopes[i];

		for (j = 0; j < sc->n; j++) {
			if (strcmp(sc->syms[j].name, name) == 0) {
				return &sc->syms[j];
			}
		}
	}
	return 0;
}
int blcc_is_typename(BlccParser *p, const char *name)
{
	BlccSym *s = blcc_lookup(p, name);

	return s != 0 && s->kind == BLCC_SYM_TYPEDEF;
}
/* define(): the ONE symbol home. The §6 guard narrows to the NON-fn/var
 * spellings (M6j: the var spelling JOINS the winner law; fn rides
 * _fn_redecl_law). A same-name entry in the CURRENT scope is replaced
 * in place (era dict assignment). */
static int in_builtins(const char *s)
{
	return strcmp(s, "strlen") == 0 || strcmp(s, "strcmp") == 0
	    || strcmp(s, "__builtin_strcmp") == 0
	    || strcmp(s, "_sys_write") == 0 || strcmp(s, "_sys_exit") == 0
	    || strcmp(s, "_sys_open") == 0 || strcmp(s, "_sys_read") == 0;
}
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at)
{
	BlccScope *sc;
	p->lt_epoch++; /* T11-pre37: invalidate the light-type memo */
	sc = blcc_cur_scope(p);
	BlccSym *s;
	int i;

	if (in_builtins(name) && kind != BLCC_SYM_FN && kind != BLCC_SYM_VAR) {
		blcc_sema_tok_m(p, at, "cannot re-declare the implicit builtin '",
		    name, "' (\xc2\xa7" "6)");
		return 0;
	}
	sc->syms = blcc_grow(p, sc->syms, &sc->cap, sc->n + 1,
	    sizeof(BlccSym));
	if (sc->syms == 0) {
		return 0;
	}
	for (i = 0; i < sc->n; i++) {
		if (strcmp(sc->syms[i].name, name) == 0) {
			break;
		}
	}
	if (i == sc->n) {
		sc->syms[sc->n].name = name;
		sc->n++;
	}
	s = &sc->syms[i];
	s->kind = kind;
	s->ty = ty;
	s->fty = fty;
	s->val = val;
	return s;
}
BlccSym *blcc_define_fn(BlccParser *p, const char *name, BlccNode *fty,
                        const Tok *pos)
{
	return blcc_define(p, name, BLCC_SYM_FN, fty->kids[0], fty, 0, pos);
}
/* callable_known: the builtin table answers the UNBOUND spelling only
 * (M6j shadow law); the fold tables are FOLDS-not-callables (True);
 * else the scope fn answer. */
static const char *const VA_FOLDS[] = {
	"__builtin_va_start", "__builtin_va_arg", "__builtin_va_end",
	"__builtin_va_copy"
};
static const char *const INTRINSIC_FOLDS[] = {
	"__builtin_bswap16", "__builtin_bswap32", "__builtin_bswap64",
	"__builtin_ctz", "__builtin_ctzll", "__builtin_clz", "__builtin_clzll",
	"__builtin_unreachable", "__builtin_prefetch",
	"__builtin_return_address", "__builtin_frame_address",
	"__builtin_ffs", "__builtin_add_overflow_p"
};
static const char *const MEM_FOLDS[] = {
	"__builtin_memcpy", "__builtin_memset", "__builtin_memcmp",
	"__builtin_memmove"
};
static int in_tbl(const char *const *t, int n, const char *s)
{
	int i;

	for (i = 0; i < n; i++) {
		if (strcmp(t[i], s) == 0) {
			return 1;
		}
	}
	return 0;
}
int blcc_callable_known(BlccParser *p, const char *name)
{
	BlccSym *s;

	if (in_builtins(name)) {
		s = blcc_lookup(p, name);
		return s == 0 || s->kind == BLCC_SYM_FN;
	}
	if (in_tbl(VA_FOLDS, 4, name) || in_tbl(INTRINSIC_FOLDS, 13, name)
	    || in_tbl(MEM_FOLDS, 4, name)) {
		return 1;
	}
	s = blcc_lookup(p, name);
	return s != 0 && s->kind == BLCC_SYM_FN;
}
/* ---- attr sink ---------------------------------------------------------- */

void blcc_sink_add(BlccParser *p, BlccAttrSink *sink, const char *nm,
                   BlccNode *arg, const char *str)
{
	sink->a = blcc_grow(p, sink->a, &sink->cap, sink->n + 1,
	    sizeof(BlccAttr));
	if (sink->a == 0) {
		return;
	}
	sink->a[sink->n].nm = nm;
	sink->a[sink->n].arg = arg;
	sink->a[sink->n].str = str;
	sink->n++;
}
/* ---- scope push/pop (the block door; S lines ride it, T5d walks it) ----- */

int blcc_scope_push(BlccParser *p)
{
	int lim = p->scope_lim;
	p->lt_epoch++;
	BlccScope *sc = blcc_grow(p, p->scopes, &lim, p->n_scopes + 1,
	    sizeof(BlccScope));

	if (sc == 0) {
		return 0;
	}
	if (sc != p->scopes) {
		p->scopes = sc;
		p->scope_lim = lim;
	} else {
		p->scope_lim = lim;
	}
	memset(&p->scopes[p->n_scopes], 0, sizeof(BlccScope));
	p->n_scopes++;
	return 1;
}
void blcc_scope_pop(BlccParser *p)
{
	p->lt_epoch++;
	p->n_scopes--;
}
/* ---- seeds (§2.7) -------------------------------------------------------- */

static BlccNode *mk_ty(BlccParser *p, int kind, const char *text, long imm)
{
	BlccNode *n = blcc_ast_new(p->c, kind, 0, 0, 0);

	if (n != 0) {
		n->text = text;
		n->imm = imm;
	}
	return n;
}
/* The expression-host wiring lives in parser_decl.c (it needs the
 * type/initializer entry points); init calls it LAST. */
void blcc_parser_wire(BlccParser *p);
void blcc_parser_init(BlccParser *p, BlccCtx *c, Tok *toks, int n,
                      const char *path)
{
	BlccNode *va_elem, *va_size, *vl;
	BlccNode *members[4];
	BlccNode **marr;
	const char *nm[4] = { "gp_offset", "fp_offset",
		"overflow_arg_area", "reg_save_area" };
	int i;

	memset(p, 0, sizeof(*p));
	/* Multi-parse RESET (MC 13792 T6b product fix): the file-scope
	 * parse-output vector lives OUTSIDE the parser struct (the file-
	 * scope decl arms append through it); a carried pd_g_out_cap
	 * would re-point the NEXT parse at this arena's memory — stale
	 * pointers in the next row's AST. The era face parses ONE TU per
	 * process; every repeated-parse face needs this reset. */
	pd_g_out = 0;
	pd_g_out_n = 0;
	pd_g_out_cap = 0;
	p->c = c;
	p->path = path;
	p->s.toks = toks;
	p->s.n = n;
	p->scope_lim = 0;
	p->scopes = blcc_grow(p, 0, &p->scope_lim, 2, sizeof(BlccScope));
	if (p->scopes == 0) {
		return;
	}
	memset(p->scopes, 0, (size_t)p->scope_lim * sizeof(BlccScope));
	p->n_scopes = 1;
	p->n_tag_scopes = 1;
	blcc_parser_wire(p);
	blcc_expr_init(&p->expr, c, toks, n, path, &p->hooks);

	va_elem = mk_ty(p, BLCC_AST_STRUCT_TYPE, "__va_list_tag", 0);
	va_size = mk_ty(p, BLCC_AST_INT_LIT, "int", 1);
	vl = blcc_ast_new(c, BLCC_AST_ARRAY_TYPE, 0, 0, 0);
	if (vl == 0 || va_elem == 0 || va_size == 0) {
		return;
	}
	blcc_ast_add(c, vl, va_elem);
	blcc_ast_add(c, vl, va_size);
	blcc_define(p, "__builtin_va_list", BLCC_SYM_TYPEDEF, vl, 0, 0, 0);
	blcc_define(p, "__int128_t", BLCC_SYM_TYPEDEF,
	    mk_ty(p, BLCC_AST_BUILTIN_TYPE, "__int128", 0), 0, 0, 0);
	blcc_define(p, "__uint128_t", BLCC_SYM_TYPEDEF,
	    mk_ty(p, BLCC_AST_BUILTIN_TYPE, "unsigned __int128", 0),
	    0, 0, 0);
	marr = blcc_arena_alloc(&c->arena, sizeof(BlccNode *) * 4);
	if (marr == 0) {
		return;
	}
	for (i = 0; i < 4; i++) {
		BlccNode *w = blcc_ast_new(c, BLCC_AST_IDENT, 0, 0, 0);
		BlccNode *ty = blcc_ast_new(c,
		    i < 2 ? BLCC_AST_BUILTIN_TYPE : BLCC_AST_PTR_TYPE,
		    0, 0, 0);

		if (w == 0 || ty == 0) {
			return;
		}
		w->text = nm[i];
		w->imm = 0;                       /* width None */
		if (i < 2) {
			ty->text = "unsigned" " int";
		} else {
			BlccNode *vd = mk_ty(p, BLCC_AST_BUILTIN_TYPE, "void",
			    0);

			if (vd == 0) {
				return;
			}
			blcc_ast_add(c, ty, vd);
		}
		blcc_ast_add(c, w, ty);
		marr[i] = w;
	}
	(void)members;
	blcc_tag_store(p, "__va_list_tag", marr, 4);
	pm_tag_file_add(p, "__va_list_tag");
}
