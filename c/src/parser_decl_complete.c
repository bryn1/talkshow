/*
 * c/src/parser_decl_complete.c — the W15e/W18 unsized completions (the char-row + element completion faces) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_type_size_of(const char *name);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
int pd_desig_code(const BlccNode *d);
BlccNode *pd_complete_unsized(BlccParser *p, BlccNode *ty,
                                  BlccNode *init, const Tok *at);
BlccNode *pd_complete_desig_char_rows(BlccParser *p, BlccNode *ty,
                                          BlccNode *init, const Tok *at);

/* ---- the unsized completions (W15e / W18) -------------------------------- */

static int whole_elem(BlccParser *p, BlccNode *inner, BlccNode *it)
{
	(void)p;
	if (it->kind == BLCC_AST_INIT_LIST) {
		return 1;
	}
	if (it->kind != BLCC_AST_STR_LIT
	    || inner == 0 || inner->kind != BLCC_AST_ARRAY_TYPE) {
		return 0;
	}
	{
		BlccNode *el = blcc_unqual(inner->kids[0]);

		return el->kind == BLCC_AST_BUILTIN_TYPE
		    && blcc_type_size_of(el->text) == 1;
	}
}

static BlccNode *size_node(BlccParser *p, BlccNode *ty, long n)
{
	BlccNode *sz = blcc_ast_new(p->c, BLCC_AST_INT_LIT, 0, ty->line,
	    ty->col);
	BlccNode *arr = blcc_ast_new(p->c, BLCC_AST_ARRAY_TYPE, 0, ty->line,
	    ty->col);

	if (sz == 0 || arr == 0) {
		return 0;
	}
	sz->text = "int";
	sz->imm = n;
	arr->imm = ty->imm;
	blcc_ast_add(p->c, arr, ty->kids[0]);
	blcc_ast_add(p->c, arr, sz);
	return arr;
}

BlccNode *pd_complete_unsized(BlccParser *p, BlccNode *ty,
                                  BlccNode *init, const Tok *at)
{
	BlccNode *inner;
	long n = -1;

	(void)at;
	if (blcc_unqual(ty)->kind != BLCC_AST_ARRAY_TYPE
	    || (ty->n_kids >= 2 && ty->kids[1] != 0)) {
		return ty;
	}
	inner = ty->kids[0];
	if (init->kind == BLCC_AST_INIT_LIST) {
		int has_desig = 0, all_whole = 1;
		int i;

		for (i = 0; i < init->n_kids; i++) {
			if (init->kids[i]->kind == BLCC_AST_DESIG) {
				has_desig = 1;
			}
			if (blcc_unqual(inner)->kind
			    == BLCC_AST_ARRAY_TYPE
			    && !whole_elem(p, inner, init->kids[i])) {
				all_whole = 0;
			}
		}
		if (!has_desig && (blcc_unqual(inner)->kind
		    != BLCC_AST_ARRAY_TYPE || all_whole)) {
			n = init->n_kids;
		}
	} else if (init->kind == BLCC_AST_STR_LIT) {
		BlccNode *el = blcc_unqual(inner);

		if (el->kind == BLCC_AST_BUILTIN_TYPE
		    && blcc_type_size_of(el->text) == 1) {
			n = (long)init->len + 1;
		}
	} else if (init->kind == BLCC_AST_WSTR_LIT) {
		BlccNode *el = blcc_unqual(inner);

		if (el->kind == BLCC_AST_BUILTIN_TYPE
		    && blcc_type_size_of(el->text) == 2) {
			n = (long)init->len + 1;
		}
	}
	if (n < 0) {
		return ty;
	}
	{
		BlccNode *base = blcc_unqual(ty);
		BlccNode *arr = size_node(p, base, n);

		if (arr == 0 || base == ty) {
			return arr != 0 ? arr : ty;
		}
		/* qualified typedef array (`const match_table_t []`):
		 * size the ARRAY node itself, then re-wrap the
		 * qualifier — sizing `ty` directly nested the sized
		 * array inside a second (INCOMPLETE) array. */
		{
			BlccNode *q = blcc_ast_new(p->c,
			    BLCC_AST_QUALIFIED, 0, ty->line, ty->col);

			if (q == 0) {
				return arr;
			}
			q->text = ty->text;
			q->imm = ty->imm;
			blcc_ast_add(p->c, q, arr);
			return q;
		}
	}
}

/* W18 D3 designated-row completion: char rows[][N] sized from the
 * top-level index designators (max+1). */
BlccNode *pd_complete_desig_char_rows(BlccParser *p, BlccNode *ty,
                                          BlccNode *init, const Tok *at)
{
	BlccNode *outer, *row, *row_inner;
	long mx = -1;
	int i;

	(void)at;
	outer = blcc_unqual(ty);
	if (outer->kind != BLCC_AST_ARRAY_TYPE
	    || (outer->n_kids >= 2 && outer->kids[1] != 0)) {
		return init;
	}
	row = outer->kids[0];
	if (blcc_unqual(row)->kind != BLCC_AST_ARRAY_TYPE) {
		return init;
	}
	row_inner = blcc_unqual(row)->kids[0];
	if (blcc_unqual(row_inner)->kind != BLCC_AST_BUILTIN_TYPE
	    || blcc_type_size_of(blcc_unqual(row_inner)->text) != 1) {
		return init;
	}
	if (init->kind != BLCC_AST_INIT_LIST || init->n_kids == 0) {
		return init;
	}
	for (i = 0; i < init->n_kids; i++) {
		BlccNode *it = init->kids[i];
		long v;

		if (it->kind != BLCC_AST_DESIG || pd_desig_code(it) != 1) {
			return init;   /* mixed/field/path: shipped posture */
		}
		if (blcc_fold_truthy(p, it->kids[1], &v) == 0) {
			return init;   /* un-foldable: §1 row 10 answers */
		}
		if (v > mx) {
			mx = v;
		}
	}
	if (mx < 0) {
		return init;
	}
	return size_node(p, outer, mx + 1);
}
