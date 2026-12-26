/*
 * c/src/parser_stmt_switch.c — the switch family: case-label wrap, the label-duplication law, parse_switch (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
int sp_at_kw(BlccParser *p, const char *text);
Tok *sp_acc_kw(BlccParser *p, const char *text);
Tok *sp_expect_punct(BlccParser *p, const char *text);
const char *sp_dec(BlccParser *p, long v);
BlccNode *s_comma(BlccParser *p);
int arr_add(BlccParser *p, BlccArr *a, BlccNode *x);
int switch_label_width(BlccParser *p, BlccNode *control,
                              long *width, int *signedness);
long to_control(BlccParser *p, long v);
int case_w_push(BlccParser *p, long w, int sgn);
BlccNode *parse_switch(BlccParser *p);
BlccNode *parse_statement(BlccParser *p);
int blcc_parse_int_constant(BlccParser *p, const char *msg, long *out);

extern void *memset(void *d, int c, size_t n);

/* ---- the switch family -------------------------------------------------- */

BlccNode *wrap_case(BlccParser *p, BlccLbl *l, BlccNode *stmt)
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

int parse_case_arm(BlccParser *p, BlccLbl *l)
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

BlccNode *parse_switch(BlccParser *p)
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
