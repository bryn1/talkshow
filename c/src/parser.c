/*
 * reason: parser-core state face (parser_core.py slice A); SCHEDULED to
 * split with the lead's post-T5 hygiene sweep (expr_parser.c precedent).
 * c/src/parser.c — the era Parser's STATE + LAWS (M8 T5c, MC 13792 card
 * 13834): the scope stack and the §6 builtin guard at the ONE define
 * home, lookup/is_typename/callable_known, the tag-identity namespaces
 * (M4 W-Q), the fn re-declaration ledger (M4 W3 _skey/_ikey law), the
 * _csize/_calign parse-side layout MIRROR (the initializer normalizer
 * reads slot COMPLETENESS through it; the corpus bitfield/packed shapes
 * ride the same arms byte-exactly), the packed-enum registry, the
 * literal-only fold host, and the §2.7 seeds. §4.9: no libc include —
 * the few usable names are externed below (the expr_parser.c idiom);
 * arena-only; §8 sentences compose through blcc_msg (arena concat;
 * blcc_diag expands %s only). Declarators/attrs/initializers:
 * parser_decl.c.
 */
#include "blcc/parser.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);

/* ---- §8 raise faces (era _sema / _parse_err: emit + propagate 0) -------- */

/* One sentence built from up to three parts (arena). */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c)
{
	size_t la = a ? strlen(a) : 0, lb = b ? strlen(b) : 0;
	size_t lc = c ? strlen(c) : 0;
	char *d = blcc_arena_alloc(&p->c->arena, la + lb + lc + 1);

	if (d == 0) {
		return 0;
	}
	if (la) {
		strncpy(d, a, la);
	}
	if (lb) {
		strncpy(d + la, b, lb);
	}
	if (lc) {
		strncpy(d + la + lb, c, lc);
	}
	d[la + lb + lc] = '\0';
	return d;
}

void blcc_perr(BlccParser *p, const Tok *t, const char *msg)
{
	blcc_diag(p->c, "parse", p->path, t->line, t->col, t->text, "%s",
	    msg);
}

void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post)
{
	blcc_perr(p, t, blcc_msg(p, pre, nm, post));
}

/* era _sema: found defaults to the token text. */
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg)
{
	blcc_diag(p->c, "sema", p->path, t->line, t->col, t->text, "%s", msg);
}

void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post)
{
	blcc_sema_tok(p, t, blcc_msg(p, pre, nm, post));
}

/* The explicit-found arms (era _sema(pos, msg, found)): the found face
 * rides the member/param name or a fixed word. */
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg)
{
	blcc_diag(p->c, "sema", p->path, t->line, t->col, found, "%s", msg);
}

void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post)
{
	blcc_sema_f(p, t, found, blcc_msg(p, pre, nm, post));
}

/* ---- arena helpers ------------------------------------------------------ */

const char *blcc_astr(BlccParser *p, const char *s)
{
	size_t l = strlen(s);

	return blcc_arena_strdup(&p->c->arena, s, l);
}

const char *blcc_tokname(BlccParser *p, const Tok *t)
{
	char *d = blcc_arena_alloc(&p->c->arena, t->len + 1);

	if (d == 0) {
		return 0;
	}
	strncpy(d, t->text, t->len);
	d[t->len] = '\0';
	return d;
}

/* __attribute__ names match after underscore-strip (text.strip("_")). */
const char *blcc_strip_us(BlccParser *p, const char *text)
{
	size_t l = strlen(text), a = 0, b = l, i;
	char *d;

	while (a < l && text[a] == '_') {
		a++;
	}
	while (b > a && text[b - 1] == '_') {
		b--;
	}
	d = blcc_arena_alloc(&p->c->arena, b - a + 1);
	if (d == 0) {
		return 0;
	}
	for (i = a; i < b; i++) {
		d[i - a] = text[i];
	}
	d[b - a] = '\0';
	return d;
}

