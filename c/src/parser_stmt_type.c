/*
 * c/src/parser_stmt_type.c — the LOCAL narrow type mirror (the §2.4e qualifier view + volatile final host) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
BlccNode *blcc_unqual(BlccNode *ty);

extern int strcmp(const char *a, const char *b);

/* ---- the LOCAL narrow type mirror (the §2.4e qualifier view) ----------
 * The §2.4e volatile-final qualifier view reads THIS narrow twin (it
 * wants the RAW member/var types with quals — a different face from
 * the promotion mirror). Since T5e the FULL era light expr_type mirror
 * ships in c/src/expr_parser.c and drives the switch widths and the
 * fold; anything that cannot be typed answers the era None (§2.12 safe
 * direction, never a guessed type). */

BlccNode *ps_mk_builtin(BlccParser *p, const char *name)
{
	BlccNode *n = blcc_ast_new(p->c, BLCC_AST_BUILTIN_TYPE, 0, 0, 0);

	if (n != 0) {
		n->text = name;
	}
	return n;
}

/* era _promote_light: the narrow scalars promote to int (LP64 §2.2). */
static BlccNode *promote_light(BlccParser *p, BlccNode *ty)
{
	const char *nm;

	if (ty == 0 || ty->kind != BLCC_AST_BUILTIN_TYPE) {
		return ty;
	}
	nm = ty->text;
	if (strcmp(nm, "char") == 0 || strcmp(nm, "signed char") == 0
	    || strcmp(nm, "unsigned" " char") == 0
	    || strcmp(nm, "short") == 0
	    || strcmp(nm, "unsigned" " short") == 0
	    || strcmp(nm, "_Boo" "l") == 0) {
		return ps_mk_builtin(p, "int");
	}
	return ty;
}

/* walk_fields twin: named member lookup with anonymous-member promotion
 * (the tag members table is the T5c home; wrapper kids[0] = type). */
static BlccNode *field_walk(BlccParser *p, BlccNode **m, int mn,
                            const char *field)
{
	int i;

	for (i = 0; i < mn; i++) {
		BlccNode *ty = m[i]->kids[0];

		if (m[i]->text != 0 && strcmp(m[i]->text, field) == 0) {
			return ty;
		}
		if (m[i]->text == 0 && ty->kind == BLCC_AST_STRUCT_TYPE) {
			int n2 = 0;
			BlccNode **m2 = blcc_tag_members(p, ty->text, &n2);

			if (m2 != 0) {
				BlccNode *r = field_walk(p, m2, n2, field);

				if (r != 0) {
					return r;
				}
			}
		}
	}
	return 0;
}

/* the narrow mirror (era expr_type arms the T5d corpus drives). */
static BlccNode *stmt_ety(BlccParser *p, BlccNode *n)
{
	BlccNode *ot, *base, **mm;
	BlccSym *sym;
	int mn = 0;

	if (n == 0) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_INT_LIT:
		return ps_mk_builtin(p, n->text);          /* the itype */
	case BLCC_AST_CHAR_LIT:
		return ps_mk_builtin(p, "int");
	case BLCC_AST_IDENT:
		sym = blcc_lookup(p, n->text);
		if (sym != 0 && sym->kind == BLCC_SYM_VAR) {
			return blcc_unqual(sym->ty);
		}
		return 0;
	case BLCC_AST_INCDEC:
		return stmt_ety(p, n->kids[0]);
	case BLCC_AST_UNARY:
		if (strcmp(n->text, "!") == 0) {
			ot = stmt_ety(p, n->kids[0]);
			return ot != 0 ? ps_mk_builtin(p, "int") : 0;
		}
		if (strcmp(n->text, "+") == 0
		    || strcmp(n->text, "-") == 0
		    || strcmp(n->text, "~") == 0) {
			ot = stmt_ety(p, n->kids[0]);
			if (ot != 0 && ot->kind == BLCC_AST_BUILTIN_TYPE) {
				return promote_light(p, ot);
			}
		}
		return 0;
	case BLCC_AST_SELECT:
		base = stmt_ety(p, n->kids[0]);
		if (base == 0) {
			return 0;
		}
		if (n->imm != 0 && base->kind == BLCC_AST_PTR_TYPE) {
			base = blcc_unqual(base->kids[0]);
		}
		if (base->kind != BLCC_AST_STRUCT_TYPE) {
			return 0;
		}
		mm = blcc_tag_members(p, base->text, &mn);
		if (mm == 0) {
			return 0;
		}
		return field_walk(p, mm, mn, n->text);
	default:
		return 0;
	}
}

/* era _q_volatile: top-level volatile on a type node. */
static int q_volatile(BlccNode *ty)
{
	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		if (strcmp(ty->text, "volatile") == 0) {
			return 1;
		}
		ty = ty->kids[0];
	}
	return 0;
}

/* era _qual_type_of: the QUALIFIER-KEEPING narrow view (Ident/Cast/
 * `*`-deref/Index/Select — None = no view = never volatile). */
static BlccNode *unqual_keeping(BlccNode *t)
{
	while (t != 0 && t->kind == BLCC_AST_QUALIFIED
	    && strcmp(t->text, "volatile") != 0) {
		t = t->kids[0];
	}
	if (t != 0 && (t->kind == BLCC_AST_PTR_TYPE
	    || t->kind == BLCC_AST_ARRAY_TYPE)) {
		return t->kids[0];
	}
	return 0;
}

static BlccNode *qual_type_of(BlccParser *p, BlccNode *n)
{
	BlccSym *sym;

	if (n == 0) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_IDENT:
		sym = blcc_lookup(p, n->text);
		if (sym != 0 && sym->kind == BLCC_SYM_VAR) {
			return sym->ty;               /* RAW, quals kept */
		}
		return 0;
	case BLCC_AST_CAST:
		return n->kids[0];
	case BLCC_AST_UNARY:
		if (strcmp(n->text, "*") != 0) {
			return 0;
		}
		return unqual_keeping(qual_type_of(p, n->kids[0]));
	case BLCC_AST_INDEX:
		return unqual_keeping(qual_type_of(p, n->kids[0]));
	case BLCC_AST_SELECT:
		return stmt_ety(p, n);      /* member types are RAW here */
	default:
		return 0;
	}
}

int blcc_vol_final_host(void *ud, const BlccNode *n)
{
	BlccParser *p = (BlccParser *)ud;

	return q_volatile(qual_type_of(p, (BlccNode *)n));
}
