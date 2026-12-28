/*
 * c/src/parser_decl_type.c — _base_type_core: the commutative spec-word machine (the ONE type-specifier law text) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_perr_m(BlccParser *p, const Tok *t, const char *pre,
                 const char *nm, const char *post);
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
int blcc_is_typename(BlccParser *p, const char *name);
BlccNode *pd_mk_builtin(BlccParser *p, const Tok *t, const char *name);
Tok *pd_expect_punct(BlccParser *p, const char *text);
int pd_is_qual_tok(Tok *t);
void pd_take_qualifiers(BlccParser *p, QualPair *out, int *n);
int blcc_starts_decl(BlccParser *p);
int blcc_at_attr(BlccParser *p);
int blcc_at_extension(BlccParser *p);
int blcc_skip_gnu_attrs(BlccParser *p, BlccAttrSink *sink);
BlccNode *pd_parse_type_cast(BlccParser *p);
BlccNode *pd_xexpr(BlccParser *p);
int pd_base_type_core(BlccParser *p, QualPair *quals, int *nq,
                          BlccAttrSink *sink, BlccNode **out);
int parse_struct_type(BlccParser *p, BlccNode **out);
int parse_enum_type(BlccParser *p, BlccNode **out);

extern int strcmp(const char *a, const char *b);
extern char *strncpy(char *d, const char *s, size_t n);
extern char *strncat(char *d, const char *s, size_t n);



/* era pd_base_type_core: the commutative spec-word machine. */
int pd_base_type_core(BlccParser *p, QualPair *quals, int *nq,
                          BlccAttrSink *sink, BlccNode **out)
{
	int longs = 0, unsigned_ = 0, signed_ = 0, is_bool = 0, is_void = 0;
	int has_char = 0, has_short = 0, has_int = 0, has_i128 = 0;
	Tok *t;

	/* re-enter head: attrs before the type word */
	while (blcc_at_attr(p) || blcc_at_extension(p)) {
		if (!blcc_skip_gnu_attrs(p, sink)) {
			return 0;
		}
	}
	/* Leading qualifiers ride BEFORE the type-word dispatch (the
	 * Python _base_type_core face): `const struct S` / `const
	 * typeof(x)` must reach the struct/typeof arms, not fall into
	 * the spec-word loop (T11-pre gap 2). */
	if (pd_is_qual_tok(PEEK())) {
		pd_take_qualifiers(p, quals, nq);
		while (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p, sink)) {
				return 0;
			}
		}
	}
	t = PEEK();
	if (t->kind == BLCC_TOK_KW) {
		if (strcmp(t->text, "float") == 0
		    || strcmp(t->text, "double") == 0) {
			NEXT();              /* §1 row 14: storage parses */
			*out = pd_mk_builtin(p, t, t->text);
			return *out != 0;
		}
		if (strcmp(t->text, "typeof") == 0
		    || strcmp(t->text, "__typeof__") == 0
		    || strcmp(t->text, "__typeof") == 0) {
			BlccNode *operand;
			BlccNode *node;

			NEXT();
			if (pd_expect_punct(p, "(") == 0) {
				return 0;
			}
			if (blcc_starts_decl(p)) {
				/* the TYPE spelling materializes (M4
				 * W-AG COMMIT-TYPE law). */
				*out = pd_parse_type_cast(p);
				if (*out == 0) {
					return 0;
				}
				return pd_expect_punct(p, ")") != 0;
			}
			/* the EXPR spelling (T11-pre gap 1): mint a
			 * TYPE_OF node carrying the operand expression;
			 * pd_parse_base_type resolves it through the
			 * light type mirror (never evaluated). */
			operand = pd_xexpr(p);
			if (operand == 0) {
				return 0;
			}
			if (pd_expect_punct(p, ")") == 0) {
				return 0;
			}
			node = blcc_ast_new(p->c, BLCC_AST_TYPE_OF, 0,
			    t->line, t->col);
			if (node == 0) {
				return 0;
			}
			blcc_ast_add(p->c, node, operand);
			*out = node;
			return 1;
		}
		if (strcmp(t->text, "struct") == 0
		    || strcmp(t->text, "union") == 0) {
			return parse_struct_type(p, out);
		}
		if (strcmp(t->text, "enum") == 0) {
			return parse_enum_type(p, out);
		}
	}
	/* the commutative spec-word loop */
	while (1) {
		while (blcc_at_attr(p) || blcc_at_extension(p)) {
			if (!blcc_skip_gnu_attrs(p, sink)) {
				return 0;
			}
		}
		while (pd_is_qual_tok(PEEK())) {
			pd_take_qualifiers(p, quals, nq);
			while (blcc_at_attr(p) || blcc_at_extension(p)) {
				if (!blcc_skip_gnu_attrs(p, sink)) {
					return 0;
				}
			}
		}
		t = PEEK();
		if (t->kind != BLCC_TOK_KW) {
			break;
		}
		if (strcmp(t->text, "void") == 0) {
			if (is_void) {
				blcc_sema_tok(p, t, "'void' repeated is a "
				    "gcc ERROR (\xc2\xa7" "1 row 2)");
				return 0;
			}
			is_void = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "_" "Bool") == 0) {
			if (is_bool) {
				blcc_sema_tok(p, t, "two or more data types "
				    "in declaration specifiers ('_" "Bool' "
				    "repeated) is a gcc ERROR "
				    "(\xc2\xa7" "1 row 2)");
				return 0;
			}
			if (unsigned_ || signed_) {
				blcc_sema_tok(p, t, "mixing a sign specifier "
				    "with '_" "Bool' is a gcc ERROR "
				    "(\xc2\xa7" "1 row 2: both 'unsigned' "
				    "and '_" "Bool' in declaration "
				    "specifiers)");
				return 0;
			}
			is_bool = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "unsigned") == 0) {
			if (is_bool || unsigned_ || signed_) {
				blcc_sema_tok(p, t, blcc_msg(p,
				    "'unsigned' combined with ",
				    is_bool ? "'" "_" "Bool'"
				    : "another sign specifier",
				    " is a gcc ERROR (\xc2\xa7" "1 row 2)"));
				return 0;
			}
			unsigned_ = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "signed") == 0
		    || strcmp(t->text, "__signed__") == 0
		    || strcmp(t->text, "__signed") == 0) {
			if (is_bool || unsigned_ || signed_) {
				blcc_sema_tok(p, t, blcc_msg(p,
				    "'signed' combined with ",
				    is_bool ? "'" "_" "Bool'"
				    : "another sign specifier",
				    " is a gcc ERROR (\xc2\xa7" "1 row 2)"));
				return 0;
			}
			signed_ = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "__int128") == 0) {
			if (has_i128) {
				blcc_sema_tok(p, t, "'__int128' repeated is a "
				    "gcc ERROR (\xc2\xa7" "1 row 2)");
				return 0;
			}
			has_i128 = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "char") == 0
		    || strcmp(t->text, "short") == 0
		    || strcmp(t->text, "int") == 0) {
			int *slot = strcmp(t->text, "char") == 0 ? &has_char
			    : strcmp(t->text, "short") == 0 ? &has_short
			    : &has_int;

			if (*slot) {
				char msg[192];

				strncpy(msg, "two or more data types in "
				    "declaration specifiers (", 44);
				msg[44] = '\0';
				strncat(msg, "'", 1);
				strncat(msg, t->text, 8);
				strncat(msg, "' repeated", 10);
				strncat(msg, ") is a gcc ERROR ", 17);
				strncat(msg, "(\xc2\xa7" "1 row 2)", 9);
				blcc_sema_tok(p, t, msg);
				return 0;
			}
			*slot = 1;
			NEXT();
			continue;
		}
		if (strcmp(t->text, "long") == 0) {
			longs++;
			if (longs > 2) {
				blcc_sema_tok(p, t, "'long long long' is too "
				    "long (\xc2\xa7" "1 row 2: three or "
				    "more 'long' is a gcc ERROR)");
				return 0;
			}
			NEXT();
			continue;
		}
		break;
	}
	/* the COMPOSE tail */
	if (is_bool || is_void || has_i128 || has_char || has_short
	    || has_int || longs) {
		/* T11-pre: `int` is the filler noun of a length pair
		 * (`long int`, `short int` — era row 2467); it never
		 * counts toward the distinct-length set. */
		int lenset = (has_char ? 1 : 0) + (has_short ? 1 : 0)
		    + (longs ? 1 : 0) + (has_i128 ? 1 : 0);

		if (is_void && (unsigned_ || signed_)) {
			blcc_sema_tok(p, t, unsigned_
			    ? "both 'unsigned' and 'void' in declaration "
			      "specifiers is a gcc ERROR "
			      "(\xc2\xa7" "1 row 2)"
			    : "both 'signed' and 'void' in declaration "
			      "specifiers is a gcc ERROR "
			      "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if ((is_bool && has_i128) || (is_bool && (has_char
		    || has_short || has_int || longs))) {
			blcc_sema_tok(p, t, "two or more data types in "
			    "declaration specifiers (mixed) is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (has_i128 && (has_char || has_short || has_int || longs)) {
			blcc_sema_tok(p, t, "'__int128' combined with another "
			    "length word is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (lenset > 1) {
			/* join the length words in gcc order */
			static const char *const LENS[] = {
				"char", "short", "int", "long"
			};
			char joined[64];
			char msg[192];
			int first = 1, k;

			joined[0] = '\0';
			for (k = 0; k < 4; k++) {
				int on = k == 0 ? has_char : k == 1
				    ? has_short : k == 2 ? has_int : longs;

				if (!on) {
					continue;
				}
				if (!first) {
					strncat(joined, " and ", 5);
				}
				strncat(joined, "'", 1);
				strncat(joined, LENS[k], 8);
				strncat(joined, "'", 1);
				first = 0;
			}
			strncpy(msg, "two or more data types in "
			    "declaration specifiers (", 44);
			msg[44] = '\0';
			strncat(msg, joined, 60);
			strncat(msg, ") is a gcc ERROR ", 17);
			strncat(msg, "(\xc2\xa7" "1 row 2)", 9);
			blcc_sema_tok(p, PEEKK(0), msg);
			return 0;
		}
		if (longs && has_char) {
			blcc_sema_tok(p, PEEKK(0), "both 'long' and 'char' in "
			    "declaration specifiers is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (longs && has_short) {
			blcc_sema_tok(p, PEEKK(0), "both 'short' and 'long' in "
			    "declaration specifiers is a gcc ERROR "
			    "(\xc2\xa7" "1 row 2)");
			return 0;
		}
		if (is_bool) {
			*out = pd_mk_builtin(p, PEEK(), "_" "Bool");
			return *out != 0;
		}
		if (is_void) {
			*out = pd_mk_builtin(p, PEEK(), "void");
			return *out != 0;
		}
		if (has_i128) {
			*out = pd_mk_builtin(p, PEEK(),
			    unsigned_ ? "unsigned __int128" : "__int128");
			return *out != 0;
		}
		{
			const char *nm;
			static const char *const LNN[] = {
				"long long", "long", "short", "char", "int"
			};

			nm = LNN[longs > 1 ? 0 : longs == 1 ? 1
			    : has_short ? 2 : has_char ? 3 : 4];
			if (unsigned_) {
				*out = pd_mk_builtin(p, PEEK(),
				    blcc_msg(p, "unsigned ", nm, 0));
			} else if (signed_ && strcmp(nm, "char") == 0) {
				*out = pd_mk_builtin(p, PEEK(), "signed char");
			} else {
				*out = pd_mk_builtin(p, PEEK(), nm);
			}
			return *out != 0;
		}
	}
	t = PEEK();
	if (t->kind == BLCC_TOK_ID && blcc_is_typename(p, t->text)) {
		BlccSym *s = blcc_lookup(p, t->text);
		BlccNode *base = s->ty;

		NEXT();
		if (unsigned_ && base != 0
		    && base->kind == BLCC_AST_BUILTIN_TYPE
		    && (strcmp(base->text, "char") == 0
		        || strcmp(base->text, "short") == 0
		        || strcmp(base->text, "int") == 0
		        || strcmp(base->text, "long") == 0
		        || strcmp(base->text, "long long") == 0)) {
			/* the typedef carries the base; compose the
			 * unsigned view. */
			*out = pd_mk_builtin(p, t,
			    blcc_msg(p, "unsigned ", base->text, 0));
			return *out != 0;
		}
		*out = base;
		return *out != 0;
	}
	if (unsigned_ || signed_) {
		/* bare sign word */
		*out = pd_mk_builtin(p, t, unsigned_ ? "unsigned" " int" : "int");
		return *out != 0;
	}
	blcc_perr_m(p, t, "expected a type", 0, 0);
	return 0;
}