void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz)
{
	int newcap = *cap ? *cap : 8;
	char *np;
	const char *old = (const char *)ptr;
	size_t bytes, i;

	while (newcap < need) {
		newcap *= 2;
	}
	if (newcap == *cap) {
		return ptr;
	}
	np = blcc_arena_alloc(&p->c->arena, (size_t)newcap * esz);
	if (np == 0) {
		return 0;
	}
	if (ptr != 0 && *cap > 0) {
		/* raw byte copy: the arrays hold STRUCTS (pointer words
		 * contain NUL bytes — a strncpy would truncate; §4.9
		 * stays memcpy-free, the loop is the idiom). */
		bytes = (size_t)(*cap) * esz;
		for (i = 0; i < bytes; i++) {
			np[i] = old[i];
		}
	}
	*cap = newcap;
	return np;
}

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
	BlccScope *sc = blcc_cur_scope(p);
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

/* ---- tag namespaces (M4 W-Q) -------------------------------------------- */

/* "%s#blk@%s:%d#%d" minted identity (block-scope shadow). */
static const char *mint_blk(BlccParser *p, const char *name, const Tok *t)
{
	const char *mid = "#blk@";
	char ln[24], cnt[24], *s;
	const char *tail;
	size_t k = 0;
	int i, j;

	/* long -> decimal by hand (no libc). */
	{
		long v = t->line;
		char tmp[20];
		int m = 0;

		i = 0;
		if (v < 0) {
			ln[i++] = '-';
			v = -v;
		}
		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		while (m > 0) {
			ln[i++] = tmp[--m];
		}
		ln[i] = '\0';
	}
	p->blk_tag_n++;
	{
		long v = p->blk_tag_n;
		char tmp[20];
		int m = 0;

		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		j = 0;
		while (m > 0) {
			cnt[j++] = tmp[--m];
		}
		cnt[j] = '\0';
	}
	s = blcc_msg(p, blcc_msg(p, blcc_msg(p, name, mid, p->path), ":",
	    ln), 0, 0);
	tail = blcc_msg(p, "#", cnt, 0);
	return blcc_msg(p, s, tail, 0);
}

/* Anon tag: "<anon@%s:%d#%d>" (T+7 uniqueness law). */
const char *blcc_mint_anon(BlccParser *p, const Tok *t)
{
	char ln[24];
	int i = 0, m = 0;
	char tmp[20];
	long v = t->line;
	const char *pre;

	if (v < 0) {
		ln[i++] = '-';
		v = -v;
	}
	while (1) {
		tmp[m++] = (char)('0' + v % 10);
		v /= 10;
		if (v == 0) {
			break;
		}
	}
	while (m > 0) {
		ln[i++] = tmp[--m];
	}
	ln[i] = '\0';
	p->anon_n++;
	{
		char cnt[24];
		long w = p->anon_n;
		int c = 0, q = 0;

		while (1) {
			tmp[q++] = (char)('0' + w % 10);
			w /= 10;
			if (w == 0) {
				break;
			}
		}
		while (q > 0) {
			cnt[c++] = tmp[--q];
		}
		cnt[c] = '\0';
		pre = blcc_msg(p, "<anon@", p->path, 0);
		pre = blcc_msg(p, pre, ":", 0);
		pre = blcc_msg(p, pre, ln, 0);
		pre = blcc_msg(p, pre, "#", 0);
		return blcc_msg(p, pre, cnt, ">");
	}
}

static const char *tag_file_find(BlccParser *p, const char *name)
{
	int i;

	for (i = 0; i < p->n_file_tags; i++) {
		if (strcmp(p->file_tags[i].name, name) == 0) {
			return name;
		}
	}
	return 0;
}

static void tag_file_add(BlccParser *p, const char *name)
{
	if (tag_file_find(p, name) != 0) {
		return;
	}
	p->file_tags = blcc_grow(p, p->file_tags, &p->cap_file_tags,
	    p->n_file_tags + 1, sizeof(p->file_tags[0]));
	if (p->file_tags == 0) {
		return;
	}
	p->file_tags[p->n_file_tags].name = name;
	p->n_file_tags++;
}

/* identity -> member wrappers (m_n -1 = registered INCOMPLETE, -2 = the
 * era dict-miss None). */
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n)
{
	int i;

	for (i = 0; i < p->n_tags; i++) {
		if (strcmp(p->tags[i].ident, ident) == 0) {
			*n = p->tags[i].m_n;
			return p->tags[i].m;
		}
	}
	*n = -2;
	return 0;
}

