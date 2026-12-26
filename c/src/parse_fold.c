/*
 * c/src/parse_fold.c — THE fold VALUE MODEL + the width/signedness
 * law (DESIGN-v2 §3 PARSER-SEMA row; M8 T5e): the era python-int
 * (bits, sgn) canonical, its arithmetic, pf_s64_of/pf_fv_bitlen, the
 * width/signedness law (parse_fold.py 53-109, one text) and THE wrap
 * law blcc_wrapw (the ONE home — every wrap in c/ routes through it:
 * the fold's pf_fv_wrap and parser_stmt.c's narrow adapter both ride it;
 * HY2 retired pf_fv_wrap's second restatement, card 13841). The kernel
 * arms ride parse_fold_num.c; the compat law, the flat offsetof walk,
 * the resolvers and the memfold faces ride the §3-named
 * parse_fold_compat/off1/off2/text/ops.c. §4.9: no libc include;
 * arena-only; §4.2 FP-free; values ride the i128 spellings §4.9 pins;
 * every arithmetic step runs in UNSIGNED space (signed overflow is
 * never relied on; the era python-int semantics are restated with
 * sign-magnitude helpers over __uint128_t). The era's UNBOUNDED
 * legacy raw chains beyond 2^128 wrap mod 2^128 here (DISCLOSED
 * ceiling, same family as the signed-64 Tok.imm ceiling pinned at T5d
 * and LIFTED at T3g — literals >= 2**63 ride the era-exact imm carrier,
 * Blaha/.tmp/m8-build/.tmp/T3g-evidence.md).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"

#include "blcc/parser_int.h"

/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty);
int blcc_uac_name_light(const char *ln, const char *rn, const char **out);
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_type_size_of(const char *name);
BlccI128 blcc_wrapw(BlccI128 v, int wbits, int sgn);
Fv pf_fv_wrap(Fv v, int w, int un);
Fv pf_s64_of(U128 p);
int pf_fv_bitlen(U128 v);
int pf_fold_promo_light(BlccParser *p, const BlccNode *n, int *w,
                            int *sgn);
int pf_fold_cmp_light(BlccParser *p, const BlccNode *node, int *w,
                          int *sgn);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern void *memcpy(void *d, const void *s, size_t n);
extern int memcmp(const void *a, const void *b, size_t n);
extern void *memset(void *d, int c, size_t n);
BlccI128 blcc_wrapw(BlccI128 v, int wbits, int sgn)
{
	U128 m = wbits >= 128 ? ~(U128)0 : (((U128)1) << wbits) - 1;
	U128 p = (U128)v & m;

	if (!sgn) {
		return (BlccI128)p;
	}
	if (wbits < 128) {
		U128 half = (U128)1 << (wbits - 1);

		if (p & half) {
			p -= (U128)1 << wbits;
		}
	}
	return (BlccI128)p;
}
int pf_fx_neg(Fv f)          /* era value < 0? */
{
	return f.sgn && ((I128)f.b) < 0;
}
U128 pf_fx_mag(Fv f)         /* |era value| (always fits U128) */
{
	return pf_fx_neg(f) ? (U128)0 - f.b : f.b;
}
Fv pf_mk_s(int sgn, U128 mag)   /* era value = sgn ? -mag : mag */
{
	Fv r;

	r.b = sgn ? (U128)0 - mag : mag;
	r.sgn = (sgn && mag != 0) ? 1 : 0;
	return r;
}
int pf_fx_zero(Fv f)
{
	return f.b == 0 && !pf_fx_neg(f);
}
Fv pf_fv_neg(Fv v)
{
	return pf_mk_s(pf_fx_neg(v) ^ 1, pf_fx_mag(v));
}
Fv pf_fv_add(Fv x, Fv y)
{
	int xs = pf_fx_neg(x), ys = pf_fx_neg(y);
	U128 xa = pf_fx_mag(x), ya = pf_fx_mag(y);

	if (xs == ys) {
		return pf_mk_s(xs, xa + ya);
	}
	if (xa > ya) {
		return pf_mk_s(xs, xa - ya);
	}
	if (ya > xa) {
		return pf_mk_s(ys, ya - xa);
	}
	return pf_mk_s(0, 0);
}
Fv pf_fv_sub(Fv x, Fv y)
{
	return pf_fv_add(x, pf_mk_s(pf_fx_neg(y) ^ 1, pf_fx_mag(y)));
}
Fv pf_fv_mul(Fv x, Fv y)
{
	return pf_mk_s(pf_fx_neg(x) ^ pf_fx_neg(y), pf_fx_mag(x) * pf_fx_mag(y));
}
Fv pf_fv_div(Fv x, Fv y)      /* era: truncation toward zero */
{
	return pf_mk_s(pf_fx_neg(x) ^ pf_fx_neg(y), pf_fx_mag(x) / pf_fx_mag(y));
}
Fv pf_fv_mod(Fv x, Fv y)      /* era: a - b*q  → sign of a */
{
	return pf_mk_s(pf_fx_neg(x), pf_fx_mag(x) % pf_fx_mag(y));
}
int pf_fv_cmp(Fv x, Fv y)     /* era python-int order */
{
	int xn = pf_fx_neg(x), yn = pf_fx_neg(y);
	U128 xa, ya;

	if (xn != yn) {
		return xn ? -1 : 1;
	}
	xa = pf_fx_mag(x);
	ya = pf_fx_mag(y);
	if (xa == ya) {
		return 0;
	}
	if (xa > ya) {
		return xn ? -1 : 1;
	}
	return xn ? 1 : -1;
}
Fv pf_fv_wrap(Fv v, int w, int un)
{
	Fv r;

	r.b = (U128)blcc_wrapw((BlccI128)v.b, w, !un);
	r.sgn = un ? 0 : 1;
	return r;
}
/* the era's sign-canonical 64-bit shape: ((v + 2^63) % 2^64) - 2^63
 * restated as the FULL sign-extended 128-bit pattern (the sgn==1
 * canonical means value = (I128)bits, not a zero-extended 64 chunk). */
