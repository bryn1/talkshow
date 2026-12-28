/*
 * c/src/parser_decl_init.c — initializers (era pd_parse_initializer + designators): the designator list, the initializer reader, the desig accessors (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/arena.h"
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
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
Tok *pd_expect_punct(BlccParser *p, const char *text);
Tok *pd_expect_id(BlccParser *p);
BlccNode *pd_xexpr(BlccParser *p);
BlccNode *pd_parse_initializer(BlccParser *p);

extern char *strncpy(char *d, const char *s, size_t n);

/* ---- initializers (era pd_parse_initializer + designators) ----------------- */


/* desig display-string forms (the serializer face pinned by the
 * differential): items joined '|', f:x / i:N / r:A-B, non-literal '!'. */
void pd_fmt_idx(BlccParser *p, BlccNode *n, const char **out)
{
	long v;

	if (n != 0 && blcc_fold_truthy(p, n, &v)) {
		char tmp[24];
		char *d;
		int i = 0, m = 0;
		int neg = v < 0;

		if (neg) {
			v = -v;
		}
		while (1) {
			tmp[m++] = (char)('0' + v % 10);
			v /= 10;
			if (v == 0) {
				break;
			}
		}
		d = blcc_arena_alloc(&p->c->arena, m + 2);
		if (d == 0) {
			*out = "!";
			return;
		}
		if (neg) {
			d[i++] = '-';
		}
		while (m > 0) {
			d[i++] = tmp[--m];
		}
		d[i] = '\0';
		*out = d;
		return;
	}
	*out = "!";
}

/* returns a Desig node chain (nested single-item) + display text. */
static int parse_designators(BlccParser *p, BlccNode **out)
{
	Tok *lb;
	BlccNode *node;

	if (ACC_P(".")) {
		Tok *id = pd_expect_id(p);

		if (id == 0) {
			return 0;
		}
		if (!parse_designators(p, &node)) {
			return 0;
		}
		{
			/* ONE node per designator segment (era list
			 * shape): the head text carries the FULL display
			 * chain, kids[0] rides the deeper segment or the
			 * value — so norm can peel one level. */
			BlccNode *d = blcc_ast_new(p->c, BLCC_AST_DESIG, 0,
			    id->line, id->col);

			if (d == 0) {
				return 0;
			}
			d->imm = 0;                    /* item f */
			d->text = node->kind == BLCC_AST_DESIG
			    ? blcc_msg(p, "f:", id->text,
			        blcc_msg(p, "|", node->text, 0))
			    : blcc_msg(p, "f:", id->text, 0);
			blcc_ast_add(p->c, d, node);
			*out = d;
		}
		return 1;
	}
	lb = 0;
	if (AT_P("[")) {
		Tok *brk = NEXT();
		BlccNode *lo, *hi = 0;

		lo = pd_xexpr(p);
		if (lo == 0) {
			return 0;
		}
		if (ACC_P("...")) {
			hi = pd_xexpr(p);
			if (hi == 0) {
				return 0;
			}
		}
		if (pd_expect_punct(p, "]") == 0) {
			return 0;
		}
		if (!parse_designators(p, &node)) {
			return 0;
		}
		{
			const char *a, *b, *dis;

			pd_fmt_idx(p, lo, &a);
			if (hi != 0) {
				pd_fmt_idx(p, hi, &b);
				dis = blcc_msg(p, "r:", a,
				    blcc_msg(p, "-", b, 0));
			} else {
				dis = blcc_msg(p, "i:", a, 0);
			}
			{
				BlccNode *d = blcc_ast_new(p->c,
				    BLCC_AST_DESIG, 0, brk->line,
				    brk->col);

				if (d == 0) {
					return 0;
				}
				d->imm = hi != 0 ? 2 : 1;  /* r : i */
				d->text = node->kind == BLCC_AST_DESIG
				    ? blcc_msg(p, dis, "|", node->text)
				    : dis;
				blcc_ast_add(p->c, d, node);
				blcc_ast_add(p->c, d, lo);
				if (hi != 0) {
					blcc_ast_add(p->c, d, hi);
				}
				*out = d;
			}
		}
		return 1;
	}
	/* the chain ends: era expects '=' and the VALUE rides the leaf
	 * (kids[0] of the innermost Desig — always in slot order). */
	if (pd_expect_punct(p, "=") == 0) {
		return 0;
	}
	*out = pd_parse_initializer(p);
	return *out != 0 ? 1 : 0;
}

