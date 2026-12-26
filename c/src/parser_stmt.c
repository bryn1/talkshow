/*
 * reason: parser-core statement face (parser_core.py slice B, T5d);
 * SCHEDULED to split with the lead's post-T5 hygiene sweep (the
 * parser.c/expr_parser.c precedent names the same sweep).
 * c/src/parser_stmt.c — the era Parser's STATEMENTS, BLOCKS, CONTROL
 * and EXTERNALS (M8 T5d, MC 13792 card 13835): parse_function_body with
 * the W-N `__func__` injection, the W-T block loop (the _pending pmark
 * ownership law), parse_translation_unit (file-scope asm, the W-L
 * trailing drain, the W-U TU-end extern bind), parse_block_item /
 * parse_compound / parse_statement (the W-K F-1 FT grid, the attr-decl
 * door, goto + computed goto, label/LabelDecl, break/continue/return
 * W-G comma), if/while/do-while/for, the switch family with the W-Z
 * control-width stack + label conversion (TypeMap._wrapw twin) and the
 * §2.5 dup/overlap RULES, and the parse_stmt_expr host (the T5b
 * carry-over; the se_lvalue law rides expr_parser.c, the qualifier
 * view lives here). §4.9: no libc include — usable names externed
 * (the parser_decl.c idiom); arena-only; §8 sentences via blcc_msg.
 */
#include "blcc/parser.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);

const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
const char *blcc_tokname(BlccParser *p, const Tok *t);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *mid, const char *post);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *pos);
BlccNode *blcc_unqual(BlccNode *ty);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
long blcc_type_size_of(const char *name);
int blcc_block_push(BlccParser *p);
void blcc_block_pop(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int blcc_attr_decl_law(BlccParser *p, BlccAttrSink *sink, int at_file,
                       const Tok *pos, int prev_ft);
int blcc_parse_static_assert(BlccParser *p);   /* consumes the kw itself */
int blcc_at_extension(BlccParser *p);
int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);

#define PEEK()   blcc_ts_peek(&p->s, 0)
#define PEEK1()  blcc_ts_peek(&p->s, 1)
#define NEXT()   blcc_ts_next(&p->s)
#define AT_P(x)  blcc_ts_at_punct(&p->s, (x))
#define ACC_P(x) blcc_ts_accept_punct(&p->s, (x))

static int sp_at_kw(BlccParser *p, const char *text)
{
	Tok *t = PEEK();

	return t->kind == BLCC_TOK_KW && strcmp(t->text, text) == 0;
}

static Tok *sp_acc_kw(BlccParser *p, const char *text)
{
	if (!sp_at_kw(p, text)) {
		return 0;
	}
	return NEXT();
}

/* era TokenStream.expect_punct / expect_id (lex_model.py:81-93): peek,
 * LOUD, NO consume on the failure face. */
static Tok *sp_expect_punct(BlccParser *p, const char *text)
{
	Tok *t = PEEK();

	if (AT_P(text)) {
		return NEXT();
	}
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
	    "expected '%s'", text);
	return 0;
}

static Tok *sp_expect_id(BlccParser *p)
{
	Tok *t = PEEK();

	if (t->kind == BLCC_TOK_ID) {
		return NEXT();
	}
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text,
	    "expected an identifier");
	return 0;
}

/* arena decimal (era str(int) on the §8 payload/format faces). */
static const char *sp_dec(BlccParser *p, long v)
{
	char tmp[24];
	int i = 0, neg = v < 0;
	long x = neg ? -v : v;
	char *d;
	int j;

	do {
		tmp[i++] = (char)('0' + (int)(x % 10));
		x /= 10;
	} while (x != 0);
	if (neg) {
		tmp[i++] = '-';
	}
	d = (char *)blcc_arena_alloc(&p->c->arena, (size_t)(i + 1));
	if (d == 0) {
		return 0;
	}
	for (j = 0; j < i; j++) {
		d[j] = tmp[i - 1 - j];
	}
	d[i] = '\0';
	return d;
}

/* push/pull the expression cursor (parser_decl.c law, same face). */
static void s_push(BlccParser *p)
{
	p->expr.s = p->s;
}

static void s_pull(BlccParser *p)
{
	p->s = p->expr.s;
}

/* era parse_comma_expression on the statement stream. */
static BlccNode *s_comma(BlccParser *p)
{
	BlccNode *n;

	s_push(p);
	n = blcc_expr_comma(&p->expr);
	s_pull(p);
	return n;
}

/* ---- growing node arrays (the era out-list idiom) ---------------------- */

typedef struct BlccArr {
	BlccNode **v;
	int n, cap;
} BlccArr;

static int arr_add(BlccParser *p, BlccArr *a, BlccNode *x)
{
	if (a->n >= a->cap) {
		BlccNode **v = (BlccNode **)blcc_grow(p, (void *)a->v,
		    &a->cap, a->cap + 9, sizeof(BlccNode *));

		if (v == 0) {
			return 0;
		}
		a->v = v;
	}
	a->v[a->n++] = x;
	return 1;
}

/* ---- era _ext_refs: the W-U deferral ledger (T5d: RECORDS + binds) ---- */

void blcc_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                      BlccNode *ty)
{
	int i;

	for (i = 0; i < p->n_ext_refs; i++) {   /* setdefault: FIRST wins */
		if (strcmp(p->ext_refs[i].name, name) == 0) {
			return;
		}
	}
	if (p->n_ext_refs >= p->cap_ext_refs) {
		void *v = blcc_grow(p, (void *)p->ext_refs,
		    &p->cap_ext_refs, p->n_ext_refs + 9,
		    sizeof(*p->ext_refs));

		if (v == 0) {
			return;
		}
		p->ext_refs = (struct BlccExtRef *)v;
	}
	p->ext_refs[p->n_ext_refs].name = name;
	p->ext_refs[p->n_ext_refs].line = at->line;
	p->ext_refs[p->n_ext_refs].col = at->col;
	p->ext_refs[p->n_ext_refs].ty = ty;
	p->n_ext_refs++;
}

/* ---- the LOCAL narrow type mirror (the §4b/§2.4e arms only) -----------
 * The era light expr_type mirror answers more arms; the Cond/Generic/
 * TypeOf/auto/Call families ride the T5e fold wave. The GLOBAL
 * hooks.expr_type stays the T5c always-None host (byte-identical decl
 * face); the switch widths and the §2.4e qualifier view read THIS
 * narrow twin — anything it cannot type answers the era None (§2.12
 * safe direction, never a guessed type). */

static int is_unsigned_name(const char *name)
{
	return strncmp(name, "unsigned", 8) == 0;
}

static BlccNode *mk_builtin(BlccParser *p, const char *name)
{
	BlccNode *n = blcc_ast_new(p->c, BLCC_AST_BUILTIN_TYPE, 0, 0, 0);

	if (n != 0) {
		n->text = name;
	}
	return n;
}

