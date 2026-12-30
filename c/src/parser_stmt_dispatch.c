/*
 * c/src/parser_stmt_dispatch.c — parse_statement dispatch + the label arms (nested label, label-decl) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
const char *blcc_tokname(BlccParser *p, const Tok *t);
Tok *sp_acc_kw(BlccParser *p, const char *text);
Tok *sp_expect_punct(BlccParser *p, const char *text);
Tok *sp_expect_id(BlccParser *p);
BlccNode *s_comma(BlccParser *p);
BlccNode *parse_compound(BlccParser *p);
BlccNode *wrap_case(BlccParser *p, BlccLbl *l, BlccNode *stmt);
int parse_case_arm(BlccParser *p, BlccLbl *l);
BlccNode *parse_switch(BlccParser *p);
BlccNode *ps_parse_if(BlccParser *p);
BlccNode *ps_parse_while(BlccParser *p);
BlccNode *ps_parse_do_while(BlccParser *p);
BlccNode *ps_parse_for(BlccParser *p);
BlccNode *parse_statement(BlccParser *p);
BlccNode *parse_asm_statement(BlccParser *p);
int blcc_starts_decl(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_at_extension(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
int blcc_attr_decl_law(BlccParser *p, BlccAttrSink *sink, int at_file,
                         const Tok *pos, int prev_ft);
int blcc_parse_static_assert(BlccParser *p);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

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

BlccNode *parse_statement(BlccParser *p)
{
	Tok *t = PEEK();
	int ft_prev = p->ft_run;

	p->ft_run = 0;
	if (t->kind == BLCC_TOK_KW) {
		BlccNode *st;

		if (strcmp(t->text, "asm") == 0 || strcmp(t->text, "__asm__") == 0) {
			st = parse_asm_statement(p);
		} else if (strcmp(t->text, "if") == 0) {
			st = ps_parse_if(p);
		} else if (strcmp(t->text, "while") == 0) {
			st = ps_parse_while(p);
		} else if (strcmp(t->text, "do") == 0) {
			st = ps_parse_do_while(p);
		} else if (strcmp(t->text, "for") == 0) {
			st = ps_parse_for(p);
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
			/* Any OTHER keyword falls through to the
			 * expression-statement tail below, as the
			 * Python oracle does — e.g. `_Generic(...)`
			 * as a bare statement (the seqcount
			 * `if (...) __asm__` do-while bodies of the
			 * T11pre34 census streams). A genuine
			 * declaration still hits the wall above. */
			goto stmt_tail; /* a non-declaration keyword:
			                 * expression-statement tail */
		}
		if (st != 0) {
			p->ft_run = 0;       /* a real statement resets */
		}
		return st;
	}
stmt_tail:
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
