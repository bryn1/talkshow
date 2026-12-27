/*
 * c/src/parser_asm.c — the inline-asm statement parser (M8 T7b,
 * MC 13792 phase 2 / card 13866; era blcc/asmstmt/asm_parse_mixin.py
 * ported, grammar posture byte-faithful).
 *
 * Node law: ASM_STMT text = merged template literal; imm packs
 * volatile(1)|goto(2)|n_outs<<8|n_ins<<16|n_clo<<24. Kids: outputs
 * then inputs (ASM_OPERAND), then clobber STR_LITs, then label
 * IDENTs. ASM_OPERAND text = [name] or 0; kids[0] = expression,
 * kids[1] = STR_LIT holding the raw constraint string.
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"
#include <string.h>

#define NEXT() blcc_ts_next(&p->s)
#define PEEK() blcc_ts_peek(&p->s, 0)
#define AT_P(txt) blcc_ts_at_punct(&p->s, txt)
#define ACC_P(txt) blcc_ts_accept_punct(&p->s, txt)
#define IS_KW(t, s) ((t)->kind == BLCC_TOK_KW && strcmp((t)->text, s) == 0)

static void s_push(BlccParser *p)
{
	p->expr.s = p->s;
}

static void s_pull(BlccParser *p)
{
	p->s = p->expr.s;
}

Tok *sp_acc_kw(BlccParser *p, const char *text);
Tok *sp_expect_punct(BlccParser *p, const char *text);
Tok *sp_expect_id(BlccParser *p);
BlccNode *blcc_expr_comma(BlccExpr *e);

static void asm_perr(BlccParser *p, Tok *t, const char *msg)
{
	blcc_diag(p->c, "asm", p->path, t->line, t->col, t->text, "%s", msg);
}

/* Merge juxtaposed string literals (decoded values, arena copies). */
static const char *asm_lit_merge(BlccParser *p, Tok *at)
{
	char *buf;
	size_t cap = 64, len = 0;

	buf = blcc_arena_alloc(&p->c->arena, cap);
	if (buf == 0) {
		return 0;
	}
	while (PEEK()->kind == BLCC_TOK_STR) {
		size_t vl = 0;
		char *v = blcc_lex_str_value(p->c, PEEK(), &vl);

		if (v == 0) {
			asm_perr(p, PEEK(), "bad string literal");
			return 0;
		}
		while (len + vl + 1 > cap) {
			char *nb;

			cap *= 2;
			nb = blcc_arena_alloc(&p->c->arena, cap);
			if (nb == 0) {
				return 0;
			}
			memcpy(nb, buf, len + 1);
			buf = nb;
		}
		memcpy(buf + len, v, vl);
		len += vl;
		buf[len] = '\0';
		(void)NEXT();
	}
	(void)at;
	return buf;
}

static BlccNode *asm_operand(BlccParser *p)
{
	Tok *pos = PEEK();
	const char *name = 0;
	const char *cstr;
	BlccNode *nd, *e, *cn;

	if (AT_P("[")) {
		Tok *id;

		(void)NEXT();
		id = sp_expect_id(p);
		if (id == 0 || ACC_P("]") == 0) {
			return 0;
		}
		name = blcc_tokname(p, id);
	}
	cstr = asm_lit_merge(p, pos);
	if (cstr == 0 || sp_expect_punct(p, "(") == 0) {
		return 0;
	}
	s_push(p);
	e = blcc_expr_comma(&p->expr);
	s_pull(p);
	if (e == 0 || sp_expect_punct(p, ")") == 0) {
		return 0;
	}
	nd = blcc_ast_new(p->c, BLCC_AST_ASM_OPERAND, 0,
	    pos->line, pos->col);
	if (nd == 0) {
		return 0;
	}
	nd->text = name;
	blcc_ast_add(p->c, nd, e);
	cn = blcc_ast_new(p->c, BLCC_AST_STR_LIT, 0, pos->line, pos->col);
	if (cn == 0) {
		return 0;
	}
	blcc_ast_add(p->c, nd, cn);
	cn->text = cstr;
	cn->len = strlen(cstr);
	return nd;
}