Fv pf_s64_of(U128 p)
{
	Fv r;

	r.b = (U128)((I128)(long long)(unsigned long long)p);
	r.sgn = 1;
	return r;
}
int pf_fv_bitlen(U128 v)
{
	int n = 0;

	while (v) {
		v >>= 1;
		n++;
	}
	return n;
}
/* ---- the width/signedness law (parse_fold.py 53-109, one text) --------- */

static const char *const NO_NAME[3] = { "void", "float", "double" };
static const char *const UNSIGNED_NAMES[6] = {
	"unsigned char", "unsigned short", "unsigned int", "unsigned long",
	"unsigned long long", "unsigned __int128"
};
int blcc_is_unsigned_name(const char *nm)
{
	int i;

	for (i = 0; i < 6; i++) {
		if (strcmp(UNSIGNED_NAMES[i], nm) == 0) {
			return 1;
		}
	}
	return 0;
}
/* the ONE _RANK table (types/type_map.py, imported never copied in the
 * era; the ONE C home): int-family 1, long 2, long long 3, i128 4
 * (unsigned families rank with their signed twins); -1 for every name
 * outside the integer ranks. */
int blcc_type_rank(const char *nm)
{
	static const char *const R1[6] = {
		"char", "signed char", "unsigned char", "short",
		"unsigned short", "int"
	};
	static const char *const R1U[1] = { "unsigned int" };
	static const char *const R2[2] = { "long", "unsigned long" };
	static const char *const R3[2] = { "long long",
	                                   "unsigned long long" };
	int i;

	for (i = 0; i < 6; i++) {
		if (strcmp(R1[i], nm) == 0) {
			return 1;
		}
	}
	for (i = 0; i < 1; i++) {
		if (strcmp(R1U[i], nm) == 0) {
			return 1;
		}
	}
	for (i = 0; i < 2; i++) {
		if (strcmp(R2[i], nm) == 0) {
			return 2;
		}
		if (strcmp(R3[i], nm) == 0) {
			return 3;
		}
	}
	if (strcmp(nm, "__int128") == 0
	    || strcmp(nm, "unsigned __int128") == 0) {
		return 4;
	}
	return -1;
}
static int is_i128_name(const char *nm)
{
	return strcmp(nm, "__int128") == 0
	    || strcmp(nm, "unsigned __int128") == 0;
}
static int is_no_name(const char *nm)
{
	return strcmp(NO_NAME[0], nm) == 0 || strcmp(NO_NAME[1], nm) == 0
	    || strcmp(NO_NAME[2], nm) == 0;
}
/* parse_fold.py:55 _fold_w_light — 0 is the era None (legacy law). */
static int fold_w_light(BlccNode *ty, int *w, int *sgn)
{
	long s;

	if (ty == 0 || ty->kind != BLCC_AST_BUILTIN_TYPE || ty->text == 0
	    || blcc_type_size_of(ty->text) < 0 || is_no_name(ty->text)) {
		return 0;
	}
	*sgn = !blcc_is_unsigned_name(ty->text) ? 1 : 0;
	if (is_i128_name(ty->text)) {
		*w = 128;
		return 1;
	}
	s = blcc_type_size_of(ty->text);
	*w = (int)(8 * s);
	return 1;
}
int pf_fold_ty_light(BlccParser *p, const BlccNode *n, int *w, int *sgn)
{
	BlccNode *ty = blcc_expr_type_light(p, n);

	if (ty == 0) {
		return 0;
	}
	return fold_w_light(blcc_unqual(ty), w, sgn);
}
int pf_fold_promo_light(BlccParser *p, const BlccNode *n, int *w,
                            int *sgn)
{
	BlccNode *ty = blcc_expr_type_light(p, n);

	if (ty == 0) {
		return 0;
	}
	return fold_w_light(blcc_promote_light(p, blcc_unqual(ty)), w, sgn);
}
/* _fold_cmp_light (parse_fold.py:91): the comparison's COMMON-type
 * carrier; the UAC text rides the ONE mirror home (era _uac_name_light,
 * one text two callers). */