/* era _promote_light: the narrow scalars promote to int (LP64 §2.2). */
static BlccNode *promote_light(BlccParser *p, BlccNode *ty)
{
	const char *nm;

	if (ty == 0 || ty->kind != BLCC_AST_BUILTIN_TYPE) {
		return ty;
	}
	nm = ty->text;
	if (strcmp(nm, "char") == 0 || strcmp(nm, "signed char") == 0
	    || strcmp(nm, "unsigned" " char") == 0
	    || strcmp(nm, "short") == 0
	    || strcmp(nm, "unsigned" " short") == 0
	    || strcmp(nm, "_Boo" "l") == 0) {
		return mk_builtin(p, "int");
	}
	return ty;
}

/* walk_fields twin: named member lookup with anonymous-member promotion
 * (the tag members table is the T5c home; wrapper kids[0] = type). */
static BlccNode *field_walk(BlccParser *p, BlccNode **m, int mn,
                            const char *field)
{
	int i;

	for (i = 0; i < mn; i++) {
		BlccNode *ty = m[i]->kids[0];

		if (m[i]->text != 0 && strcmp(m[i]->text, field) == 0) {
			return ty;
		}
		if (m[i]->text == 0 && ty->kind == BLCC_AST_STRUCT_TYPE) {
			int n2 = 0;
			BlccNode **m2 = blcc_tag_members(p, ty->text, &n2);

			if (m2 != 0) {
				BlccNode *r = field_walk(p, m2, n2, field);

				if (r != 0) {
					return r;
				}
			}
		}
	}
	return 0;
}

/* the narrow mirror (era expr_type arms the T5d corpus drives). */
static BlccNode *stmt_ety(BlccParser *p, BlccNode *n)
{
	BlccNode *ot, *base, **mm;
	BlccSym *sym;
	int mn = 0;

	if (n == 0) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_INT_LIT:
		return mk_builtin(p, n->text);          /* the itype */
	case BLCC_AST_CHAR_LIT:
		return mk_builtin(p, "int");
	case BLCC_AST_IDENT:
		sym = blcc_lookup(p, n->text);
		if (sym != 0 && sym->kind == BLCC_SYM_VAR) {
			return blcc_unqual(sym->ty);
		}
		return 0;
	case BLCC_AST_INCDEC:
		return stmt_ety(p, n->kids[0]);
	case BLCC_AST_UNARY:
		if (strcmp(n->text, "!") == 0) {
			ot = stmt_ety(p, n->kids[0]);
			return ot != 0 ? mk_builtin(p, "int") : 0;
		}
		if (strcmp(n->text, "+") == 0
		    || strcmp(n->text, "-") == 0
		    || strcmp(n->text, "~") == 0) {
			ot = stmt_ety(p, n->kids[0]);
			if (ot != 0 && ot->kind == BLCC_AST_BUILTIN_TYPE) {
				return promote_light(p, ot);
			}
		}
		return 0;
	case BLCC_AST_SELECT:
		base = stmt_ety(p, n->kids[0]);
		if (base == 0) {
			return 0;
		}
		if (n->imm != 0 && base->kind == BLCC_AST_PTR_TYPE) {
			base = blcc_unqual(base->kids[0]);
		}
		if (base->kind != BLCC_AST_STRUCT_TYPE) {
			return 0;
		}
		mm = blcc_tag_members(p, base->text, &mn);
		if (mm == 0) {
			return 0;
		}
		return field_walk(p, mm, mn, n->text);
	default:
		return 0;
	}
}

/* era _q_volatile: top-level volatile on a type node. */
static int q_volatile(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		if (strcmp(ty->text, "volatile") == 0) {
			return 1;
		}
		ty = ty->kids[0];
	}
	return 0;
}

/* era _qual_type_of: the QUALIFIER-KEEPING narrow view (Ident/Cast/
 * `*`-deref/Index/Select — None = no view = never volatile). */
static BlccNode *unqual_keeping(BlccNode *t)
{
	while (t != 0 && t->kind == BLCC_AST_QUALIFIED
	    && strcmp(t->text, "volatile") != 0) {
		t = t->kids[0];
	}
	if (t != 0 && (t->kind == BLCC_AST_PTR_TYPE
	    || t->kind == BLCC_AST_ARRAY_TYPE)) {
		return t->kids[0];
	}
	return 0;
}

static BlccNode *qual_type_of(BlccParser *p, BlccNode *n)
{
	BlccSym *sym;

	if (n == 0) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_IDENT:
		sym = blcc_lookup(p, n->text);
		if (sym != 0 && sym->kind == BLCC_SYM_VAR) {
			return sym->ty;               /* RAW, quals kept */
		}
		return 0;
	case BLCC_AST_CAST:
		return n->kids[0];
	case BLCC_AST_UNARY:
		if (strcmp(n->text, "*") != 0) {
			return 0;
		}
		return unqual_keeping(qual_type_of(p, n->kids[0]));
	case BLCC_AST_INDEX:
		return unqual_keeping(qual_type_of(p, n->kids[0]));
	case BLCC_AST_SELECT:
		return stmt_ety(p, n);      /* member types are RAW here */
	default:
		return 0;
	}
}

int blcc_vol_final_host(void *ud, const BlccNode *n)
{
	BlccParser *p = (BlccParser *)ud;

	return q_volatile(qual_type_of(p, (BlccNode *)n));
}

/* era _switch_label_width: the (width,signedness) of the PROMOTED
 * control; 0 = cannot name an integer scalar → labels UN-converted. */
static int switch_label_width(BlccParser *p, BlccNode *control,
                              long *width, int *signedness)
{
	BlccNode *ty = promote_light(p, stmt_ety(p, control));
	long sz;

	if (ty == 0 || ty->kind != BLCC_AST_BUILTIN_TYPE) {
		return 0;
	}
	if (strcmp(ty->text, "void") == 0
	    || strcmp(ty->text, "float") == 0
	    || strcmp(ty->text, "double") == 0) {
		return 0;
	}
	if (strcmp(ty->text, "__int128") == 0
	    || strcmp(ty->text, "unsigned " "__int128") == 0) {
		*width = 128;
		*signedness = !is_unsigned_name(ty->text);
		return 1;
	}
	sz = blcc_type_size_of(ty->text);
	if (sz <= 0) {
		return 0;
	}
	*width = 8 * sz;
	*signedness = !is_unsigned_name(ty->text);
	return 1;
}

/* era TypeMap._wrapw (type_map.py:242): mask + sign-extend; the 128
 * spelling is the native __int128 identity (the era's own arithmetic). */
static long wrapw(long v, long wbits, int signed_)
{
	__int128_t w = (__int128_t)v;

	if (wbits >= 128) {
		return v;
	}
	w &= (((__int128_t)1) << wbits) - 1;
	if (signed_ && wbits > 0 && (w >> (wbits - 1)) != 0) {
		w -= ((__int128_t)1) << wbits;
	}
	return (long)w;
}

