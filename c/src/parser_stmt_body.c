/*
 * c/src/parser_stmt_body.c — function bodies + the block door: parse_function_body (W-N params + __func__ inject), _block_stmts_until_brace (W-T ownership stack), parse_block_item/parse_compound (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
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


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at);
Tok *sp_expect_punct(BlccParser *p, const char *text);
int arr_add(BlccParser *p, BlccArr *a, BlccNode *x);
BlccNode *blcc_parse_function_body(BlccParser *p, BlccNode *fty,
                                   const char *fn_name);
int block_stmts_until_brace(BlccParser *p, BlccArr *a);
int blcc_parse_block_item(BlccParser *p, BlccNode ***out, int *n_out);
BlccNode *parse_compound(BlccParser *p);
BlccNode *parse_statement(BlccParser *p);
int blcc_starts_decl(BlccParser *p);
int blcc_parse_decl(BlccParser *p, int at_file, BlccNode ***out,
                    int *n_out);
int blcc_block_push(BlccParser *p);
void blcc_block_pop(BlccParser *p);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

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

int block_stmts_until_brace(BlccParser *p, BlccArr *a)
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

BlccNode *parse_compound(BlccParser *p)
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
