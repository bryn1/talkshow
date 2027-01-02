/*
 * reason: parse_decl (the era declaration walk, parser_core.py) is ONE
 * law function (532 lines) — splitting it would be a body edit, and the
 * HY2 law is TUs move, never law (card 13841, disclosed reading).
 * c/src/parser_decl.c — the era DECLARATION walk (M8 T5c, MC 13792
 * card 13834): parse_decl itself — specifiers + declarator +
 * initializer folded into the era decl/func/asm arms. The HY2 sweep
 * (card 13841) executed the scheduled slice-B split into the §3-named
 * parser_decl_* TUs (spec/attr/cast/type/tag/member/declarator/param/
 * init/slots/norm/complete/typedef/tok/wire). STATE + laws: parser.c.
 * Raises = era DiagError: emit through blcc_diag + return 0; callers
 * propagate 0 immediately (the era raise face).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"

/* row token faces (macro text copied verbatim from parser_stmt.c). */
#define AT_TS(s, txt) blcc_ts_at_punct(&(s)->s, txt)
#define NEXT() blcc_ts_next(&p->s)
#define PEEK() blcc_ts_peek(&p->s, 0)
#define PEEKK(k) blcc_ts_peek(&p->s, k)
#define PEEK1() blcc_ts_peek(&p->s, 1)
#define AT_P(txt) blcc_ts_at_punct(&p->s, txt)
#define ACC_P(txt) blcc_ts_accept_punct(&p->s, txt)
#define IS_KW(t, s) ((t)->kind == BLCC_TOK_KW && strcmp((t)->text, s) == 0)
#define AT_KW(s) IS_KW(PEEK(), s)

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);
extern char *strncat(char *d, const char *s, size_t n);

/* shared with parser.c (the §8 faces + arena helpers) */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);

/* T6a (card 13844): the era Node.attrs face — attach the collected
 * declarator attrs (decl-spec + declarator position, vsink order) to
 * the minted node so the CODEGEN emitters can answer section/weak/
 * used/aligned. Copy into the arena (the sink vector is reused). */
static void pd_attr_attach(BlccParser *p, BlccNode *n, BlccAttrSink *s)
{
	BlccAttr *v;
	int i;

	if (s->n == 0) {
		return;
	}
	v = blcc_arena_alloc(&p->c->arena,
	    sizeof(BlccAttr) * (size_t)s->n);
	if (v == 0) {
		return;
	}
	for (i = 0; i < s->n; i++) {
		v[i] = s->a[i];
	}
	n->attrs = v;
	n->n_attrs = s->n;
}

BlccNode *pd_xexpr(BlccParser *p);

/* ---- parse_decl (the big one) -------------------------------------------- */