static int asm_operand_list(BlccParser *p, BlccNode *stmt, int *count)
{
	for (;;) {
		BlccNode *o = asm_operand(p);

		if (o == 0) {
			return 0;
		}
		blcc_ast_add(p->c, stmt, o);
		(*count)++;
		if (ACC_P(",") == 0) {
			return 1;
		}
	}
}

static int asm_clobber_list(BlccParser *p, BlccNode *stmt, int *count)
{
	for (;;) {
		Tok *t = PEEK();
		const char *s;
		BlccNode *nd;

		if (t->kind != BLCC_TOK_STR) {
			asm_perr(p, t, "clobber-section entry must be a "
			    "quoted string");
			return 0;
		}
		s = asm_lit_merge(p, t);
		if (s == 0) {
			return 0;
		}
		nd = blcc_ast_new(p->c, BLCC_AST_STR_LIT, 0, t->line, t->col);
		if (nd == 0) {
			return 0;
		}
		blcc_ast_add(p->c, stmt, nd);
		nd->text = s;
		nd->len = strlen(s);
		(*count)++;
		if (AT_P("(")) {
			asm_perr(p, PEEK(), "clobber-section entry is an "
			    "operand, not a clobber name");
			return 0;
		}
		if (ACC_P(",") == 0) {
			return 1;
		}
	}
}

static int asm_label_list(BlccParser *p, BlccNode *stmt, int *count)
{
	for (;;) {
		Tok *id = sp_expect_id(p);
		BlccNode *nd;

		if (id == 0) {
			return 0;
		}
		nd = blcc_ast_new(p->c, BLCC_AST_IDENT, 0, id->line, id->col);
		if (nd == 0) {
			return 0;
		}
		blcc_ast_add(p->c, stmt, nd);
		nd->text = blcc_tokname(p, id);
		(*count)++;
		if (ACC_P(",") == 0) {
			return 1;
		}
	}
}

BlccNode *parse_asm_statement(BlccParser *p)
{
	Tok *t = NEXT(); /* asm / __asm__ */
	BlccNode *st;
	int vol = 0, go = 0;
	int n_out = 0, n_in = 0, n_clo = 0, n_lab = 0;

	if (IS_KW(PEEK(), "__inline") || IS_KW(PEEK(), "__inline__")
	    || IS_KW(PEEK(), "inline")) {
		(void)NEXT();
	}
	if (IS_KW(PEEK(), "volatile") || IS_KW(PEEK(), "__volatile__")) {
		vol = 1;
		(void)NEXT();
	}
	if (IS_KW(PEEK(), "goto")) {
		go = 1;
		(void)NEXT();
	}
	if (sp_expect_punct(p, "(") == 0) {
		return 0;
	}
	st = blcc_ast_new(p->c, BLCC_AST_ASM_STMT, 0, t->line, t->col);
	if (st == 0) {
		return 0;
	}
	st->text = asm_lit_merge(p, t);
	if (st->text == 0) {
		return 0;
	}
	if (ACC_P(":")) {
		if (!AT_P(":") && !AT_P(")")) {
			if (asm_operand_list(p, st, &n_out) == 0) {
				return 0;
			}
		}
		if (ACC_P(":")) {
			if (!AT_P(":") && !AT_P(")")) {
				if (asm_operand_list(p, st, &n_in) == 0) {
					return 0;
				}
			}
			if (ACC_P(":")) {
				if (!AT_P(":") && !AT_P(")")) {
					if (asm_clobber_list(p, st,
					    &n_clo) == 0) {
						return 0;
					}
				}
				if (ACC_P(":")) {
					if (AT_P(")")) {
						asm_perr(p, PEEK(),
						    "empty 'asm' labels "
						    "section");
						return 0;
					}
					if (asm_label_list(p, st, &n_lab)
					    == 0) {
						return 0;
					}
				}
			}
		}
	}
	if (sp_expect_punct(p, ")") == 0
	    || sp_expect_punct(p, ";") == 0) {
		return 0;
	}
	st->imm = (vol ? 1 : 0) | (go ? 2 : 0)
	    | ((long)n_out << 8) | ((long)n_in << 16)
	    | ((long)n_clo << 24) | ((long)n_lab << 32);
	st->len = (size_t)n_lab;
	return st;
}