int pf_fold_cmp_light(BlccParser *p, const BlccNode *node, int *w,
                          int *sgn)
{
	BlccNode *lt = blcc_expr_type_light(p, node->kids[0]);
	BlccNode *rt = blcc_expr_type_light(p, node->kids[1]);
	const char *nm;
	BlccNode q;

	memset(&q, 0, sizeof(q));
	q.kind = BLCC_AST_BUILTIN_TYPE;

	if (lt == 0 || rt == 0) {
		return 0;
	}
	lt = blcc_promote_light(p, blcc_unqual(lt));
	rt = blcc_promote_light(p, blcc_unqual(rt));
	if (lt == 0 || rt == 0 || lt->kind != BLCC_AST_BUILTIN_TYPE
	    || rt->kind != BLCC_AST_BUILTIN_TYPE) {
		return 0;
	}
	if (blcc_uac_name_light(lt->text, rt->text, &nm) == 0) {
		return 0;
	}
	q.text = nm;
	return fold_w_light(&q, w, sgn);
}
int pf_node_is_type_kind(const BlccNode *n)
{
	if (n == 0) {
		return 0;
	}
	switch (n->kind) {
	case BLCC_AST_BUILTIN_TYPE:
	case BLCC_AST_PTR_TYPE:
	case BLCC_AST_ARRAY_TYPE:
	case BLCC_AST_FUNC_TYPE:
	case BLCC_AST_STRUCT_TYPE:
	case BLCC_AST_QUALIFIED:
		return 1;
	default:
		return 0;
	}
}
int pf_call_named(const BlccNode *n, const char *nm)
{
	return n->kind == BLCC_AST_CALL && n->n_kids >= 1
	    && n->kids[0]->kind == BLCC_AST_IDENT
	    && n->kids[0]->text != 0 && strcmp(n->kids[0]->text, nm) == 0;
}