/* era _case_to_control: convert a label to the innermost open switch
 * (a None width slot answers the raw value, era law). */
static long to_control(BlccParser *p, long v)
{
	long w;

	if (p->n_case_w == 0) {
		return v;
	}
	w = p->case_w[p->n_case_w - 1];
	if (w == 0) {
		return v;
	}
	return wrapw(v, w, p->case_s[p->n_case_w - 1]);
}

static int case_w_push(BlccParser *p, long w, int sgn)
{
	if (p->n_case_w >= p->cap_case_w) {
		void *v = blcc_grow(p, (void *)p->case_w, &p->cap_case_w,
		    p->n_case_w + 9, sizeof(long));
		void *u;

		if (v == 0) {
			return 0;
		}
		p->case_w = (long *)v;
		/* the paired signs array rides its OWN capacity window
		 * (blcc_grow answers the ptr UNCHANGED when need <= cap —
		 * sharing one cap would strand the fresh buffer at 0). */
		u = blcc_grow(p, (void *)p->case_s, &p->cap_case_s,
		    p->n_case_w + 9, sizeof(int));
		if (u == 0) {
			return 0;
		}
		p->case_s = (int *)u;
	}
	p->case_w[p->n_case_w] = w;
	p->case_s[p->n_case_w] = sgn;
	p->n_case_w++;
	return 1;
}

/* ---- forward ----------------------------------------------------------- */

static BlccNode *parse_statement(BlccParser *p);
static BlccNode *parse_compound(BlccParser *p);
static int block_stmts_until_brace(BlccParser *p, BlccArr *a);

/* ---- _uses_funcname (blcc/parser/uses_funcname.py: the ONE scan) ------- */

