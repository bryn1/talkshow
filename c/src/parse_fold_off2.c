/*
 * c/src/parse_fold_off2.c — the §2.13 __builtin_offsetof resolver + the row-19 object_size fold (the layout fold doors) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node);
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
const char *pf_cat2(BlccParser *p, const char *a, const char *b);
int pf_offsetof_flat_one(BlccParser *p, BlccNode *ty, FlatVec *out);
BlccNode *blcc_resolve_offsetof(void *ud, BlccNode *ty,
                                const BlccOffItem *items, int n_items,
                                const Tok *at);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

BlccNode *blcc_resolve_offsetof(void *ud, BlccNode *ty,
                                const BlccOffItem *items, int n_items,
                                const Tok *at)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *cur = ty;
	long off = 0;
	BlccNode *dyn = 0;
	int i;

	pf_ff_why = 0;
	while (cur != 0 && cur->kind == BLCC_AST_QUALIFIED) {
		cur = cur->kids[0];
	}
	for (i = 0; i < n_items; i++) {
		const BlccOffItem *it = &items[i];

		if (it->name == 0) {
			/* the W-J arm: folded constant index (val) or the
			 * runtime term (dyn). */
			BlccNode *idx = it->dyn;
			long esz;

			if (cur == 0 || cur->kind != BLCC_AST_ARRAY_TYPE) {
				blcc_perr(p, at,
				    "__builtin_offsetof: indexed member "
				    "is not an array (\xc2\xa7" "2.13)");
				return 0;
			}
			esz = blcc_csize(p, cur->kids[0]);
			if (esz < 0) {
				blcc_perr(p, at,
				    "__builtin_offsetof: element size "
				    "unknown (\xc2\xa7" "2.13)");
				return 0;
			}
			if (idx == 0) {
				off += it->val * esz;
			} else {
				BlccNode *term, *sz, *sum;

				sz = blcc_ast_new(p->c, BLCC_AST_INT_LIT,
				    at->file, at->line, at->col);
				term = blcc_ast_new(p->c, BLCC_AST_BINARY,
				    idx->file, idx->line, idx->col);
				if (sz == 0 || term == 0) {
					return 0;
				}
				sz->imm = esz;
				sz->text = "int";
				term->text = "*";
				blcc_ast_add(p->c, term, idx);
				blcc_ast_add(p->c, term, sz);
				if (dyn == 0) {
					dyn = term;
				} else {
					sum = blcc_ast_new(p->c,
					    BLCC_AST_BINARY, idx->file,
					    idx->line, idx->col);
					if (sum == 0) {
						return 0;
					}
					sum->text = "+";
					blcc_ast_add(p->c, sum, dyn);
					blcc_ast_add(p->c, sum, term);
					dyn = sum;
				}
			}
			cur = cur->kids[0];
			continue;
		}
		if (cur == 0 || cur->kind != BLCC_AST_STRUCT_TYPE) {
			blcc_perr(p, at, blcc_msg(p,
			    "__builtin_offsetof: '", it->name,
			    "' is a member path into a non struct/union "
			    "type (\xc2\xa7" "2.13)"));
			return 0;
		}
		{
			int n;
			BlccNode **members = blcc_tag_members(p, cur->text,
			    &n);
			FlatVec flat;
			int j, have = 0;
			long moff = 0;
			BlccNode *mty = 0;

			if (members == 0 || n == -1) {
				blcc_perr(p, at, blcc_msg(p,
				    "undefined struct/union '", cur->text,
				    "' (\xc2\xa7" "2.13)"));
				return 0;
			}
			memset(&flat, 0, sizeof(flat));
			if (pf_offsetof_flat_one(p, cur, &flat) < 0) {
				const char *msg =
				    "__builtin_offsetof: incomplete "
				    "member layout (\xc2\xa7" "2.13)";

				if (pf_ff_why != 0) {
					msg = pf_cat2(p, msg, ": REAL BLOCKER ");
					msg = pf_cat2(p, msg, pf_ff_why);
				}
				blcc_perr(p, at, msg);
				return 0;
			}
			for (j = 0; j < flat.n; j++) {
				if (strcmp(flat.v[j].nm, it->name) == 0) {
					have = 1;
					moff = flat.v[j].off;
					mty = flat.v[j].ty;
					break;
				}
			}
			if (!have) {
				blcc_perr(p, at, blcc_msg(p,
				    blcc_msg(p, "no member '", it->name,
				        blcc_msg(p, "' in '", cur->text,
				            "'")),
				    " (\xc2\xa7" "2.13; a bitfield member "
				    "is a gcc ERROR and stays LOUD)", ""));
				return 0;
			}
			off += moff;
			cur = mty;
		}
	}
	if (dyn != 0) {
		BlccNode *head, *lit;

		lit = blcc_ast_new(p->c, BLCC_AST_INT_LIT, at->file,
		    at->line, at->col);
		head = blcc_ast_new(p->c, BLCC_AST_BINARY, at->file,
		    at->line, at->col);
		if (lit == 0 || head == 0) {
			return 0;
		}
		lit->imm = off;
		lit->text = "int";
		head->text = "+";
		blcc_ast_add(p->c, head, lit);
		blcc_ast_add(p->c, head, dyn);
		return head;
	}
	{
		BlccNode *lit = blcc_ast_new(p->c, BLCC_AST_INT_LIT,
		    at->file, at->line, at->col);

		if (lit == 0) {
			return 0;
		}
		lit->imm = off;
		lit->text = "int";
		return lit;
	}
}

long blcc_resolve_objsize(void *ud, BlccNode *e)
{
	BlccParser *p = (BlccParser *)ud;
	long off = 0;

	for (;;) {
		if (e->kind == BLCC_AST_CAST && e->n_kids == 2) {
			e = e->kids[1];
			continue;
		}
		if (e->kind == BLCC_AST_UNARY && e->text != 0
		    && strcmp(e->text, "&") == 0 && e->n_kids == 1) {
			e = e->kids[0];
			continue;
		}
		if (e->kind == BLCC_AST_INDEX) {
			e = e->kids[0];
			continue;
		}
		if (e->kind == BLCC_AST_BINARY && e->text != 0
		    && strcmp(e->text, "+") == 0 && e->n_kids == 2) {
			long v;

			if (blcc_fold_truthy(p, e->kids[1], &v) != 0) {
				off += v;
				e = e->kids[0];
				continue;
			}
			if (blcc_fold_truthy(p, e->kids[0], &v) != 0) {
				off += v;
				e = e->kids[1];
				continue;
			}
			return -1;
		}
		break;
	}
	{
		BlccNode *t = blcc_expr_type_light(p, e);
		long sz;

		if (t == 0) {
			return -1;
		}
		t = blcc_unqual(t);
		if (t != 0 && t->kind == BLCC_AST_PTR_TYPE) {
			return -1;   /* W21g: a pointer END answers -1 */
		}
		sz = blcc_csize(p, t);
		if (sz < 0) {
			return -1;
		}
		return sz > off ? sz - off : 0;
	}
}