void blcc_tag_store(BlccParser *p, const char *ident, BlccNode **m, int m_n)
{
	int i;

	for (i = 0; i < p->n_tags; i++) {
		if (strcmp(p->tags[i].ident, ident) == 0) {
			p->tags[i].m = m;
			p->tags[i].m_n = m_n;
			return;
		}
	}
	p->tags = blcc_grow(p, p->tags, &p->cap_tags, p->n_tags + 1,
	    sizeof(p->tags[0]));
	if (p->tags == 0) {
		return;
	}
	p->tags[p->n_tags].ident = ident;
	p->tags[p->n_tags].m = m;
	p->tags[p->n_tags].m_n = m_n;
	p->n_tags++;
}

static const char *tscope_get(BlccParser *p, const char *name)
{
	int i, j;

	for (i = p->n_tag_scopes - 1; i >= 1; i--) {
		BlccScope *sc = &p->tag_scopes[i];

		for (j = 0; j < sc->n; j++) {
			if (strcmp(sc->syms[j].name, name) == 0) {
				return (const char *)sc->syms[j].ty;
			}
		}
	}
	return 0;
}

static void tscope_put(BlccParser *p, const char *name, const char *ident)
{
	BlccScope *sc = &p->tag_scopes[p->n_tag_scopes - 1];
	int j;

	sc->syms = blcc_grow(p, sc->syms, &sc->cap, sc->n + 1,
	    sizeof(BlccSym));
	if (sc->syms == 0) {
		return;
	}
	for (j = 0; j < sc->n; j++) {
		if (strcmp(sc->syms[j].name, name) == 0) {
			sc->syms[j].ty = (BlccNode *)ident;
			return;
		}
	}
	sc->syms[sc->n].name = name;
	sc->syms[sc->n].ty = (BlccNode *)ident;
	sc->syms[sc->n].kind = 0;
	sc->n++;
}

/* era _tag_ref: resolve a tag NAME to its layout identity here. */
const char *blcc_tag_ref(BlccParser *p, const char *name, const Tok *t)
{
	int n;
	const char *ident = tscope_get(p, name);

	if (ident != 0) {
		return ident;
	}
	if (tag_file_find(p, name) != 0 || blcc_tag_members(p, name, &n) != 0) {
		return name;      /* the visible file-scope tag */
	}
	if (p->n_tag_scopes == 1) {   /* file scope: identity == name */
		tag_file_add(p, name);
		return name;
	}
	/* First mention in a block: a NEW block-scope tag (q09). */
	ident = mint_blk(p, name, t);
	tscope_put(p, name, ident);
	blcc_tag_store(p, ident, 0, -1);
	return ident;
}

/* era _tag_define: complete the scope's forward / LOUD on same-scope
 * redefinition / mint a shadow. */
const char *blcc_tag_define(BlccParser *p, const char *name, const Tok *t)
{
	int n;
	const char *ident;

	if (p->n_tag_scopes == 1) {
		if (blcc_tag_members(p, name, &n) != 0 && n != -1) {
			blcc_sema_tok_m(p, t, "struct/union '", name,
			    "' is already defined");
			return 0;
		}
		tag_file_add(p, name);
		return name;
	}
	ident = tscope_get(p, name);
	if (ident != 0) {
		if (blcc_tag_members(p, ident, &n) != 0 && n != -1) {
			blcc_sema_tok_m(p, t, "struct/union '", name,
			    "' is already defined");
			return 0;
		}
		return ident;
	}
	ident = mint_blk(p, name, t);
	tscope_put(p, name, ident);
	return ident;
}

/* ---- packed-enum registry (M6h LEVER-2) --------------------------------- */

const char *blcc_packed_lookup(BlccParser *p, const char *tag)
{
	int i;

	for (i = 0; i < p->n_packed; i++) {
		if (strcmp(p->packed[i].tag, tag) == 0) {
			return p->packed[i].tyname;
		}
	}
	return 0;
}

void blcc_packed_store(BlccParser *p, const char *tag, const char *tyname)
{
	p->packed = blcc_grow(p, p->packed, &p->cap_packed, p->n_packed + 1,
	    sizeof(p->packed[0]));
	if (p->packed == 0) {
		return;
	}
	p->packed[p->n_packed].tag = tag;
	p->packed[p->n_packed].tyname = tyname;
	p->n_packed++;
}

/* ---- tag layout attrs (M42): entries carry the identity in .str -------- */