static int uses_fn(BlccNode *n)
{
	long i;

	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_IDENT && n->text != 0
	    && strcmp(n->text, "__func__") == 0) {
		return 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (uses_fn(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

/* ---- parse_function_body (W-N COMMIT-2: params + __func__ inject) ----- */

BlccNode *blcc_parse_function_body(BlccParser *p, BlccNode *fty,
                                   const char *fn_name)
{
	Tok *opening = sp_expect_punct(p, "{");
	BlccArr a;
	BlccNode *compound;
	long i;

	if (opening == 0) {
		return 0;
	}
	if (blcc_block_push(p) == 0) {
		return 0;
	}
	memset(&a, 0, sizeof(a));
	for (i = 1; i < fty->n_kids; i++) {
		BlccNode *w = fty->kids[i];

		if (w->text != 0 && blcc_define(p, w->text, BLCC_SYM_VAR,
		    w->kids[0], 0, 0, 0) == 0) {
			return 0;
		}
	}
	if (block_stmts_until_brace(p, &a) != 0) {
		return 0;
	}
	blcc_block_pop(p);
	if (fn_name != 0) {
		long j, k;
		int used = 0;

		for (j = 0; j < a.n; j++) {
			if (uses_fn(a.v[j])) {
				used = 1;
				break;
			}
		}
		if (used) {
			BlccNode *vd = blcc_ast_new(p->c,
			    BLCC_AST_VAR_DECL, 0, opening->line,
			    opening->col);
			BlccNode *at = blcc_ast_new(p->c,
			    BLCC_AST_ARRAY_TYPE, 0, opening->line,
			    opening->col);
			BlccNode *ch = blcc_ast_new(p->c,
			    BLCC_AST_BUILTIN_TYPE, 0, opening->line,
			    opening->col);
			BlccNode *sz = blcc_ast_new(p->c,
			    BLCC_AST_INT_LIT, 0, opening->line,
			    opening->col);
			BlccNode *sl = blcc_ast_new(p->c,
			    BLCC_AST_STR_LIT, 0, opening->line,
			    opening->col);

			if (vd == 0 || at == 0 || ch == 0 || sz == 0
			    || sl == 0) {
				return 0;
			}
			ch->text = "char";
			vd->text = "__func__";
			vd->imm = 1;                         /* static */
			at->imm = 0;                         /* not fam */
			sz->text = "int";
			sz->imm = (long)strlen(fn_name) + 1;
			sl->text = fn_name;
			sl->len = strlen(fn_name);
			blcc_ast_add(p->c, at, ch);
			blcc_ast_add(p->c, at, sz);
			blcc_ast_add(p->c, vd, at);
			blcc_ast_add(p->c, vd, sl);
			if (a.n >= a.cap) {
				BlccNode **v = (BlccNode **)blcc_grow(p,
				    (void *)a.v, &a.cap, a.n + 9,
				    sizeof(BlccNode *));

				if (v == 0) {
					return 0;
				}
				a.v = v;
			}
			for (k = a.n; k > 0; k--) {
				a.v[k] = a.v[k - 1];
			}
			a.v[0] = vd;
			a.n++;
		}
	}
	compound = blcc_ast_new(p->c, BLCC_AST_COMPOUND, 0, opening->line,
	    opening->col);
	if (compound == 0) {
		return 0;
	}
	for (i = 0; i < a.n; i++) {
		blcc_ast_add(p->c, compound, a.v[i]);
	}
	return compound;
}

/* ---- _block_stmts_until_brace (W-T COMMIT-2 ownership stack) -----------
 * The era pmark law: StructDecls minted while THIS item parsed are the
 * ITEM's facts and ride IN FRONT of it inside the same braced region;
 * the outer pending window (pmark) stays untouched for the OWNER above
 * to consume. Consumes the closing '}'. */

static int block_stmts_until_brace(BlccParser *p, BlccArr *a)
{
	while (!AT_P("}")) {
		int mark = a->n;
		int pmark = p->n_pending;
		BlccNode **items = 0;
		int ni = 0, i, nf;

		if (blcc_parse_block_item(p, &items, &ni) != 0) {
			return 2;
		}
		for (i = 0; i < ni; i++) {
			if (arr_add(p, a, items[i]) == 0) {
				return 2;
			}
		}
		if (p->n_pending > pmark) {
			nf = p->n_pending - pmark;
			if (a->n + nf > a->cap) {
				BlccNode **v = (BlccNode **)blcc_grow(p,
				    (void *)a->v, &a->cap, a->n + nf + 8,
				    sizeof(BlccNode *));

				if (v == 0) {
					return 2;
				}
				a->v = v;
			}
			for (i = a->n - 1; i >= mark; i--) {
				a->v[i + nf] = a->v[i];
			}
			for (i = 0; i < nf; i++) {
				a->v[mark + i] = p->pending[pmark + i];
			}
			a->n += nf;
			p->n_pending = pmark;
		}
	}
	return sp_expect_punct(p, "}") == 0 ? 2 : 0;
}

/* ---- parse_translation_unit (file-scope asm, W-L drain, W-U bind) ------ */

int blcc_parse_tu(BlccParser *p, BlccNode **out)
{
	BlccArr decls;
	Tok *eof, *pos, *t;
	BlccNode *tu;
	long i, j;

	memset(&decls, 0, sizeof(decls));
	while (PEEK()->kind != BLCC_TOK_EOF) {
		if (ACC_P(";")) {
			continue;
		}
		t = PEEK();
		if ((t->kind == BLCC_TOK_ID || t->kind == BLCC_TOK_KW)
		    && (strcmp(t->text, "asm") == 0
		    || strcmp(t->text, "__asm__") == 0)) {
			char *buf = 0;
			size_t used = 0, cap = 0, vl = 0;
			BlccNode *ta;
			Tok *v;

			pos = NEXT();
			v = PEEK();
			if (strcmp(v->text, "volatile") == 0
			    || strcmp(v->text, "__volatile__") == 0) {
				blcc_perr(p, v, "file-scope asm cannot "
				    "be 'volatile' (gcc rc1 law, MC 126"
				    "87)");
				return 2;
			}
			if (sp_expect_punct(p, "(") == 0) {
				return 2;
			}
			for (;;) {
				Tok *st = PEEK();
				char *piece, *nb;

				if (st->kind != BLCC_TOK_STR) {
					blcc_perr(p, st, "file-scope asm "
					    "takes exactly string "
					    "literals \xe2\x80\x94 "
					    "operands/expressions are "
					    "gcc rc1 here (MC 12687)");
					return 2;
				}
				piece = blcc_lex_str_value(p->c, st, &vl);
				if (piece == 0) {
					piece = (char *)st->text;
					vl = st->len;
				}
				if (used + vl + 1 > cap) {
					size_t nc = cap ? cap * 2 : 128;

					while (used + vl + 1 > nc) {
						nc *= 2;
					}
					nb = (char *)blcc_arena_alloc(
					    &p->c->arena, nc);
					if (nb == 0) {
						return 2;
					}
					if (buf != 0) {
						strncpy(nb, buf, used);
					}
					nb[used] = '\0';
					buf = nb;
					cap = nc;
				}
				strncpy(buf + used, piece, vl);
				used += vl;
				buf[used] = '\0';
				NEXT();
				if (!ACC_P(",")) {
					break;
				}
			}
			if (sp_expect_punct(p, ")") == 0) {
				return 2;
			}
			if (sp_expect_punct(p, ";") == 0) {
				return 2;
			}
			ta = blcc_ast_new(p->c, BLCC_AST_TOP_ASM, 0,
			    pos->line, pos->col);
			if (ta == 0) {
				return 2;
			}
			ta->text = buf != 0 ? buf : "";
			ta->len = used;
			if (arr_add(p, &decls, ta) == 0) {
				return 2;
			}
			continue;
		}
		if (blcc_starts_decl(p)) {
			BlccNode **arr = 0;
			int na = 0;

			if (blcc_parse_decl(p, 1, &arr, &na) != 0) {
				return 2;
			}
			for (j = 0; j < na; j++) {
				if (arr_add(p, &decls, arr[j]) == 0) {
					return 2;
				}
			}
			continue;
		}
		blcc_perr(p, PEEK(), "expected a top-level declaration");
		return 2;
	}
	for (i = 0; i < p->n_pending; i++) {
		if (arr_add(p, &decls, p->pending[i]) == 0) {
			return 2;
		}
	}
	p->n_pending = 0;
	for (i = 0; i < p->n_ext_refs; i++) {
		if (blcc_lookup(p, p->ext_refs[i].name) != 0) {
			continue;
		}
		{
			BlccNode *vd = blcc_ast_new(p->c,
			    BLCC_AST_VAR_DECL, 0, p->ext_refs[i].line,
			    p->ext_refs[i].col);

			if (vd == 0) {
				return 2;
			}
			vd->text = p->ext_refs[i].name;
			vd->imm = 2;                       /* is_extern */
			blcc_ast_add(p->c, vd, p->ext_refs[i].ty);
			if (arr_add(p, &decls, vd) == 0) {
				return 2;
			}
			blcc_define(p, p->ext_refs[i].name, BLCC_SYM_VAR,
			    p->ext_refs[i].ty, 0, 0, 0);
		}
	}
	p->n_ext_refs = 0;
	eof = PEEK();
	tu = blcc_ast_new(p->c, BLCC_AST_TRANSLATION_UNIT, 0, eof->line,
	    eof->col);
	if (tu == 0) {
		return 2;
	}
	for (i = 0; i < decls.n; i++) {
		blcc_ast_add(p->c, tu, decls.v[i]);
	}
	*out = tu;
	return 0;
}

/* ---- parse_block_item / parse_compound --------------------------------- */

int blcc_parse_block_item(BlccParser *p, BlccNode ***out, int *n_out)
{
	if (blcc_starts_decl(p)) {
		return blcc_parse_decl(p, 0, out, n_out);
	}
	{
		BlccNode *stmt = parse_statement(p);
		BlccNode **arr;

		if (stmt == 0) {
			return 2;
		}
		arr = (BlccNode **)blcc_arena_alloc(&p->c->arena,
		    sizeof(BlccNode *));
		if (arr == 0) {
			return 2;
		}
		arr[0] = stmt;
		*out = arr;
		*n_out = 1;
		return 0;
	}
}

static BlccNode *parse_compound(BlccParser *p)
{
	Tok *opening = sp_expect_punct(p, "{");
	BlccArr a;
	BlccNode *compound;
	long i;

	if (opening == 0) {
		return 0;
	}
	if (blcc_block_push(p) == 0) {
		return 0;
	}
	memset(&a, 0, sizeof(a));
	if (block_stmts_until_brace(p, &a) != 0) {
		return 0;
	}
	blcc_block_pop(p);
	compound = blcc_ast_new(p->c, BLCC_AST_COMPOUND, 0, opening->line,
	    opening->col);
	if (compound == 0) {
		return 0;
	}
	for (i = 0; i < a.n; i++) {
		blcc_ast_add(p->c, compound, a.v[i]);
	}
	return compound;
}

/* ---- the switch family -------------------------------------------------- */

typedef struct BlccLbl {
	int kind;              /* 0 case, 1 range, 2 default */
	long lo, hi;
	Tok *tok;
} BlccLbl;

static BlccNode *wrap_case(BlccParser *p, BlccLbl *l, BlccNode *stmt)
{
	BlccNode *n;

	if (l->kind == 0) {
		n = blcc_ast_new(p->c, BLCC_AST_CASE, 0, l->tok->line,
		    l->tok->col);
		if (n != 0) {
			n->imm = l->lo;
		}
	} else if (l->kind == 1) {
		BlccNode *hi = blcc_ast_new(p->c, BLCC_AST_INT_LIT, 0,
		    l->tok->line, l->tok->col);

		n = blcc_ast_new(p->c, BLCC_AST_CASE_RANGE, 0,
		    l->tok->line, l->tok->col);
		if (n == 0 || hi == 0) {
			return 0;
		}
		hi->imm = l->hi;             /* HIDDEN kid[0]: the serializer
		                              * prints both bounds inline,
		                              * era payload law */
		n->imm = l->lo;
		blcc_ast_add(p->c, n, hi);
	} else {
		n = blcc_ast_new(p->c, BLCC_AST_DEFAULT, 0, l->tok->line,
		    l->tok->col);
	}
	if (n != 0 && stmt != 0) {
		blcc_ast_add(p->c, n, stmt);
	}
	return n;
}

/* the CASE_RANGE body kid: after the hidden hi, when present. */
static BlccNode *range_body(BlccNode *s)
{
	return s->n_kids > 1 ? s->kids[1] : 0;
}

static int parse_case_arm(BlccParser *p, BlccLbl *l)
{
	l->tok = NEXT();                                   /* 'case' */
	if (blcc_parse_int_constant(p, "'case' label needs an integer "
	    "constant (\xc2\xa7" "4)", &l->lo) == 0) {
		return -1;
	}
	l->lo = to_control(p, l->lo);
	if (ACC_P("...")) {
		if (blcc_parse_int_constant(p, "'case' range bound needs "
	    "an integer constant (\xc2\xa7" "4b)", &l->hi) == 0) {
			return -1;
		}
		l->hi = to_control(p, l->hi);
		if (sp_expect_punct(p, ":") == 0) {
			return -1;
		}
		l->kind = 1;
		return 0;
	}
	if (sp_expect_punct(p, ":") == 0) {
		return -1;
	}
	l->kind = 0;
	return 0;
}

static void sema_node(BlccParser *p, BlccNode *n, const char *found,
                      const char *msg)
{
	blcc_diag(p->c, "sema", p->path, n->line, n->col, found, "%s", msg);
}

/* era _check_case_labels (§2.5 dup/overlap RULES, M37; oracle-worded
 * gcc 11.4). The stack-walk order IS the diagnostic order; the
 * inner-Switch skip makes each switch's labels its own business. */
static int check_case_labels(BlccParser *p, BlccArr *stmts)
{
	BlccArr stack;
	long seen[512];
	int n_seen = 0;
	struct { long lo, hi; } spans[512];
	int n_spans = 0;
	int has_default = 0;
	long i;

	memset(&stack, 0, sizeof(stack));
	for (i = 0; i < stmts->n; i++) {
		if (arr_add(p, &stack, stmts->v[i]) == 0) {
			return 2;
		}
	}
	while (stack.n > 0) {
		BlccNode *s = stack.v[--stack.n];
		BlccNode *inner = 0;

		if (s->kind == BLCC_AST_SWITCH) {
			continue;             /* inner switch: own labels */
		}
		if (s->kind == BLCC_AST_CASE) {
			long v = s->imm, k;
			int dup = 0;

			for (k = 0; k < n_seen; k++) {
				if (seen[k] == v) {
					dup = 1;
					break;
				}
			}
			if (dup) {
				sema_node(p, s, sp_dec(p, v),
				    blcc_msg(p, "'duplicate case' label "
				    "value ", sp_dec(p, v),
				    " in one switch (\xc2\xa7" "4)"));
				return 2;
			}
			if (n_seen < 512) {
				seen[n_seen++] = v;
			}
			for (k = 0; k < n_spans; k++) {
				if (spans[k].lo <= v && v <= spans[k].hi) {
					const char *pre = blcc_msg(p,
					    "'duplicate (or "
					    "overlapping) case' value ",
					    sp_dec(p, v),
					    " lies in an earlier case "
					    "range (");
					const char *mid = blcc_msg(p,
					    sp_dec(p, spans[k].lo),
					    " ... ", sp_dec(p,
					    spans[k].hi));
					const char *post = blcc_msg(p,
					    ") (\xc2\xa7" "2.5)", 0, 0);

					sema_node(p, s,
					    "duplicate (or overlapping) "
					    "case value",
					    blcc_msg(p, pre, mid, post));
					return 2;
				}
			}
		} else if (s->kind == BLCC_AST_CASE_RANGE) {
			long lo = s->imm, hi = s->kids[0]->imm, k;

			for (k = 0; k < n_seen; k++) {
				if (lo <= seen[k] && seen[k] <= hi) {
					sema_node(p, s,
					    "duplicate (or overlapping) "
					    "case value",
					    blcc_msg(p,
					    "'duplicate (or "
					    "overlapping) case' value ",
					    sp_dec(p, seen[k]),
					    " in one switch "
					    "(\xc2\xa7" "2.5)"));
					return 2;
				}
			}
			if (lo <= hi) {
				for (k = 0; k < n_spans; k++) {
					if (spans[k].lo <= hi
					    && lo <= spans[k].hi) {
						const char *pre =
						    blcc_msg(p,
						    "'duplicate (or "
						    "overlapping) case' "
						    "range ",
						    sp_dec(p, lo),
						    " ... ");
						const char *mid =
						    blcc_msg(p,
						    sp_dec(p, hi),
						    " overlaps ",
						    sp_dec(p,
						    spans[k].lo));
						const char *post =
						    blcc_msg(p,
						    " ... ",
						    sp_dec(p,
						    spans[k].hi),
						    " (\xc2\xa7" "2.5)");

						sema_node(p, s,
						    "duplicate (or "
						    "overlapping) case "
						    "value", blcc_msg(p,
						    pre, mid, post));
						return 2;
					}
				}
				if (n_spans < 512) {
					spans[n_spans].lo = lo;
					spans[n_spans].hi = hi;
					n_spans++;
				}
			}
		} else if (s->kind == BLCC_AST_DEFAULT) {
			if (has_default) {
				sema_node(p, s, "default",
				    "'default' appears more than once in "
				    "one switch (\xc2\xa7" "4)");
				return 2;
			}
			has_default = 1;
		}
		if (s->kind == BLCC_AST_COMPOUND) {
			for (i = 0; i < s->n_kids; i++) {
				if (arr_add(p, &stack, s->kids[i]) == 0) {
					return 2;
				}
			}
		} else if (s->kind == BLCC_AST_CASE
		    || s->kind == BLCC_AST_DEFAULT
		    || s->kind == BLCC_AST_LABEL) {
			inner = s->n_kids > 0 ? s->kids[0] : 0;
		} else if (s->kind == BLCC_AST_CASE_RANGE) {
			inner = range_body(s);
		} else if (s->kind == BLCC_AST_IF) {
			if (arr_add(p, &stack, s->kids[1]) == 0) {
				return 2;
			}
			if (s->n_kids > 2
			    && arr_add(p, &stack, s->kids[2]) == 0) {
				return 2;
			}
		} else if (s->kind == BLCC_AST_WHILE
		    || s->kind == BLCC_AST_FOR) {
			if (arr_add(p, &stack, s->kids[s->n_kids - 1])
			    == 0) {
				return 2;
			}
		} else if (s->kind == BLCC_AST_DO_WHILE) {
			if (arr_add(p, &stack, s->kids[0]) == 0) {
				return 2;
			}
		}
		if (inner != 0 && arr_add(p, &stack, inner) == 0) {
			return 2;
		}
	}
	return 0;
}

static BlccNode *parse_switch(BlccParser *p)
{
	Tok *t = sp_acc_kw(p, "switch");
	BlccNode *control;
	BlccArr stmts;
	BlccLbl *labels = 0;
	int n_lbl = 0, cap_lbl = 0;
	BlccNode *sw;
	long i, j;

	if (t == 0 || sp_expect_punct(p, "(") == 0) {
		return 0;
	}
	control = s_comma(p);
	if (control == 0 || sp_expect_punct(p, ")") == 0
	    || sp_expect_punct(p, "{") == 0) {
		return 0;
	}
	p->switch_depth++;
	{
		long w = 0;
		int sg = 0;

		if (!switch_label_width(p, control, &w, &sg)) {
			w = 0;                          /* era None slot */
		}
		if (case_w_push(p, w, sg) == 0) {
			return 0;
		}
	}
	memset(&stmts, 0, sizeof(stmts));
	while (!AT_P("}") && PEEK()->kind != BLCC_TOK_EOF) {
		BlccLbl l;

		l.kind = -1;
		if (sp_at_kw(p, "case")) {
			if (parse_case_arm(p, &l) != 0) {
				return 0;
			}
		} else if (sp_at_kw(p, "default")) {
			l.kind = 2;
			l.tok = NEXT();
			if (sp_expect_punct(p, ":") == 0) {
				return 0;
			}
		} else {
			BlccNode *stmt = parse_statement(p);

			if (stmt == 0) {
				return 0;
			}
			for (j = n_lbl - 1; j >= 0; j--) {
				stmt = wrap_case(p, &labels[j], stmt);
				if (stmt == 0) {
					return 0;
				}
			}
			n_lbl = 0;
			if (arr_add(p, &stmts, stmt) == 0) {
				return 0;
			}
			continue;
		}
		if (n_lbl >= cap_lbl) {
			void *v = blcc_grow(p, (void *)labels, &cap_lbl,
			    n_lbl + 9, sizeof(BlccLbl));

			if (v == 0) {
				return 0;
			}
			labels = (BlccLbl *)v;
		}
		labels[n_lbl++] = l;
		p->ft_run = 0;              /* W-K F-1: a label resets */
	}
	for (j = 0; j < n_lbl; j++) {
		BlccNode *arm = wrap_case(p, &labels[j], 0);

		if (arm == 0 || arr_add(p, &stmts, arm) == 0) {
			return 0;
		}
	}
	if (sp_expect_punct(p, "}") == 0) {
		return 0;
	}
	p->switch_depth--;
	p->n_case_w--;
	if (check_case_labels(p, &stmts) != 0) {
		return 0;
	}
	sw = blcc_ast_new(p->c, BLCC_AST_SWITCH, 0, t->line, t->col);
	if (sw == 0) {
		return 0;
	}
	blcc_ast_add(p->c, sw, control);
	for (i = 0; i < stmts.n; i++) {
		blcc_ast_add(p->c, sw, stmts.v[i]);
	}
	return sw;
}

static BlccNode *parse_nested_label(BlccParser *p)
{
	Tok *t = PEEK();
	BlccLbl l;

	if (p->switch_depth == 0) {
		blcc_sema_tok(p, t, blcc_msg(p, "'", t->text,
		    "' label outside a 'switch' is not in the subset "
		    "(\xc2\xa7" "4)"));
		return 0;
	}
	if (strcmp(t->text, "case") == 0) {
		BlccNode *stmt;

		if (parse_case_arm(p, &l) != 0) {
			return 0;
		}
		stmt = parse_statement(p);
		if (stmt == 0) {
			return 0;
		}
		return wrap_case(p, &l, stmt);
	}
	l.kind = 2;
	l.tok = t;
	NEXT();
	if (sp_expect_punct(p, ":") == 0) {
		return 0;
	}
	{
		BlccNode *stmt = parse_statement(p);

		if (stmt == 0) {
			return 0;
		}
		return wrap_case(p, &l, stmt);
	}
}

static BlccNode *parse_label_decl(BlccParser *p)
{
	Tok *t = sp_acc_kw(p, "__label__");
	BlccNode *nd;

	if (t == 0) {
		return 0;
	}
	nd = blcc_ast_new(p->c, BLCC_AST_LABEL_DECL, 0, t->line, t->col);
	if (nd == 0) {
		return 0;
	}
	for (;;) {
		Tok *id = sp_expect_id(p);
		BlccNode *w;

		if (id == 0) {
			return 0;
		}
		w = blcc_ast_new(p->c, BLCC_AST_IDENT, 0, id->line,
		    id->col);
		if (w == 0) {
			return 0;
		}
		w->text = blcc_tokname(p, id);
		blcc_ast_add(p->c, nd, w);
		if (!ACC_P(",")) {
			break;
		}
	}
	if (sp_expect_punct(p, ";") == 0) {
		return 0;
	}
	return nd;
}

/* ---- parse_statement ----------------------------------------------------- */

static int parse_control_head(BlccParser *p, const char *kw, Tok **t,
                              BlccNode **cond)
{
	*t = sp_acc_kw(p, kw);
	if (*t == 0 || sp_expect_punct(p, "(") == 0) {
		return 2;
	}
	*cond = s_comma(p);
	if (*cond == 0 || sp_expect_punct(p, ")") == 0) {
		return 2;
	}
	return 0;
}

static BlccNode *parse_if(BlccParser *p)
{
	Tok *t;
	BlccNode *cond, *then, *orelse = 0, *n;

	if (parse_control_head(p, "if", &t, &cond) != 0) {
		return 0;
	}
	then = parse_statement(p);
	if (then == 0) {
		return 0;
	}
	if (sp_acc_kw(p, "else")) {
		orelse = parse_statement(p);
		if (orelse == 0) {
			return 0;
		}
	}
	n = blcc_ast_new(p->c, BLCC_AST_IF, 0, t->line, t->col);
	if (n == 0) {
		return 0;
	}
	blcc_ast_add(p->c, n, cond);
	blcc_ast_add(p->c, n, then);
	if (orelse != 0) {
		blcc_ast_add(p->c, n, orelse);
	}
	return n;
}

static BlccNode *parse_while(BlccParser *p)
{
	Tok *t;
	BlccNode *cond, *body, *n;

	if (parse_control_head(p, "while", &t, &cond) != 0) {
		return 0;
	}
	body = parse_statement(p);
	if (body == 0) {
		return 0;
	}
	n = blcc_ast_new(p->c, BLCC_AST_WHILE, 0, t->line, t->col);
	if (n == 0) {
		return 0;
	}
	blcc_ast_add(p->c, n, cond);
	blcc_ast_add(p->c, n, body);
	return n;
}

static BlccNode *parse_do_while(BlccParser *p)
{
	Tok *t = sp_acc_kw(p, "do");
	BlccNode *body, *cond, *n;

	if (t == 0) {
		return 0;
	}
	body = parse_statement(p);
	if (body == 0) {
		return 0;
	}
	if (!sp_acc_kw(p, "while")) {
		blcc_perr(p, PEEK(), "expected 'while' after 'do' body");
		return 0;
	}
	if (sp_expect_punct(p, "(") == 0) {
		return 0;
	}
	cond = s_comma(p);
	if (cond == 0 || sp_expect_punct(p, ")") == 0
	    || sp_expect_punct(p, ";") == 0) {
		return 0;
	}
	n = blcc_ast_new(p->c, BLCC_AST_DO_WHILE, 0, t->line, t->col);
	if (n == 0) {
		return 0;
	}
	blcc_ast_add(p->c, n, body);
	blcc_ast_add(p->c, n, cond);
	return n;
}

static BlccNode *parse_for(BlccParser *p)
{
	Tok *t = sp_acc_kw(p, "for");
	BlccNode *init = 0, *cond = 0, *step = 0, *body, *n;

	if (t == 0 || sp_expect_punct(p, "(") == 0) {
		return 0;
	}
	if (AT_P(";")) {
		NEXT();
	} else if (blcc_starts_decl(p)) {
		BlccNode **arr = 0;
		int na = 0;

		if (blcc_parse_decl(p, 0, &arr, &na) != 0) {
			return 0;
		}
		if (na != 1 || arr[0]->kind != BLCC_AST_VAR_DECL) {
			blcc_sema_f(p, PEEK(), "declaration",
			    "'for' init must be a single simple "
			    "declaration (\xc2\xa7" "5)");
			return 0;
		}
		init = arr[0];
	} else {
		BlccNode *expr = s_comma(p);

		if (expr == 0) {
			return 0;
		}
		if (sp_expect_punct(p, ";") == 0) {
			return 0;
		}
		init = blcc_ast_new(p->c, BLCC_AST_EXPR_STMT, 0,
		    expr->line, expr->col);
		if (init == 0) {
			return 0;
		}
		blcc_ast_add(p->c, init, expr);
	}
	if (!AT_P(";")) {
		cond = s_comma(p);
		if (cond == 0) {
			return 0;
		}
	}
	if (sp_expect_punct(p, ";") == 0) {
		return 0;
	}
	if (!AT_P(")")) {
		step = s_comma(p);
		if (step == 0) {
			return 0;
		}
	}
	if (sp_expect_punct(p, ")") == 0) {
		return 0;
	}
	body = parse_statement(p);
	if (body == 0) {
		return 0;
	}
	n = blcc_ast_new(p->c, BLCC_AST_FOR, 0, t->line, t->col);
	if (n == 0) {
		return 0;
	}
	if (init != 0) {
		blcc_ast_add(p->c, n, init);
	}
	if (cond != 0) {
		blcc_ast_add(p->c, n, cond);
	}
	if (step != 0) {
		blcc_ast_add(p->c, n, step);
	}
	blcc_ast_add(p->c, n, body);
	return n;
}

static BlccNode *parse_statement(BlccParser *p)
{
	Tok *t = PEEK();
	int ft_prev = p->ft_run;

	p->ft_run = 0;
	if (t->kind == BLCC_TOK_KW) {
		BlccNode *st;

		if (strcmp(t->text, "if") == 0) {
			st = parse_if(p);
		} else if (strcmp(t->text, "while") == 0) {
			st = parse_while(p);
		} else if (strcmp(t->text, "do") == 0) {
			st = parse_do_while(p);
		} else if (strcmp(t->text, "for") == 0) {
			st = parse_for(p);
		} else if (strcmp(t->text, "switch") == 0) {
			st = parse_switch(p);
		} else if (strcmp(t->text, "case") == 0
		    || strcmp(t->text, "default") == 0) {
			st = parse_nested_label(p);
		} else if (strcmp(t->text, "__label__") == 0) {
			st = parse_label_decl(p);
		} else if (strcmp(t->text, "goto") == 0) {
			NEXT();
			if (AT_P("*")) {
				BlccNode *tgt;

				NEXT();
				tgt = s_comma(p);
				st = 0;
				if (tgt != 0
				    && sp_expect_punct(p, ";") != 0) {
					st = blcc_ast_new(p->c,
					    BLCC_AST_COMPUTED_GOTO, 0,
					    t->line, t->col);
					if (st != 0) {
						blcc_ast_add(p->c, st,
						    tgt);
					}
				}
				return st;   /* a handler shape: reset */
			}
			{
				Tok *lt = sp_expect_id(p);

				st = 0;
				if (lt != 0 && sp_expect_punct(p, ";")
				    != 0) {
					st = blcc_ast_new(p->c,
					    BLCC_AST_GOTO, 0, t->line,
					    t->col);
					if (st != 0) {
						st->text = blcc_tokname(p,
						    lt);
					}
				}
				return st;
			}
		} else if (strcmp(t->text, "break") == 0
		    || strcmp(t->text, "continue") == 0) {
			NEXT();
			st = 0;
			if (sp_expect_punct(p, ";") != 0) {
				st = blcc_ast_new(p->c,
				    t->text[0] == 'b' ? BLCC_AST_BREAK
				    : BLCC_AST_CONTINUE, 0, t->line,
				    t->col);
			}
			return st;
		} else if (strcmp(t->text, "return") == 0) {
			BlccNode *value = 0;

			NEXT();
			st = 0;
			if (!AT_P(";")) {
				value = s_comma(p);
				if (value == 0) {
					return 0;
				}
			}
			if (sp_expect_punct(p, ";") != 0) {
				st = blcc_ast_new(p->c,
				    BLCC_AST_RETURN, 0, t->line, t->col);
				if (st != 0 && value != 0) {
					blcc_ast_add(p->c, st, value);
				}
			}
			return st;
		} else if (strcmp(t->text, "_Static_assert") == 0) {
			st = 0;
			if (blcc_parse_static_assert(p) == 0) {
				st = blcc_ast_new(p->c,
				    BLCC_AST_EXPR_STMT, 0, t->line,
				    t->col);
			}
			return st;
		} else if (blcc_starts_decl(p)) {
			/* the attr-declaration door (W-J): snapshot, skip
			 * the runs; a bare `;` is the shipped empty stmt
			 * (the F-1 law decides FT); a REAL declaration
			 * restores the cursor and answers the shipped
			 * wall VERBATIM (the W-H guard class). */
			if (blcc_at_attr(p) || blcc_at_extension(p)) {
				int saved = p->s.i;
				BlccAttrSink sink;
				int law;
				Tok *pos;

				memset(&sink, 0, sizeof(sink));
				if (blcc_skip_gnu_attrs(p, &sink) == 0) {
					return 0;
				}
				if (AT_P(";")) {
					law = blcc_attr_decl_law(p,
					    &sink, 0, t, ft_prev);
					if (law < 0) {
						return 0;
					}
					p->ft_run = law;
					pos = NEXT();
					return blcc_ast_new(p->c,
					    BLCC_AST_EXPR_STMT, 0,
					    pos->line, pos->col);
				}
				p->s.i = saved;
			}
			blcc_perr(p, t, "'declaration' in an unbraced "
			    "statement \xe2\x80\x94 use a '{ ... }' "
			    "block");
			return 0;
		} else {
			/* an unhandled keyword (the asm family — T7b
			 * owns the arm): era falls through the starts_decl
			 * test into the SAME wall. */
			blcc_perr(p, t, "'declaration' in an unbraced "
			    "statement \xe2\x80\x94 use a '{ ... }' "
			    "block");
			return 0;
		}
		if (st != 0) {
			p->ft_run = 0;       /* a real statement resets */
		}
		return st;
	}
	if (t->kind == BLCC_TOK_ID) {
		Tok *nx = PEEK1();

		if (nx->kind == BLCC_TOK_PUNCT
		    && strcmp(nx->text, ":") == 0) {
			BlccNode *stmt, *n;

			NEXT();
			NEXT();
			p->ft_run = 0;           /* a label resets (ftc10) */
			stmt = parse_statement(p);
			if (stmt == 0) {
				return 0;
			}
			n = blcc_ast_new(p->c, BLCC_AST_LABEL, 0,
			    t->line, t->col);
			if (n == 0) {
				return 0;
			}
			n->text = blcc_tokname(p, t);
			blcc_ast_add(p->c, n, stmt);
			return n;
		}
	}
	if (t->kind == BLCC_TOK_PUNCT && strcmp(t->text, "{") == 0) {
		BlccNode *cmp;
		long i;

		p->ft_run = ft_prev;      /* compound ENTRY is transparent */
		cmp = parse_compound(p);
		if (cmp == 0) {
			return 0;
		}
		for (i = 0; i < cmp->n_kids; i++) {
			BlccNode *sx = cmp->kids[i];

			if (!(sx->kind == BLCC_AST_EXPR_STMT
			    && sx->n_kids == 0)) {
				p->ft_run = 0;       /* a REAL item */
				break;
			}
		}
		return cmp;
	}
	if (AT_P(";")) {
		Tok *pos = NEXT();

		p->ft_run = ft_prev;        /* empty stmt: NO reset (ftc9) */
		return blcc_ast_new(p->c, BLCC_AST_EXPR_STMT, 0, pos->line,
		    pos->col);
	}
	{
		BlccNode *expr = s_comma(p);
		BlccNode *n;

		if (expr == 0) {
			return 0;
		}
		if (sp_expect_punct(p, ";") == 0) {
			return 0;
		}
		n = blcc_ast_new(p->c, BLCC_AST_EXPR_STMT, 0, expr->line,
		    expr->col);
		if (n == 0) {
			return 0;
		}
		blcc_ast_add(p->c, n, expr);
		return n;
	}
}

/* ---- parse_stmt_expr host (the T5b carry-over, era parse_stmt_expr) ----
 * CALLED FROM the expression half (the `({` primary): the cursor law is
 * the same sync pull/push the decl face uses — the expr stream is AHEAD
 * of p->s at entry, and the work runs statement-face (block items,
 * scopes), so PULL first and hand the advanced cursor BACK on every
 * exit. */

static BlccNode *stmt_expr_inner(BlccParser *p, const Tok *open)
{
	BlccArr a;
	BlccNode *se, *value = 0;

	if (sp_expect_punct(p, "{") == 0) {
		return 0;
	}
	if (blcc_block_push(p) == 0) {
		return 0;
	}
	memset(&a, 0, sizeof(a));
	while (!AT_P("}")) {
		BlccNode **items = 0;
		int ni = 0, i;

		if (PEEK()->kind == BLCC_TOK_EOF) {
			blcc_perr(p, open, "unterminated statement "
			    "expression");
			return 0;
		}
		if (blcc_parse_block_item(p, &items, &ni) != 0) {
			return 0;
		}
		for (i = 0; i < ni; i++) {
			if (arr_add(p, &a, items[i]) == 0) {
				return 0;
			}
		}
	}
	blcc_block_pop(p);
	if (sp_expect_punct(p, "}") == 0 || sp_expect_punct(p, ")") == 0) {
		return 0;
	}
	if (a.n > 0) {
		BlccNode *cur = a.v[a.n - 1];
		BlccNode *chain[64];
		int n_chain = 0;

		while (cur != 0 && cur->kind == BLCC_AST_LABEL
		    && n_chain < 64) {
			chain[n_chain++] = cur;
			cur = cur->kids[0];
		}
		if (cur != 0 && cur->kind == BLCC_AST_EXPR_STMT
		    && cur->n_kids > 0) {
			BlccNode *tail;
			int k;

			value = cur->kids[0];
			tail = blcc_ast_new(p->c, BLCC_AST_EXPR_STMT, 0,
			    cur->line, cur->col);
			if (tail == 0) {
				return 0;
			}
			for (k = n_chain - 1; k >= 0; k--) {
				BlccNode *lab = blcc_ast_new(p->c,
				    BLCC_AST_LABEL, 0, chain[k]->line,
				    chain[k]->col);

				if (lab == 0) {
					return 0;
				}
				lab->text = chain[k]->text;
				blcc_ast_add(p->c, lab, tail);
				tail = lab;
			}
			a.v[a.n - 1] = tail;
		}
	}
	se = blcc_ast_new(p->c, BLCC_AST_STMT_EXPR, 0, open->line,
	    open->col);
	if (se == 0) {
		return 0;
	}
	{
		long i;

		for (i = 0; i < a.n; i++) {
			blcc_ast_add(p->c, se, a.v[i]);
		}
	}
	if (value != 0) {
		blcc_ast_add(p->c, se, value);
		se->imm |= 1;                  /* has_value: LAST kid hides */
	}
	return se;
}

BlccNode *blcc_stmt_expr_host(void *ud, const Tok *open)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *r;

	p->s = p->expr.s;                  /* the expr half is AHEAD */
	r = stmt_expr_inner(p, open);
	p->expr.s = p->s;                  /* hand the cursor back */
	return r;
}
