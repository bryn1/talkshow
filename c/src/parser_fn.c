/*
 * c/src/parser_fn.c — the fn re-declaration ledger (M4 W3 _skey/_ikey + the measured law) + the unqual face (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
void blcc_sema_fm(BlccParser *p, const Tok *t, const char *found,
                  const char *pre, const char *nm, const char *post);
const char *blcc_astr(BlccParser *p, const char *s);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
int blcc_fn_redecl_law(BlccParser *p, const char *name, BlccNode *fty,
                       int is_static, const Tok *pos);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);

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