int blcc_parse_decl(BlccParser *p, int at_file, BlccNode ***out,
                    int *n_out)
{
	BlccAttrSink decl_sink;
	Tok *pos;
	int ft_prev;
	int is_static = 0, is_extern = 0, inline_tok = 0;
	int is_register = 0;
	BlccNode *base;
	int pmark;
	int alias = 0;
	int g_base;

	memset(&decl_sink, 0, sizeof(decl_sink));
	*n_out = 0;
	*out = 0;
	/* T5d RE-ENTRANCY: the function-body walk calls parse_decl from
	 * INSIDE an outer parse_decl (the fn branch's body). The out vector
	 * is a stack: save the base, publish the TAIL on exit and POP. */
	g_base = pd_g_out_n;
	ft_prev = p->ft_run;
	p->ft_run = 0;
	pos = PEEK();
	if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
		return 2;
	}
	{
		Tok *semi = PEEK();

		if (ACC_P(";")) {
			/* the attribute-declaration law (W-J/W-K): the ONE
			 * decider of the FT adjacency, returning the new
			 * flag; era pos = the `;` token (sa7/sa9 leg). */
			int r = blcc_attr_decl_law(p, &decl_sink, at_file, semi,
			    ft_prev);

			if (r < 0) {
				return 2;
			}
			p->ft_run = r;
			return 0;
		}
	}
	if (AT_KW("_Static_assert")) {
		if (!blcc_parse_static_assert(p)) {
			return 2;
		}
		return 0;
	}
	/* the storage-word loop (static/extern/inline interleaving the
	 * attr runs on the decl_sink; dup words are the gcc ERROR twin,
	 * either order is the multiple-storage twin). */
	while (1) {
		if (AT_KW("static")) {
			Tok *st = NEXT();

			if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
				return 2;
			}
			if (is_static) {
				blcc_sema_tok(p, st, "duplicate 'static' "
				    "declaration specifier (measured gcc "
				    "ERROR twin)");
				return 2;
			}
			if (is_extern) {
				const char *msg = "multiple storage "
				    "classes in declaration specifiers "
				    "(measured gcc ERROR twin)";

				blcc_sema_tok(p, st, msg);
				return 2;
			}
			is_static = 1;
			continue;
		}
		if (pd_at_kw2(p, "inline", "__inline")
		    || pd_at_kw2(p, "__inline__", "_inline")) {
			NEXT();
			if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
				return 2;
			}
			inline_tok = 1;
			continue;
		}
		if (AT_KW("extern")) {
			Tok *ex = NEXT();

			if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
				return 2;
			}
			if (is_extern) {
				blcc_sema_tok(p, ex, "duplicate 'extern' "
				    "declaration specifier (measured gcc "
				    "ERROR twin)");
				return 2;
			}
			if (is_static) {
				blcc_sema_tok(p, ex, "multiple storage "
				    "classes in declaration specifiers "
				    "(measured gcc ERROR twin)");
				return 2;
			}
			is_extern = 1;
			continue;
		}
		break;
	}
	if (pd_acc_kw(p, "typedef") != 0) {
		if (!pd_parse_typedef(p, &decl_sink)) {
			return 2;
		}
		goto done;
	}
	/* bare `register` is a hint: parses and DROPS (the flag feeds
	 * the asm-bind law only). */
	while (pd_acc_kw(p, "register") != 0) {
		is_register = 1;
		if (!blcc_skip_gnu_attrs(p, &decl_sink)) {
			return 2;
		}
	}
	if (AT_KW("__auto_type")) {
		/* T11-pre: __auto_type (era W-H) — plain identifier +
		 * required initializer; the type is the initializer's
		 * light type, value-converted (top quals drop, arrays
		 * and functions decay). */
		Tok *at = NEXT();
		Tok *nt;
		BlccNode *init, *ty, *vd;

		if (PEEK()->kind != BLCC_TOK_ID) {
			blcc_perr(p, PEEK(), "'__auto_type' requires a "
			    "plain identifier as declarator");
			return 2;
		}
		nt = NEXT();
		if (AT_P("[") || AT_P("(")) {
			blcc_perr(p, PEEK(), "'__auto_type' requires a "
			    "plain identifier as declarator");
			return 2;
		}
		if (!ACC_P("=")) {
			blcc_sema_tok(p, nt, "'__auto_type' requires an "
			    "initialized data declaration");
			return 2;
		}
		init = pd_xexpr(p);
		if (init == 0) {
			return 2;
		}
		{
			int save_ls = p->light_sizeof;

			p->light_sizeof = 1;
			ty = blcc_expr_type_light(p, init);
			p->light_sizeof = save_ls;
		}
		if (ty == 0 && init->kind == BLCC_AST_STMT_EXPR) {
			/* T11-pre29: a statement-expression initializer
			 * whose value reads group locals — the light
			 * mirror cannot see popped group scope (the
			 * oracle's Ident arm has the same limit, but
			 * its decl is lazy). Defer: mint a TYPE_OF(auto)
			 * carrying the initializer; cg_conv_ty resolves
			 * it via cg_expr_ty, which pre-binds group
			 * locals (cg_stmtexpr_ty). */
			ty = blcc_ast_new(p->c, BLCC_AST_TYPE_OF, 0,
			    at->line, at->col);
			if (ty == 0) {
				return 2;
			}
			ty->imm = 1;               /* auto marker */
			blcc_ast_add(p->c, ty, init);
			goto define_auto;
		}
		if (ty == 0) {
			blcc_sema_tok(p, nt, "'__auto_type' initializer "
			    "has no inferable type");
			return 2;
		}
		ty = blcc_unqual(ty);
		if (ty->kind == BLCC_AST_BUILTIN_TYPE
		    && strcmp(ty->text, "void") == 0) {
			blcc_sema_tok(p, nt, "'__auto_type' of a void "
			    "expression");
			return 2;
		}
		if (ty->kind == BLCC_AST_ARRAY_TYPE
		    || ty->kind == BLCC_AST_FUNC_TYPE) {
			BlccNode *dec = blcc_ast_new(p->c,
			    BLCC_AST_PTR_TYPE, 0, at->line, at->col);

			if (dec == 0) {
				return 2;
			}
			blcc_ast_add(p->c, dec, ty);
			ty = dec;
		}
define_auto:
		if (AT_P(",")) {
			blcc_perr(p, PEEK(), "'__auto_type' may only be "
			    "used with a single declarator");
			return 2;
		}
		if (!blcc_define(p, nt->text, BLCC_SYM_VAR, ty, 0, 0, nt)) {
			return 2;
		}
		vd = blcc_ast_new(p->c, BLCC_AST_VAR_DECL, 0,
		    at->line, at->col);
		if (vd == 0) {
			return 2;
		}
		vd->text = nt->text;
		vd->imm = is_static ? 1 : 0;
		blcc_ast_add(p->c, vd, ty);
		blcc_ast_add(p->c, vd, init);
		pd_o_add(p, vd);
		if (pd_expect_punct(p, ";") == 0) {
			return 2;
		}
		goto done;
	}
	pmark = p->n_pending;
	/* T11-pre88: the oracle keeps a bare EXPRESSION `typeof(...)` type
	 * node LAZY in declarations (parser_core keeps ast.TypeOf; the
	 * register-asm bind record stores the raw `vd.type`, so its
	 * C-write law skips `_convert` and its `_load` answers signed).
	 * A `register` declaration is the only declaration whose raw node
	 * reaches codegen that way, so keep TYPE_OF for it; cg_conv_ty
	 * resolves it for every other consumer (type/size/load). */
	{
		int keep_prev = p->keep_typeof;

		if (is_register) {
			p->keep_typeof = 1;
		}
		base = pd_parse_base_type(p, &decl_sink, 0);
		p->keep_typeof = keep_prev;
	}
	if (base == 0) {
		return 2;
	}
	{
		int i;

		for (i = pmark; i < p->n_pending; i++) {
			pd_o_add(p, p->pending[i]);
		}
		p->n_pending = pmark;
	}
	if (p->bare_type_ok && AT_P(";")) {
		NEXT();                      /* bare tag definition */
		goto done;
	}
	p->bare_type_ok = 0;
	while (1) {
		BlccAttrSink vsink;
		const char *name = 0;
		BlccNode *ty = 0;
		int is_fn = 0;
		BlccNode *init = 0;
		int i;

		pos = PEEK();
		memset(&vsink, 0, sizeof(vsink));
		if (!pd_parse_declarator(p, base, "var", &vsink, &name, &ty,
		    &is_fn)) {
			return 2;
		}
		/* spec-position attrs apply to EVERY declarator (W2.5) */
		for (i = 0; i < decl_sink.n; i++) {
			BlccAttr *a = &decl_sink.a[i];

			blcc_sink_add(p, &vsink, a->nm, a->arg, a->str);
		}
		for (i = 0; i < vsink.n; i++) {
			BlccAttr *a = &vsink.a[i];

			if (strcmp(a->nm, "mode") == 0) {
				blcc_sema_f(p, pos, a->str,
				    "'__attribute__((mode))' changes type "
				    "width (measured mode(__word__) on int "
				    "is sizeof 8) and is not in the subset "
				    "(\xc2\xa7""1 row 9)");
				return 2;
			}
			if (a->nm[0] != '\0'
			    && blcc_unqual(ty)->kind
			        == BLCC_AST_STRUCT_TYPE) {
				BlccAttr one;

				one = *a;
				blcc_tag_attr_add(p,
				    blcc_unqual(ty)->text, &one, 1);
			}
		}
		/* oattr: the ACT rail */
		{
			BlccAttrSink oattr;
			int j;
			int k;

			memset(&oattr, 0, sizeof(oattr));
			for (i = 0; i < vsink.n; i++) {
				BlccAttr *a = &vsink.a[i];

				if (strcmp(a->nm, "aligned") == 0
				    || strcmp(a->nm, "section") == 0
				    || strcmp(a->nm, "used") == 0
				    || strcmp(a->nm, "weak") == 0) {
					blcc_sink_add(p, &oattr, a->nm,
					    a->arg, a->str);
				}
			}
			/* two DIFFERENT sections on one declarator: rc1 */
			{
				for (j = 0; j < oattr.n; j++) {
					if (strcmp(oattr.a[j].nm,
					    "section") != 0) {
						continue;
					}
					for (k = j + 1; k < oattr.n; k++) {
						if (strcmp(oattr.a[k].nm,
						    "section") == 0
						    && strcmp(oattr.a[j].str,
						    oattr.a[k].str) != 0) {
							blcc_sema_fm(p, pos,
							    "section",
							    "section of '",
							    name,
							    "' conflicts "
							    "with previous "
							    "declaration "
							    "(two "
							    "'__section__' "
							    "names on one "
							    "declarator, "
							    "\xc2\xa7""1 row "
							    "9 measured gcc "
							    "rc1 twin)");
							return 2;
						}
					}
				}
			}
			for (j = 0; j < oattr.n; j++) {
				BlccAttr *a = &oattr.a[j];

				if (strcmp(a->nm, "aligned") == 0) {
					long v = 16;

					if (a->arg != 0) {
						if (!blcc_fold_truthy(p,
						    a->arg, &v)) {
							v = -1;
						}
					}
					if (v <= 0 || (v & (v - 1))) {
						blcc_sema_f(p, pos,
						    "aligned",
						    "'aligned' needs a "
						    "positive power-of-two "
						    "constant (measured gcc "
						    "twins 3/negative/"
						    "non-constant are "
						    "rc1)");
						return 2;
					}
				}
			}
		}
		alias = 0;
		for (i = 0; i < vsink.n; i++) {
			if (strcmp(vsink.a[i].nm, "alias") == 0) {
				alias = 1;
			}
		}
		/* asm("reg") bind: register-only; the binding itself is
		 * INVISIBLE to the AST (the C face consumes it — the
		 * era keeps it for the emitter only). */
		if (AT_KW("asm")) {
			if (is_fn || !is_register) {
				const char *msg = "only 'register' "
				    "declarations may bind an 'asm' name "
				    "(\xc2\xa7""1c AMENDMENT)";

				blcc_sema_tok(p, PEEK(), msg);
				return 2;
			}
			NEXT();
			if (pd_expect_punct(p, "(") == 0) {
				return 2;
			}
			if (PEEK()->kind != BLCC_TOK_STR) {
				blcc_perr(p, PEEK(), "asm bind needs a "
				    "string register name");
				return 2;
			}
			/* T11-pre: record the bind as an attr (era
			 * asm_bind) — the file-scope data walk drops it
			 * (a REG fact, never an object). */
			if (vsink.n == vsink.cap) {
				int nc = vsink.cap ? vsink.cap * 2 : 4;
				BlccAttr *na = blcc_arena_alloc(&p->c->arena,
				    sizeof(BlccAttr) * (size_t)nc);
				int k;

				if (na == 0) {
					return 2;
				}
				for (k = 0; k < vsink.n; k++) {
					na[k] = vsink.a[k];
				}
				vsink.a = na;
				vsink.cap = nc;
			}
			vsink.a[vsink.n].nm = "asm_bind";
			vsink.a[vsink.n].arg = 0;
			vsink.a[vsink.n].str = PEEK()->text;
			vsink.n++;
			NEXT();
			if (pd_expect_punct(p, ")") == 0) {
				return 2;
			}
		}
		if (is_fn) {
			BlccNode *fty = blcc_unqual(ty);
			int variadic = (int)(fty->imm & 1);
			int inline_kind = inline_tok
			    ? (is_extern ? 3 : is_static ? 2 : 1) : 0;
			BlccNode *fd;
			int j;

			if (AT_P("{") && p->n_scopes > 1) {
				blcc_perr(p, pos, "function definition "
				    "inside a function is not in the "
				    "subset");
				return 2;
			}
			/* the re-declaration ledger law + the ONE fn
			 * define home (era _define_fn_symbol: a non-fn
			 * same-name symbol is the rc1 twin; the DEFINE
			 * lands BEFORE the body — era order). */
			if (!pd_fn_spine_law(p, name, fty, is_static, pos)) {
				return 2;
			}
			fd = blcc_ast_new(p->c, BLCC_AST_FUNC_DECL, 0,
			    pos->line, pos->col);
			if (fd == 0) {
				return 2;
			}
			fd->text = name;
			fd->imm = (is_static ? 1 : 0) | (variadic ? 2 : 0)
			    | ((long)inline_kind << 2);
			pd_attr_attach(p, fd, &vsink);
			blcc_ast_add(p->c, fd, fty->kids[0]);
			for (j = 1; j < (int)fty->n_kids; j++) {
				blcc_ast_add(p->c, fd, fty->kids[j]);
			}
			if (AT_P("{")) {
				/* T5d: the era parses the body HERE (the
				 * W-T/W-N home; symbol already defined so
				 * recursion rides the scope table). */
				BlccNode *body = blcc_parse_function_body(p,
				    fty, name);

				if (body == 0) {
					return 2;
				}
				if (alias != 0) {
					/* gcc rc1 "alias definition is not
					 * allowed here" — the twin refuses
					 * to pick one of the two bodies. */
					blcc_sema_f(p, pos, "alias",
					    "a function carrying 'alias' "
					    "cannot also have a definition"
					    " (\xc2\xa7""6 twin of the gcc"
					    " error)");
					return 2;
				}
				fd->imm |= 1L << 4;   /* has_body: the LAST
				                       * kid is the Compound */
				blcc_ast_add(p->c, fd, body);
				pd_o_add(p, fd);
				break;      /* a definition takes no , or ; */
			}
			pd_o_add(p, fd);
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 2;
			}
			break;
		}
		/* the object arm */
		if (alias && !is_extern) {
			blcc_sema_fm(p, pos, "alias", "'", name,
			    "' cannot be both a definition and an "
			    "'alias' (\xc2\xa7""6 twin of the gcc error)");
			return 2;
		}
		/* plain locals are visible in their own initializer
		 * (W-AS mirror): define BEFORE parsing the initializer
		 * so typeof(*VAR) inside it resolves; the define after
		 * the initializer below overwrites the same slot. */
		if (!at_file && !is_static && !is_extern
		    && blcc_unqual(ty)->kind != BLCC_AST_ARRAY_TYPE
		    && blcc_unqual(ty)->kind != BLCC_AST_FUNC_TYPE) {
			if (!blcc_define(p, name, BLCC_SYM_VAR, ty, 0, 0,
			    pos)) {
				return 2;
			}
		}
		if (ACC_P("=")) {
			init = pd_parse_initializer(p);
			if (init == 0) {
				return 2;
			}
			init = pd_complete_desig_char_rows(p, ty, init, pos);
			init = pd_norm_init_c(p, ty, init, pos, 0);
			if (init == 0) {
				return 2;
			}
		}
		if (is_extern && init == 0 && !at_file) {
			/* extern LOCAL: a reference, never new storage */
			if (blcc_lookup(p, name) == 0) {
				pd_ext_ref_add(p, name, pos, ty);
			}
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 2;
			}
			break;
		}
		if (blcc_unqual(ty)->kind == BLCC_AST_ARRAY_TYPE
		    && ty->n_kids < 2
		    && !(init != 0 && (init->kind == BLCC_AST_INIT_LIST
		        || init->kind == BLCC_AST_STR_LIT
		        || init->kind == BLCC_AST_WSTR_LIT))
		    && !is_extern) {
			if (at_file) {
				/* file-scope TENTATIVE `[]`: defers, NO
				 * node (the b2/ext_refs home). */
				if (blcc_lookup(p, name) == 0) {
					pd_ext_ref_add(p, name, pos, ty);
				}
				if (ACC_P(",")) {
					continue;
				}
				if (pd_expect_punct(p, ";") == 0) {
					return 2;
				}
				break;
			}
			blcc_sema_tok(p, pos, "'array' declaration without "
			    "size needs an initializer list "
			    "(\xc2\xa7""4)");
			return 2;
		}
		if (is_static && !at_file) {
			BlccScope *sc = blcc_cur_scope(p);
			int j;

			for (j = 0; j < sc->n; j++) {
				if (strcmp(sc->syms[j].name, name) == 0) {
					blcc_sema_tok_m(p, pos,
					    "'static' local '", name,
					    "' collides with a name "
					    "declared in this scope "
					    "(parameter or object)");
					return 2;
				}
			}
		}
		if (init != 0) {
			ty = pd_complete_unsized(p, ty, init, pos);
		}
		/* fn-declarator spine: the FuncDecl emit face */
		if (blcc_unqual(ty)->kind == BLCC_AST_FUNC_TYPE) {
			BlccNode *fty = blcc_unqual(ty);
			BlccNode *fd;
			int j;

			if (init != 0) {
				blcc_sema_fm(p, pos, name, "function '",
				    name, " is initialized like a variable "
				    "(gcc rc1 twin)");
				return 2;
			}
			if (!pd_fn_spine_law(p, name, fty, is_static, pos)) {
				return 2;
			}
			fd = blcc_ast_new(p->c, BLCC_AST_FUNC_DECL, 0,
			    pos->line, pos->col);
			if (fd == 0) {
				return 2;
			}
			fd->text = name;
			fd->imm = (is_static ? 1 : 0)
			    | ((fty->imm & 1) ? 2 : 0);
			pd_attr_attach(p, fd, &vsink);
			blcc_ast_add(p->c, fd, fty->kids[0]);
			for (j = 1; j < (int)fty->n_kids; j++) {
				blcc_ast_add(p->c, fd, fty->kids[j]);
			}
			pd_o_add(p, fd);
			if (ACC_P(",")) {
				continue;
			}
			if (pd_expect_punct(p, ";") == 0) {
				return 2;
			}
			break;
		}
		/* _fn_redecl_nop answers True for a FuncType spine (the
		 * branch above); a plain object rides the var define. */
		if (!blcc_define(p, name, BLCC_SYM_VAR, ty, 0, 0, pos)) {
			return 2;
		}
		{
			BlccNode *vd = blcc_ast_new(p->c,
			    BLCC_AST_VAR_DECL, 0, pos->line, pos->col);

			if (vd == 0) {
				return 2;
			}
			vd->text = name;
			vd->imm = (is_static ? 1 : 0)
			    | ((is_extern && init == 0) ? 2 : 0);
			pd_attr_attach(p, vd, &vsink);
			blcc_ast_add(p->c, vd, ty);
			if (init != 0) {
				blcc_ast_add(p->c, vd, init);
			}
			pd_o_add(p, vd);
		}
		if (ACC_P(",")) {
			continue;
		}
		if (pd_expect_punct(p, ";") == 0) {
			return 2;
		}
		break;
	}
done:
	{
		BlccNode **arr = blcc_arena_alloc(&p->c->arena,
		    sizeof(BlccNode *) * (size_t)(pd_g_out_n - g_base > 0
		        ? pd_g_out_n - g_base : 1));
		int i;

		if (arr == 0) {
			return 2;
		}
		for (i = g_base; i < pd_g_out_n; i++) {
			arr[i - g_base] = pd_g_out[i];
		}
		*out = arr;
		*n_out = pd_g_out_n - g_base;
		pd_g_out_n = g_base;
	}
	return 0;
}
