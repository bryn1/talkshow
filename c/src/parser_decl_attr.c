/*
 * c/src/parser_decl_attr.c — the §1 row 9 attribute machine (_skip_gnu_attrs + the W-J/W-K attribute-declaration law) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
const char *blcc_strip_us(BlccParser *p, const char *text);
void blcc_sink_add(BlccParser *p, BlccAttrSink *sink, const char *nm,
                   BlccNode *arg, const char *str);
Tok *pd_expect_punct(BlccParser *p, const char *text);
BlccNode *pd_xexpr(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_at_extension(BlccParser *p);
const char *pd_mode_name(BlccParser *p, const char *text);
int pd_in_layout(const char *nm);
int blcc_attr_decl_law(BlccParser *p, BlccAttrSink *sink, int at_file,
                         const Tok *pos, int prev_ft);

extern int strcmp(const char *a, const char *b);
extern char *strncpy(char *d, const char *s, size_t n);
extern char *strncat(char *d, const char *s, size_t n);

/* era _skip_gnu_attrs(sink): sink==0 = the no-sink posture. */
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink)
{
	Tok *tok, *name_tok, *mtok, *sn, *tgt;

	while (blcc_at_extension(p)) {
		NEXT();                        /* GNU no-op marker */
	}
	while (blcc_at_attr(p)) {
		tok = NEXT();
		if (pd_expect_punct(p, "(") == 0) {
			return 0;
		}
		if (pd_expect_punct(p, "(") == 0) {
			return 0;
		}
		while (!AT_P(")")) {
			name_tok = PEEK();
			if (name_tok->kind != BLCC_TOK_ID
			    && name_tok->kind != BLCC_TOK_KW) {
				blcc_perr_m(p, name_tok, "malformed "
				    "'__attribute__' list (\xc2\xa7"
				    "1 row 9)", 0, 0);
				return 0;
			}
			const char *nm = blcc_strip_us(p, name_tok->text);

			if (strcmp(nm, "mode") == 0) {
				if (sink == 0) {
					blcc_sema_f(p, tok, name_tok->text,
					    "'__attribute__((mode))' "
					    "changes type width (measured "
					    "mode(__word__) on int is "
					    "sizeof 8) and is not in the "
					    "subset (\xc2\xa7" "1 row 9)");
					return 0;
				}
				NEXT();          /* the attribute name */
				if (!ACC_P("(")) {
					blcc_perr_m(p, name_tok, "'mode' "
					    "attribute requires a "
					    "machine-mode argument "
					    "(\xc2\xa7" "1 row 9)", 0, 0);
					return 0;
				}
				mtok = PEEK();
				if (mtok->kind != BLCC_TOK_ID
				    && mtok->kind != BLCC_TOK_KW) {
					blcc_perr_m(p, mtok, "'mode' attribute "
					    "needs a machine-mode name "
					    "(\xc2\xa7" "1 row 9)", 0, 0);
					return 0;
				}
				blcc_sink_add(p, sink, "mode", 0,
				    pd_mode_name(p, mtok->text));
				NEXT();
				if (pd_expect_punct(p, ")") == 0) {
					return 0;
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (pd_in_layout(nm) && sink == 0) {
				char msg[192];

				if (strcmp(nm, "aligned_with") == 0) {
					strncpy(msg, "'__attribute__"
					    "((aligned_with))' is a "
					    "layout-class attribute and "
					    "is not in the subset ", 71);
					msg[71] = '\0';
					strncat(msg, "(\xc2\xa7" "1 row 9)", 9);
				} else {
					strncpy(msg, "'__attribute__(("
					    , 18);
					msg[18] = '\0';
					strncat(msg, nm, 24);
					strncat(msg, "))' is a layout-class "
					    "attribute and is not in the "
					    "subset ", 55);
					strncat(msg, "(\xc2\xa7" "1 row 9)",
					    9);
				}
				blcc_sema_f(p, tok, name_tok->text, msg);
				return 0;
			}
			if (strcmp(nm, "aligned_with") == 0) {
				/* 0 sites in the whole 5.10 tree: the
				 * honest LOUD class survives the M42 layout rule
				 * (fires WITH a sink too). */
				blcc_sema_f(p, tok, name_tok->text,
				    "'__attribute__((aligned_with))' "
				    "is a layout-class attribute and "
				    "is not in the subset "
				    "(\xc2\xa7" "1 row 9)");
				return 0;
			}
			if (pd_in_layout(nm)) {
				NEXT();          /* consume the name */
				if (strcmp(nm, "aligned") == 0) {
					BlccNode *arg = 0;

					if (ACC_P("(")) {
						arg = pd_xexpr(p);
					(void)0;
						if (arg == 0) {
							return 0;
						}
						if (pd_expect_punct(p,
						    ")") == 0) {
							return 0;
						}
					}
					blcc_sink_add(p, sink, "aligned",
					    arg, 0);
				} else {
					if (ACC_P("(")) {
						if (pd_expect_punct(p, ")")
						    == 0) {
							return 0;
						}
					}
					blcc_sink_add(p, sink,
					    strcmp(nm, "packed") == 0
					    ? "packed" : nm, 0, 0);
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			NEXT();                  /* generic consume */
			if (strcmp(nm, "alias") == 0 && sink != 0) {
				if (pd_expect_punct(p, "(") == 0) {
					return 0;
				}
				tgt = NEXT();
				if (tgt->kind != BLCC_TOK_STR) {
					blcc_perr_m(p, tgt, "'alias' "
					    "attribute needs a string "
					    "target name ", 0, 0);
					return 0;
				}
				if (pd_expect_punct(p, ")") == 0) {
					return 0;
				}
				/* strip the quote face (era text[1:-1]) */
				{
					char *d = blcc_arena_alloc(
					    &p->c->arena, tgt->len);

					if (d == 0) {
						return 0;
					}
					strncpy(d, tgt->text + 1,
					    tgt->len - 2);
					d[tgt->len - 2] = '\0';
					blcc_sink_add(p, sink, "alias", 0,
					    d);
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (strcmp(nm, "section") == 0 && sink != 0) {
				if (pd_expect_punct(p, "(") == 0) {
					return 0;
				}
				sn = NEXT();
				if (sn->kind != BLCC_TOK_STR) {
					blcc_perr_m(p, sn, "'section' "
					    "attribute argument not a "
					    "string constant "
					    "(\xc2\xa7" "1 row 9)", 0, 0);
					return 0;
				}
				if (pd_expect_punct(p, ")") == 0) {
					return 0;
				}
				{
					char *d = blcc_arena_alloc(
					    &p->c->arena, sn->len);

					if (d == 0) {
						return 0;
					}
					strncpy(d, sn->text + 1,
					    sn->len - 2);
					d[sn->len - 2] = '\0';
					blcc_sink_add(p, sink, "section", 0,
					    d);
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if (strcmp(nm, "fallthrough") == 0 && sink != 0) {
				blcc_sink_add(p, sink, "fallthrough", 0, 0);
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			if ((strcmp(nm, "used") == 0
			        || strcmp(nm, "weak") == 0)
			    && sink != 0) {
				/* the era capture law (parser_core.py
				 * 2004/2015): the emission-forcing `used`
				 * and the weak-BINDING `weak` ride the
				 * owner sink (M4b K1a / M4 W-LINK-1); the
				 * optional-paren consume below still runs
				 * through the ignore-class tail. T6a
				 * (card 13844): codegen's liveness roots
				 * and the .weak emission read this. */
				blcc_sink_add(p, sink, nm, 0, 0);
			}
			if (strcmp(nm, "used") == 0 || strcmp(nm, "weak") == 0
			    || strcmp(nm, "const") == 0
			    || strcmp(nm, "pure") == 0
			    || strcmp(nm, "inline") == 0
			    || strcmp(nm, "gnu_inline") == 0
			    || strcmp(nm, "unused") == 0
			    || strcmp(nm, "cold") == 0
			    || strcmp(nm, "noreturn") == 0
			    || strcmp(nm, "error") == 0
			    || strcmp(nm, "hidden") == 0
			    || strcmp(nm, "visible") == 0
			    || strcmp(nm, "nothrow") == 0) {
				/* ignore class: optional (...) consume */
				if (ACC_P("(")) {
					int depth = 1;

					while (depth > 0
					    && PEEK()->kind
					        != BLCC_TOK_EOF) {
						Tok *t = NEXT();

						if (t->kind
						    == BLCC_TOK_PUNCT
						    && strcmp(t->text,
						    "(") == 0) {
							depth++;
						} else if (t->kind
						    == BLCC_TOK_PUNCT
						    && strcmp(t->text,
						    ")") == 0) {
							depth--;
						}
					}
				}
				if (!ACC_P(",")) {
					break;
				}
				continue;
			}
			/* unknown attr: consume ONE (...) or nothing,
			 * silent (the §1 row 9 ignore family). */
			if (ACC_P("(")) {
				int depth = 1;

				while (depth > 0 && PEEK()->kind
				    != BLCC_TOK_EOF) {
					Tok *t = NEXT();

					if (t->kind == BLCC_TOK_PUNCT
					    && strcmp(t->text,
					    "(") == 0) {
						depth++;
					} else if (t->kind == BLCC_TOK_PUNCT
					    && strcmp(t->text,
					    ")") == 0) {
						depth--;
					}
				}
			}
			if (!ACC_P(",")) {
				break;
			}
		}
		if (pd_expect_punct(p, ")") == 0) {
			return 0;
		}
		if (pd_expect_punct(p, ")") == 0) {
			return 0;
		}
	}
	return 1;
}

/* era _attr_decl_law: the ONE decider of the FT adjacency; RETURNS the
 * new _ft_run. */
int blcc_attr_decl_law(BlccParser *p, BlccAttrSink *sink, int at_file,
                         const Tok *pos, int prev_ft)
{
	int ft = 0, i;

	for (i = 0; i < sink->n; i++) {
		if (strcmp(sink->a[i].nm, "fallthrough") == 0) {
			ft = 1;
		}
	}
	if (!at_file && p->switch_depth == 0 && ft) {
		blcc_sema_f(p, pos, "fallthrough", "invalid use of attribute "
		    "'fallthrough' (\xc2\xa7" "1 row 9, measured gcc rc1 "
		    "twin)");
		return -1;   /* the raise */
	}
	if (at_file) {
		return 0;
	}
	if (!ft) {
		return prev_ft;
	}
	if (prev_ft) {
		blcc_sema_f(p, pos, "fallthrough", "invalid use of attribute "
		    "'fallthrough' \xe2\x80\x94" " a second consecutive "
		    "fallthrough attribute-declaration has no preceding "
		    "statement (gate F-1 law, gcc rc1 at the second, "
		    "ftc1/b1 grid)");
		return -1;   /* the raise */
	}
	return 1;
}
