/*
 * c/src/parser_stmt.c — the statement row's ({...}) HOST face (M8 T5d,
 * MC 13792 card 13836): stmt_expr_inner + blcc_stmt_expr_host (the
 * parser.h `({` group host; the law rides expr_parser.c). The HY2
 * sweep (card 13841) split the scheduled slice-C faces into the
 * §3-named parser_stmt_util.c (token faces + vectors), parser_stmt_
 * type.c (the §2.4e narrow type mirror), parser_stmt_width.c (the
 * control-width stack), parser_stmt_body.c (bodies + the block door),
 * parser_stmt_tu.c (TU face + W-U ledger), parser_stmt_switch.c,
 * parser_stmt_control.c and parser_stmt_dispatch.c.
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
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
Tok *sp_expect_punct(BlccParser *p, const char *text);
int arr_add(BlccParser *p, BlccArr *a, BlccNode *x);
int blcc_parse_block_item(BlccParser *p, BlccNode ***out, int *n_out);
BlccNode *blcc_stmt_expr_host(void *ud, const Tok *open);
int blcc_block_push(BlccParser *p);
void blcc_block_pop(BlccParser *p);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);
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
