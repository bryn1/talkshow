/*
 * c/src/parser_stmt_width.c — the control-width stack + label conversion (the TypeMap._wrapw TWIN that routes to blcc_wrapw — the wrap law itself has ONE home) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty);
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_type_size_of(const char *name);
int switch_label_width(BlccParser *p, BlccNode *control,
                              long *width, int *signedness);
BlccI128 blcc_wrapw(BlccI128 v, int wbits, int sgn);
int blcc_is_unsigned_name(const char *nm);

extern int strcmp(const char *a, const char *b);

/* era _switch_label_width: the (width,signedness) of the PROMOTED
 * control; 0 = cannot name an integer scalar → labels UN-converted. */
int switch_label_width(BlccParser *p, BlccNode *control,
                              long *width, int *signedness)
{
	BlccNode *src = blcc_expr_type_light(p, control);
	BlccNode *ty;
	long sz;

	if (src == 0) {
		return 0;
	}
	ty = blcc_promote_light(p, blcc_unqual(src));
	if (ty == 0 || ty->kind != BLCC_AST_BUILTIN_TYPE) {
		return 0;
	}
	if (strcmp(ty->text, "void") == 0
	    || strcmp(ty->text, "float") == 0
	    || strcmp(ty->text, "double") == 0) {
		return 0;
	}
	if (strcmp(ty->text, "__int128") == 0
	    || strcmp(ty->text, "unsigned " "__int128") == 0) {
		*width = 128;
		*signedness = !blcc_is_unsigned_name(ty->text);
		return 1;
	}
	sz = blcc_type_size_of(ty->text);
	if (sz <= 0) {
		return 0;
	}
	*width = 8 * sz;
	*signedness = !blcc_is_unsigned_name(ty->text);
	return 1;
}

/* era TypeMap._wrapw (type_map.py:242): mask + sign-extend; the 128
 * spelling is the native __int128 identity (the era's own arithmetic). */
static long wrapw(long v, long wbits, int signed_)
{
	return (long)(long long)(unsigned __int128)blcc_wrapw(
	    (__int128_t)v, (int)wbits, signed_);
}

/* era _case_to_control: convert a label to the innermost open switch
 * (a None width slot answers the raw value, era law). */
long to_control(BlccParser *p, long v)
{
	long w;

	if (p->n_case_w == 0) {
		return v;
	}
	w = p->case_w[p->n_case_w - 1];
	if (w == 0) {
		return v;
	}
	return wrapw(v, w, p->case_s[p->n_case_w - 1]);
}

int case_w_push(BlccParser *p, long w, int sgn)
{
	if (p->n_case_w >= p->cap_case_w) {
		void *v = blcc_grow(p, (void *)p->case_w, &p->cap_case_w,
		    p->n_case_w + 9, sizeof(long));
		void *u;

		if (v == 0) {
			return 0;
		}
		p->case_w = (long *)v;
		/* the paired signs array rides its OWN capacity window
		 * (blcc_grow answers the ptr UNCHANGED when need <= cap —
		 * sharing one cap would strand the fresh buffer at 0). */
		u = blcc_grow(p, (void *)p->case_s, &p->cap_case_s,
		    p->n_case_w + 9, sizeof(int));
		if (u == 0) {
			return 0;
		}
		p->case_s = (int *)u;
	}
	p->case_w[p->n_case_w] = w;
	p->case_s[p->n_case_w] = sgn;
	p->n_case_w++;
	return 1;
}
