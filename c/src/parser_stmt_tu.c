/*
 * c/src/parser_stmt_tu.c — the translation-unit face (file-scope asm, W-L drain) + the era _ext_refs W-U deferral ledger (T5d records + binds) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
                     BlccNode *ty, BlccNode *fty, long val, const Tok *at);
Tok *sp_expect_punct(BlccParser *p, const char *text);
int arr_add(BlccParser *p, BlccArr *a, BlccNode *x);
void blcc_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                      BlccNode *ty);
int blcc_starts_decl(BlccParser *p);
int blcc_parse_decl(BlccParser *p, int at_file, BlccNode ***out,
                    int *n_out);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);
extern char *strncpy(char *d, const char *s, size_t n);

/* ---- era _ext_refs: the W-U deferral ledger (T5d: RECORDS + binds) ---- */

void blcc_ext_ref_add(BlccParser *p, const char *name, const Tok *at,
                      BlccNode *ty)
{
	int i;

	for (i = 0; i < p->n_ext_refs; i++) {   /* setdefault: FIRST wins */
		if (strcmp(p->ext_refs[i].name, name) == 0) {
			return;
		}
	}
	if (p->n_ext_refs >= p->cap_ext_refs) {
		void *v = blcc_grow(p, (void *)p->ext_refs,
		    &p->cap_ext_refs, p->n_ext_refs + 9,
		    sizeof(*p->ext_refs));

		if (v == 0) {
			return;
		}
		p->ext_refs = (struct BlccExtRef *)v;
	}
	p->ext_refs[p->n_ext_refs].name = name;
	p->ext_refs[p->n_ext_refs].line = at->line;
	p->ext_refs[p->n_ext_refs].col = at->col;
	p->ext_refs[p->n_ext_refs].ty = ty;
	p->n_ext_refs++;
}

/* ---- parse_translation_unit (file-scope asm, W-L drain, W-U bind) ------ */

int blcc_parse_tu(BlccParser *p, BlccNode **out)
{
	BlccArr decls;
	Tok *eof, *pos, *t;
	BlccNode *tu;
	long i, j;

	memset(&decls, 0, sizeof(decls));
	while (PEEK()->kind != BLCC_TOK_EOF) {
		if (ACC_P(";")) {
			continue;
		}
		t = PEEK();
		if ((t->kind == BLCC_TOK_ID || t->kind == BLCC_TOK_KW)
		    && (strcmp(t->text, "asm") == 0
		    || strcmp(t->text, "__asm__") == 0)) {
			char *buf = 0;
			size_t used = 0, cap = 0, vl = 0;
			BlccNode *ta;
			Tok *v;

			pos = NEXT();
			v = PEEK();
			if (strcmp(v->text, "volatile") == 0
			    || strcmp(v->text, "__volatile__") == 0) {
				blcc_perr(p, v, "file-scope asm cannot "
				    "be 'volatile' (gcc rc1 law, MC 126"
				    "87)");
				return 2;
			}
			if (sp_expect_punct(p, "(") == 0) {
				return 2;
			}
			for (;;) {
				Tok *st = PEEK();
				char *piece, *nb;

				if (st->kind != BLCC_TOK_STR) {
					blcc_perr(p, st, "file-scope asm "
					    "takes exactly string "
					    "literals \xe2\x80\x94 "
					    "operands/expressions are "
					    "gcc rc1 here (MC 12687)");
					return 2;
				}
				piece = blcc_lex_str_value(p->c, st, &vl);
				if (piece == 0) {
					piece = (char *)st->text;
					vl = st->len;
				}
				if (used + vl + 1 > cap) {
					size_t nc = cap ? cap * 2 : 128;

					while (used + vl + 1 > nc) {
						nc *= 2;
					}
					nb = (char *)blcc_arena_alloc(
					    &p->c->arena, nc);
					if (nb == 0) {
						return 2;
					}
					if (buf != 0) {
						strncpy(nb, buf, used);
					}
					nb[used] = '\0';
					buf = nb;
					cap = nc;
				}
				strncpy(buf + used, piece, vl);
				used += vl;
				buf[used] = '\0';
				NEXT();
				if (!ACC_P(",")) {
					break;
				}
			}
			if (sp_expect_punct(p, ")") == 0) {
				return 2;
			}
			if (sp_expect_punct(p, ";") == 0) {
				return 2;
			}
			ta = blcc_ast_new(p->c, BLCC_AST_TOP_ASM, 0,
			    pos->line, pos->col);
			if (ta == 0) {
				return 2;
			}
			ta->text = buf != 0 ? buf : "";
			ta->len = used;
			if (arr_add(p, &decls, ta) == 0) {
				return 2;
			}
			continue;
		}
		if (blcc_starts_decl(p)) {
			BlccNode **arr = 0;
			int na = 0;

			if (blcc_parse_decl(p, 1, &arr, &na) != 0) {
				return 2;
			}
			for (j = 0; j < na; j++) {
				if (arr_add(p, &decls, arr[j]) == 0) {
					return 2;
				}
			}
			continue;
		}
		blcc_perr(p, PEEK(), "expected a top-level declaration");
		return 2;
	}
	for (i = 0; i < p->n_pending; i++) {
		if (arr_add(p, &decls, p->pending[i]) == 0) {
			return 2;
		}
	}
	p->n_pending = 0;
	for (i = 0; i < p->n_ext_refs; i++) {
		if (blcc_lookup(p, p->ext_refs[i].name) != 0) {
			continue;
		}
		{
			BlccNode *vd = blcc_ast_new(p->c,
			    BLCC_AST_VAR_DECL, 0, p->ext_refs[i].line,
			    p->ext_refs[i].col);

			if (vd == 0) {
				return 2;
			}
			vd->text = p->ext_refs[i].name;
			vd->imm = 2;                       /* is_extern */
			blcc_ast_add(p->c, vd, p->ext_refs[i].ty);
			if (arr_add(p, &decls, vd) == 0) {
				return 2;
			}
			blcc_define(p, p->ext_refs[i].name, BLCC_SYM_VAR,
			    p->ext_refs[i].ty, 0, 0, 0);
		}
	}
	p->n_ext_refs = 0;
	eof = PEEK();
	tu = blcc_ast_new(p->c, BLCC_AST_TRANSLATION_UNIT, 0, eof->line,
	    eof->col);
	if (tu == 0) {
		return 2;
	}
	for (i = 0; i < decls.n; i++) {
		blcc_ast_add(p->c, tu, decls.v[i]);
	}
	*out = tu;
	return 0;
}