int blcc_tag_packed(BlccParser *p, const char *ident)
{
	int j;

	if (ident == 0) {
		return 0;
	}
	for (j = 0; j < p->tag_attrs.n; j++) {
		if (p->tag_attrs.a[j].str != 0
		    && strcmp(p->tag_attrs.a[j].str, ident) == 0
		    && strcmp(p->tag_attrs.a[j].nm, "packed") == 0) {
			return 1;
		}
	}
	return 0;
}

void blcc_tag_attr_add(BlccParser *p, const char *ident, const BlccAttr *a,
                       int n)
{
	int i;

	for (i = 0; i < n; i++) {
		BlccAttr *slot;

		if (strcmp(a[i].nm, "aligned") != 0
		    && strcmp(a[i].nm, "packed") != 0) {
			continue;
		}
		p->tag_attrs.a = blcc_grow(p, p->tag_attrs.a, &p->tag_attrs.cap,
		    p->tag_attrs.n + 1, sizeof(BlccAttr));
		if (p->tag_attrs.a == 0) {
			return;
		}
		slot = &p->tag_attrs.a[p->tag_attrs.n];
		slot->nm = a[i].nm;
		slot->arg = a[i].arg;
		slot->str = ident;
		p->tag_attrs.n++;
	}
}

/* ---- fn ledger (M4 W3): _skey/_ikey + the measured law ------------------ */

typedef struct { char *b; size_t n, cap; } KeyBuf;

static void kb_add(BlccParser *p, KeyBuf *k, const char *s)
{
	size_t l = strlen(s);

	while (k->n + l + 1 > k->cap) {
		char *nb;
		size_t nc = k->cap ? k->cap * 2 : 64;

		nb = blcc_arena_alloc(&p->c->arena, nc);
		if (nb == 0) {
			return;
		}
		if (k->b != 0) {
			strncpy(nb, k->b, k->n);
		}
		nb[k->n] = '\0';
		k->b = nb;
		k->cap = nc;
	}
	strncpy(k->b + k->n, s, l);
	k->n += l;
	k->b[k->n] = '\0';
}

BlccNode *blcc_unqual(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		ty = ty->kids[0];
	}
	return ty;
}

static void key_i(BlccParser *p, KeyBuf *k, BlccNode *ty);

static void key_s(BlccParser *p, KeyBuf *k, BlccNode *ty)
{
	ty = blcc_unqual(ty);
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		kb_add(p, k, "*");     /* array PARAM == pointer param */
		key_i(p, k, ty->kids[0]);
		return;
	}
	key_i(p, k, ty);
}

/* NO unqual inside: below the parameter top level the qualifier IS the
 * type (the _ikey law, measured const-pair rc1). */
static void key_i(BlccParser *p, KeyBuf *k, BlccNode *ty)
{
	BlccNode **kids = ty->kids;
	long i;

	if (ty->kind == BLCC_AST_QUALIFIED) {
		kb_add(p, k, "q");
		kb_add(p, k, ty->text);
		kb_add(p, k, "|");
		key_i(p, k, kids[0]);
	} else if (ty->kind == BLCC_AST_PTR_TYPE) {
		kb_add(p, k, "*");
		key_i(p, k, kids[0]);
	} else if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		kb_add(p, k, "[");
		key_i(p, k, kids[0]);
		kb_add(p, k, "]");
	} else if (ty->kind == BLCC_AST_FUNC_TYPE) {
		kb_add(p, k, "fn");
		key_s(p, k, kids[0]);
		kb_add(p, k, "(");
		for (i = 1; i < ty->n_kids; i++) {
			if (i > 1) {
				kb_add(p, k, ",");
			}
			key_s(p, k, kids[i]->kids[0]);   /* param wrapper */
		}
		if (ty->imm & 1) {
			kb_add(p, k, "...");
		}
		kb_add(p, k, ")");
	} else if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		kb_add(p, k, ty->imm ? "U" : "S");
		kb_add(p, k, ty->text != 0 ? ty->text : "?");
	} else if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		kb_add(p, k, ty->text);
	} else {
		kb_add(p, k, "?");
		kb_add(p, k, blcc_ast_kind_name(ty->kind));
	}
}

static BlccFnDecl *fn_find(BlccParser *p, const char *name)
{
	int i;

	for (i = 0; i < p->n_fns; i++) {
		if (strcmp(p->fns[i].name, name) == 0) {
			return &p->fns[i];
		}
	}
	return 0;
}