/* era pd_parse_initializer: pos = the '{' token (InitList/Desig ride it). */
static void set_desig_pos(BlccNode *d, const Tok *brace)
{
	while (d != 0 && d->kind == BLCC_AST_DESIG) {
		d->line = brace->line;
		d->col = brace->col;
		if (d->n_kids == 0 || d->kids[0]->kind != BLCC_AST_DESIG) {
			break;
		}
		d = d->kids[0];
	}
}

BlccNode *pd_parse_initializer(BlccParser *p)
{
	Tok *pos = PEEK();

	if (AT_P("{")) {
		Tok *brace = NEXT();
		BlccNode *list;
		/* T11-pre: growable (was items[64] — a >64-item list
		 * smashed the stack frame). */
		BlccNode **items = 0;
		int n = 0, items_cap = 0;

		while (!AT_P("}")) {
			if (AT_P(".") || AT_P("[")) {
				BlccNode *chain;

				if (!parse_designators(p, &chain)) {
					return 0;
				}
				if (chain == 0) {
					blcc_perr(p, PEEK(), "designator "
					    "expected "
					    "(\xc2\xa7""1 row 10)");
					return 0;
				}
				set_desig_pos(chain, brace);
				items = blcc_grow(p, items, &items_cap,
				    n + 1, sizeof(BlccNode *));
				if (items == 0) {
					return 0;
				}
				items[n++] = chain;
			} else {
				BlccNode *it = pd_parse_initializer(p);

				if (it == 0) {
					return 0;
				}
				items = blcc_grow(p, items, &items_cap,
				    n + 1, sizeof(BlccNode *));
				if (items == 0) {
					return 0;
				}
				items[n++] = it;
			}
			if (!ACC_P(",")) {
				break;
			}
		}
		if (pd_expect_punct(p, "}") == 0) {
			return 0;
		}
		list = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0, pos->line,
		    pos->col);
		{
			int i;

			for (i = 0; i < n; i++) {
				blcc_ast_add(p->c, list, items[i]);
			}
		}
		return list;
	}
	return pd_xexpr(p);
}

/* ---- the §1 row 10 normalizer -------------------------------------------- */

int pd_desig_code(const BlccNode *d)
{
	return (int)d->imm;
}

BlccNode *pd_desig_value(BlccNode *d)
{
	while (d->kids[0]->kind == BLCC_AST_DESIG) {
		d = d->kids[0];
	}
	return d->kids[0];
}

/* the tail chain (kids[0] if it is a Desig), else 0. */
BlccNode *pd_desig_tail(BlccNode *d)
{
	return d->kids[0]->kind == BLCC_AST_DESIG ? d->kids[0] : 0;
}

/* f-item field name: display "f:NAME[|...]" → copy of NAME. */
const char *pd_desig_field(BlccParser *p, BlccNode *d)
{
	const char *t = d->text + 2;   /* past "f:" */
	const char *bar = 0;
	size_t l = 0;
	char *cp;

	while (t[l] != '\0' && t[l] != '|') {
		l++;
	}
	(void)bar;
	cp = blcc_arena_alloc(&p->c->arena, l + 1);
	if (cp == 0) {
		return 0;
	}
	strncpy(cp, t, l);
	cp[l] = '\0';
	return cp;
}

long pd_desig_idx(BlccParser *p, BlccNode *node, const Tok *at)
{
	long v;

	if (blcc_fold_truthy(p, node, &v) == 0) {
		blcc_sema_tok(p, at, "array designator requires a constant "
		    "index (\xc2\xa7""1 row 10)");
		return -2;
	}
	if (v < 0) {
		blcc_sema_tok(p, at, "array designator index must be "
		    "non-negative (\xc2\xa7""1 row 10)");
		return -2;
	}
	return v;
}
