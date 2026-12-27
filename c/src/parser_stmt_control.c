/*
 * c/src/parser_stmt_control.c — the control statements: if/while/do/for + the shared control head (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
Tok *sp_acc_kw(BlccParser *p, const char *text);
Tok *sp_expect_punct(BlccParser *p, const char *text);
BlccNode *s_comma(BlccParser *p);
BlccNode *parse_statement(BlccParser *p);
int blcc_starts_decl(BlccParser *p);
int blcc_parse_decl(BlccParser *p, int at_file, BlccNode ***out,
                    int *n_out);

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

BlccNode *ps_parse_if(BlccParser *p)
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

BlccNode *ps_parse_while(BlccParser *p)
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

BlccNode *ps_parse_do_while(BlccParser *p)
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

BlccNode *ps_parse_for(BlccParser *p)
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
	/* clause presence (era ast.For named fields): kids are ORDERED
	 * [init?, cond?, step?, body], so `for(;;i++)` and `for(i=0;;)`
	 * would collide on shape — the mask names the slots (bit0 init,
	 * bit1 cond, bit2 step); the body is ALWAYS the last kid. */
	n->imm = (init != 0 ? 1 : 0) | (cond != 0 ? 2 : 0)
	    | (step != 0 ? 4 : 0);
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