static void fn_store(BlccParser *p, const char *name, const char *ret_key,
                     const char *pk, int variadic, int is_static)
{
	BlccFnDecl *d = fn_find(p, name);

	if (d != 0) {
		d->ret_key = ret_key;
		d->param_key = pk;
		d->variadic = variadic;
		d->is_static = is_static;
		return;
	}
	p->fns = blcc_grow(p, p->fns, &p->cap_fns, p->n_fns + 1,
	    sizeof(p->fns[0]));
	if (p->fns == 0) {
		return;
	}
	p->fns[p->n_fns].name = name;
	p->fns[p->n_fns].ret_key = ret_key;
	p->fns[p->n_fns].param_key = pk;
	p->fns[p->n_fns].variadic = variadic;
	p->fns[p->n_fns].is_static = is_static;
	p->n_fns++;
}

/* _sig_compat: return + variadic always compare; `()` carries NO
 * parameter information (measured strlen merge). */
static int sig_compat(BlccFnDecl *a, const char *ret_key, const char *pk,
                      int variadic)
{
	return strcmp(a->ret_key, ret_key) == 0 && a->variadic == variadic
	    && (a->param_key == 0 || pk == 0 || strcmp(a->param_key, pk) == 0);
}

/* era _fn_redecl_law: static-after-non-static, then the key comparison.
 * FuncType payload slots: imm bit0 = variadic, bit1 = no_proto. */
int blcc_fn_redecl_law(BlccParser *p, const char *name, BlccNode *fty,
                       int is_static, const Tok *pos)
{
	BlccFnDecl *prior = fn_find(p, name);
	KeyBuf rk, pk;
	int no_proto = (int)((fty->imm >> 1) & 1);

	memset(&rk, 0, sizeof(rk));
	memset(&pk, 0, sizeof(pk));
	if (prior != 0 && is_static && !prior->is_static) {
		blcc_sema_fm(p, pos, name, "static declaration of '", name,
		    "' follows non-static declaration (gcc rc1 twin)");
		return 0;
	}
	key_s(p, &rk, fty->kids[0]);
	if (!no_proto) {
		long i;

		for (i = 1; i < fty->n_kids; i++) {
			if (i > 1) {
				kb_add(p, &pk, ",");
			}
			key_s(p, &pk, fty->kids[i]->kids[0]);
		}
		if (pk.b == 0) {
			pk.b = (char *)blcc_astr(p, "");  /* EMPTY != None */
			pk.n = 0;
		}
	}
	if (prior != 0 && !sig_compat(prior, rk.b, pk.b, (int)(fty->imm & 1))) {
		blcc_sema_fm(p, pos, name, "conflicting types for '", name,
		    "\' \xe2\x80\x94" " a previous declaration of this name "
		    "is not compatible (measured gcc twin rc1)");
		return 0;
	}
	if (prior == 0 || prior->param_key == 0) {
		fn_store(p, name, rk.b, pk.b, (int)(fty->imm & 1), is_static);
	}
	return 1;
}

/* ---- _csize / _calign: the parse-side layout mirror --------------------- */

long blcc_type_size_of(const char *name)
{
	static const char *const NAMES[] = {
		"_" "Bool", "char", "signed char", "unsigned char",
		"short",
		"unsigned short", "int", "unsigned" " int", "long",
		"unsigned" " long", "long long",
		"unsigned" " long" " long",
		"__int128", "unsigned __int128", "float", "double", "void"
	};
	static const long SIZES[] = {
		1, 1, 1, 1, 2, 2, 4, 4, 8, 8, 8, 8, 16, 16, 4, 8, 0
	};
	int i;

	for (i = 0; i < 17; i++) {
		if (strcmp(NAMES[i], name) == 0) {
			return SIZES[i];
		}
	}
	return -1;   /* era .get() miss: "not a scalar" */
}

/* ---- the literal-only fold host (the T5b posture; the negated-literal
 * arm is pinned by ml10/bf5) --------------------------------------------- */

int blcc_fold_lit(BlccParser *p, const BlccNode *n, long *out)
{
	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_INT_LIT || n->kind == BLCC_AST_CHAR_LIT) {
		*out = n->imm;
		return 1;
	}
	if (n->kind == BLCC_AST_UNARY && n->n_kids == 1
	    && n->text != 0 && strcmp(n->text, "-") == 0
	    && (n->kids[0]->kind == BLCC_AST_INT_LIT
	        || n->kids[0]->kind == BLCC_AST_CHAR_LIT)) {
		*out = -n->kids[0]->imm;
		return 1;
	}
	(void)p;
	return 0;   /* era None: the caller LOUDs its own sentence */
}

long blcc_calign(BlccParser *p, BlccNode *ty)
{
	int n;

	ty = blcc_unqual(ty);
	if (ty == 0) {
		return -1;
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		long s;

		if (strcmp(ty->text, "void") == 0) {
			return 1;      /* W-K mirror: __alignof__(void) 1 */
		}
		s = blcc_type_size_of(ty->text);
		return s < 0 ? -1 : s;
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		return 8;
	}
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		return blcc_calign(p, ty->kids[0]);
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		BlccNode **m = blcc_tag_members(p, ty->text, &n);
		long a = 1;
		int i;

		if (m == 0 || n == -1) {
			return -1;
		}
		for (i = 0; i < n; i++) {
			BlccNode *w = m[i];   /* wrapper: text name/NULL,
			                           * imm = width + 1 (0 => -1) */
			long ma;

			if (w->imm > 0) {              /* bitfield */
				long u;

				if (w->imm == 1 || w->text == 0) {
					continue;  /* :0 / anon: no contribution */
				}
				if (w->kids[0]->kind != BLCC_AST_BUILTIN_TYPE) {
					return -1;
				}
				u = blcc_type_size_of(w->kids[0]->text);
				if (u <= 0) {
					return -1;
				}
				ma = u;
			} else {
				ma = blcc_calign(p, w->kids[0]);
			}
			if (ma < 0) {
				return -1;
			}
			if (ma > a) {
				a = ma;
			}
		}
		return a;
	}
	return -1;
}

long blcc_csize(BlccParser *p, BlccNode *ty)
{
	int n;

	ty = blcc_unqual(ty);
	if (ty == 0) {
		return -1;
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		if (strcmp(ty->text, "void") == 0) {
			return 1;      /* W-K: GNU sizeof(void) is 1 */
		}
		return blcc_type_size_of(ty->text);
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		return 8;
	}
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		long esz, cnt;

		if (ty->n_kids < 2 || ty->kids[1] == 0) {
			return -1;     /* fam/unsized: None */
		}
		if (blcc_fold_lit(p, ty->kids[1], &cnt) == 0) {
			return -1;
		}
		esz = blcc_csize(p, ty->kids[0]);
		if (esz < 0) {
			return -1;
		}
		return cnt * esz;
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		BlccNode **m = blcc_tag_members(p, ty->text, &n);
		int i;

		if (m == 0 || n == -1) {
			return -1;
		}
		if (ty->imm) {   /* union: max member extent (F1 law) */
			long best = 0;
			int saw = 0;

			for (i = 0; i < n; i++) {
				BlccNode *w = m[i];
				long cs;

				if (w->imm > 0) {
					if (w->imm == 1) {
						continue;
					}
					cs = (w->imm - 1 + 7) / 8;
				} else {
					cs = blcc_csize(p, w->kids[0]);
				}
				if (cs < 0) {
					return -1;
				}
				saw = 1;
				if (cs > best) {
					best = cs;
				}
			}
			if (!saw && n > 0) {
				return -1;   /* padding-only union posture */
			}
			return best;
		}
		{
			long off = 0, a;

			for (i = 0; i < n; i++) {
				BlccNode *w = m[i];
				long msz, mal, o;

				if (w->imm == 1) {
					continue;   /* :0 pad consumes nothing */
				}
				if (w->imm > 0) {
					off += (w->imm - 1 + 7) / 8;
					continue;
				}
				msz = blcc_csize(p, w->kids[0]);
				mal = blcc_calign(p, w->kids[0]);
				if (msz < 0 || mal <= 0) {
					return -1;
				}
				o = (off + mal - 1) / mal * mal;
				off = o + msz;
			}
			a = blcc_calign(p, ty);
			if (a <= 0) {
				a = 1;
			}
			return (off + a - 1) / a * a;
		}
	}
	return -1;
}

/* ---- scope push/pop (the block door; S lines ride it, T5d walks it) ----- */

int blcc_scope_push(BlccParser *p)
{
	int lim = p->scope_lim;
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
	tag_file_add(p, "__va_list_tag");
}
