/*
 * c/src/parse_fold.c — THE constant-fold kernel (DESIGN-v2 §3
 * PARSER-SEMA row; M8 T5e). reason: over 400 LOC — FIVE era law
 * modules (blcc/parse_fold.py 378 + types/compat_law.py 123 +
 * parser_core.py offsetof/object_size resolvers 238-580 +
 * memfold.py 231) share this home because the fold kernel consumes
 * its compat law and layout resolvers in-file; the post-T5 hygiene
 * sweep splits memfold and the offsetof resolver into their own rows
 * (ledger: .tmp/T5e-evidence.md).
 * §4.9: no libc include — usable names externed; arena-only storage;
 * no fp widths anywhere (§4.2 FP-free). Values ride the i128
 * spellings DESIGN-v2 §4.9 pins (__int128_t/__uint128_t typedef
 * spellings); every arithmetic step runs in UNSIGNED space (signed
 * overflow is never relied on; the era python-int semantics are
 * restated with sign-magnitude helpers over __uint128_t). The era's
 * UNBOUNDED legacy raw chains beyond 2^128 wrap mod 2^128 here
 * (DISCLOSED ceiling, same family as the signed-64 Tok.imm ceiling
 * already pinned at T5d).
 */
#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern void *memcpy(void *d, const void *s, size_t n);
extern int memcmp(const void *a, const void *b, size_t n);
extern void *memset(void *d, int c, size_t n);

const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
int blcc_tag_packed(BlccParser *p, const char *ident);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
long blcc_calign(BlccParser *p, BlccNode *ty);
long blcc_type_size_of(const char *name);
void blcc_perr(BlccParser *p, const Tok *t, const char *msg);

/* The light-mirror face (c/src/expr_parser.c — these era homes live IN
 * the mirror file; the fold rides them, never restates them). */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *n);
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty);
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty);
int blcc_uac_name_light(const char *ln, const char *rn, const char **out);

typedef __int128_t I128;
typedef unsigned __int128 U128;

/* ---- the era python-int value: (bits, sgn) canonical -------------------
 * sgn==1: the era value is the SIGN-EXTENDED pattern; sgn==0: the era
 * value is the raw unsigned pattern (non-negative). Every fold answer
 * lands here; printers/consumers read the same canonical. */
typedef struct { U128 b; int sgn; } Fv;

#define MASK64 (~(U128)0 >> 64)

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

static int fx_neg(Fv f)          /* era value < 0? */
{
	return f.sgn && ((I128)f.b) < 0;
}

static U128 fx_mag(Fv f)         /* |era value| (always fits U128) */
{
	return fx_neg(f) ? (U128)0 - f.b : f.b;
}

static Fv mk_s(int sgn, U128 mag)   /* era value = sgn ? -mag : mag */
{
	Fv r;

	r.b = sgn ? (U128)0 - mag : mag;
	r.sgn = (sgn && mag != 0) ? 1 : 0;
	return r;
}

static int fx_zero(Fv f)
{
	return f.b == 0 && !fx_neg(f);
}

static Fv fv_neg(Fv v)
{
	return mk_s(fx_neg(v) ^ 1, fx_mag(v));
}

static Fv fv_add(Fv x, Fv y)
{
	int xs = fx_neg(x), ys = fx_neg(y);
	U128 xa = fx_mag(x), ya = fx_mag(y);

	if (xs == ys) {
		return mk_s(xs, xa + ya);
	}
	if (xa > ya) {
		return mk_s(xs, xa - ya);
	}
	if (ya > xa) {
		return mk_s(ys, ya - xa);
	}
	return mk_s(0, 0);
}

static Fv fv_sub(Fv x, Fv y)
{
	return fv_add(x, mk_s(fx_neg(y) ^ 1, fx_mag(y)));
}

static Fv fv_mul(Fv x, Fv y)
{
	return mk_s(fx_neg(x) ^ fx_neg(y), fx_mag(x) * fx_mag(y));
}

static Fv fv_div(Fv x, Fv y)      /* era: truncation toward zero */
{
	return mk_s(fx_neg(x) ^ fx_neg(y), fx_mag(x) / fx_mag(y));
}

static Fv fv_mod(Fv x, Fv y)      /* era: a - b*q  → sign of a */
{
	return mk_s(fx_neg(x), fx_mag(x) % fx_mag(y));
}

static int fv_cmp(Fv x, Fv y)     /* era python-int order */
{
	int xn = fx_neg(x), yn = fx_neg(y);
	U128 xa, ya;

	if (xn != yn) {
		return xn ? -1 : 1;
	}
	xa = fx_mag(x);
	ya = fx_mag(y);
	if (xa == ya) {
		return 0;
	}
	if (xa > ya) {
		return xn ? -1 : 1;
	}
	return xn ? 1 : -1;
}

static Fv fv_wrap(Fv v, int w, int un)
{
	U128 m = w >= 128 ? ~(U128)0 : (((U128)1) << w) - 1;
	Fv r;

	r.b = v.b & m;
	if (un) {
		r.sgn = 0;
		return r;
	}
	if (w < 128) {
		U128 half = (U128)1 << (w - 1);

		if (r.b & half) {
			r.b -= (U128)1 << w;
		}
	}
	r.sgn = 1;
	return r;
}

/* the era's sign-canonical 64-bit shape: ((v + 2^63) % 2^64) - 2^63
 * restated as the FULL sign-extended 128-bit pattern (the sgn==1
 * canonical means value = (I128)bits, not a zero-extended 64 chunk). */
static Fv s64_of(U128 p)
{
	Fv r;

	r.b = (U128)((I128)(long long)(unsigned long long)p);
	r.sgn = 1;
	return r;
}

static int fv_bitlen(U128 v)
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

static int fold_ty_light(BlccParser *p, const BlccNode *n, int *w, int *sgn)
{
	BlccNode *ty = blcc_expr_type_light(p, n);

	if (ty == 0) {
		return 0;
	}
	return fold_w_light(blcc_unqual(ty), w, sgn);
}

static int fold_promo_light(BlccParser *p, const BlccNode *n, int *w,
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
static int fold_cmp_light(BlccParser *p, const BlccNode *node, int *w,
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

static int node_is_type_kind(const BlccNode *n)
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

static int fold_num(BlccParser *p, const BlccNode *node, Fv *out);

static int call_named(const BlccNode *n, const char *nm)
{
	return n->kind == BLCC_AST_CALL && n->n_kids >= 1
	    && n->kids[0]->kind == BLCC_AST_IDENT
	    && n->kids[0]->text != 0 && strcmp(n->kids[0]->text, nm) == 0;
}

/* types.bswap_const (the ONE era home; the C port restates the
 * mask+swap as data — disclosed): swap the WIDTH bytes of the pattern. */
static int bswap_width(const char *nm)
{
	if (strcmp(nm, "__builtin_bswap16") == 0) {
		return 16;
	}
	if (strcmp(nm, "__builtin_bswap32") == 0) {
		return 32;
	}
	if (strcmp(nm, "__builtin_bswap64") == 0) {
		return 64;
	}
	return -1;
}

static Fv bswap_const(int w, Fv a)
{
	U128 m = w >= 64 ? (~(U128)0 >> 64) : (((U128)1) << w) - 1;
	U128 v = a.b & m;
	U128 r = 0;
	int i;
	Fv res;

	for (i = 0; i < w / 8; i++) {
		r = (r << 8) | ((v >> (8 * i)) & 0xFF);
	}
	res.b = r & m;
	res.sgn = 0;
	return res;
}

/* ---- the kernel (parse_fold.py 121-369, arm for arm) -------------------- */

static int fold_num(BlccParser *p, const BlccNode *node, Fv *out)
{
	Fv v;

	if (node->kind == BLCC_AST_INT_LIT) {
		/* era _fold_num: `return node.value` — the SIGNED token
		 * value, returned raw (fold_truthy unwraps; no leaf wrap).
		 * A source literal's imm is always >=0 so the signed read
		 * is identical; a SYNTHESIZED leaf (e.g. the objsize -1
		 * sentinel) is negative and must stay negative. Literals
		 * above 2^63-1 ride the signed-64 Tok.imm ceiling
		 * (T5d-disclosed): no leg exercises one. */
		v.b = (U128)((I128)(long long)node->imm);
		v.sgn = 1;
		*out = v;
		return 1;
	}
	if (node->kind == BLCC_AST_CHAR_LIT) {
		long x = node->imm;                  /* (32, True) carrier */

		if (x > 127) {
			x -= 256;
		}
		*out = mk_s(x < 0 ? 1 : 0, x < 0 ? (U128)(0 - x) : (U128)x);
		return 1;
	}
	if (node->kind == BLCC_AST_IDENT) {
		BlccSym *s = blcc_lookup(p, node->text);

		if (s == 0 || s->kind != BLCC_SYM_ENUM) {
			return 0;
		}
		*out = mk_s(s->val < 0 ? 1 : 0,
		    s->val < 0 ? (U128)(0 - (long long)s->val)
		               : (U128)s->val);
		return 1;
	}
	if (node->kind == BLCC_AST_UNARY && node->text != 0
	    && node->n_kids == 1
	    && (strcmp(node->text, "-") == 0
	        || strcmp(node->text, "+") == 0
	        || strcmp(node->text, "!") == 0
	        || strcmp(node->text, "~") == 0)) {
		Fv a;
		int w, sgn, car;

		if (fold_num(p, node->kids[0], &a) == 0) {
			return 0;
		}
		if (strcmp(node->text, "!") == 0) {
			*out = mk_s(0, fx_zero(a) ? 1 : 0);
			return 1;
		}
		car = fold_promo_light(p, node->kids[0], &w, &sgn);
		if (car == 0) {
			if (strcmp(node->text, "-") == 0) {
				*out = fv_neg(a);
				return 1;
			}
			if (strcmp(node->text, "~") == 0) {
				*out = s64_of(~a.b & MASK64);
				return 1;
			}
			*out = a;
			return 1;
		}
		if (strcmp(node->text, "-") == 0) {
			*out = fv_wrap(fv_neg(a), w, sgn == 0);
		} else if (strcmp(node->text, "~") == 0) {
			v.b = ~a.b;
			v.sgn = 0;
			*out = fv_wrap(v, w, sgn == 0);
		} else {
			*out = fv_wrap(a, w, sgn == 0);
		}
		return 1;
	}
	if (node->kind == BLCC_AST_CAST && node->n_kids == 2) {
		Fv a;
		int w, sgn;

		if (fold_num(p, node->kids[1], &a) == 0) {
			return 0;
		}
		if (fold_ty_light(p, node, &w, &sgn) == 0) {
			*out = a;      /* unnamed target: rides unwrapped */
			return 1;
		}
		*out = fv_wrap(a, w, sgn == 0);
		return 1;
	}
	if (node->kind == BLCC_AST_COND) {
		/* era kids: [test, arm1, arm2]; the gnu elvis has 2 kids
		 * [test, arm2]. TEST first; ONLY the chosen arm folds. */
		Fv t;
		BlccNode *chosen;
		int w, sgn;

		if (fold_num(p, node->kids[0], &t) == 0) {
			return 0;
		}
		if (node->n_kids == 2) {
			if (!fx_zero(t)) {
				*out = t;
				return 1;
			}
			return fold_num(p, node->kids[1], out);
		}
		chosen = !fx_zero(t) ? node->kids[1] : node->kids[2];
		if (fold_num(p, chosen, out) == 0) {
			return 0;
		}
		/* W20b: the VALUE of `?:` converts to the COMMON type of
		 * BOTH arms (synth Binary(+) carrier; nothing evaluates
		 * the `+`). */
		{
			BlccNode *kids2[2];

			kids2[0] = node->kids[1];
			kids2[1] = node->kids[2];
			{
				BlccNode q;

				memset(&q, 0, sizeof(q));
				q.kind = BLCC_AST_BINARY;
				q.kids = kids2;
				q.n_kids = 2;
				q.text = "+";

				if (fold_ty_light(p, &q, &w, &sgn) == 0) {
					return 1;      /* era: raw r rides */
				}
				*out = fv_wrap(*out, w, sgn == 0);
			}
		}
		return 1;
	}
	if (node->kind == BLCC_AST_SIZEOF && node->n_kids >= 1) {
		BlccNode *kid = node->kids[0];
		long sz;

		if (node_is_type_kind(kid)) {
			sz = blcc_csize(p, kid);
			if (sz < 0) {
				return 0;    /* era (None,None): fold None */
			}
			*out = mk_s(0, (U128)sz);
			return 1;
		}
		if (kid->kind == BLCC_AST_STR_LIT) {
			*out = mk_s(0, (U128)kid->len + 1);   /* M4 W-J */
			return 1;
		}
		{
			BlccNode *ty = blcc_expr_type_light(p, kid);

			if (ty == 0) {
				return 0;
			}
			sz = blcc_csize(p, ty);
			if (sz < 0) {
				return 0;
			}
			*out = mk_s(0, (U128)sz);
			return 1;
		}
	}
	if (node->kind == BLCC_AST_ALIGNOF && node->n_kids >= 1) {
		BlccNode *kid = node->kids[0];
		long al;

		if (node_is_type_kind(kid)) {
			al = blcc_calign(p, kid);
		} else {
			BlccNode *ty = blcc_expr_type_light(p, kid);

			if (ty == 0) {
				return 0;
			}
			al = blcc_calign(p, ty);
		}
		if (al < 0) {
			return 0;
		}
		*out = mk_s(0, (U128)al);
		return 1;
	}
	if (call_named(node, "__builtin_types_compatible_p")) {
		if (node->n_kids - 1 != 2) {
			return 0;
		}
		*out = mk_s(0, (U128)(blcc_types_compat(p, node->kids[1],
		    node->kids[2]) ? 1 : 0));
		return 1;
	}
	if (node->kind == BLCC_AST_CALL && node->n_kids == 2
	    && node->kids[0]->kind == BLCC_AST_IDENT
	    && node->kids[0]->text != 0) {
		int bw = bswap_width(node->kids[0]->text);

		if (bw >= 0) {
			Fv a;

			if (fold_num(p, node->kids[1], &a) == 0) {
				return 0;
			}
			*out = bswap_const(bw, a);
			return 1;
		}
		/* the M6j bit-builtin table (type_map._BIT_BUILTINS,
		 * restated as data — disclosed): (width, kind) per name. */
		{
			static const char *const BN[5] = {
				"__builtin_clz", "__builtin_clzll",
				"__builtin_ctz", "__builtin_ctzll",
				"__builtin_ffs"
			};
			static const int BW[5] = { 32, 64, 32, 64, 32 };
			static const char BK[5] = { 'z', 'z', 't', 't',
			                            'f' };
			int i, width = -1;
			Fv a, r;
			U128 m;
			char k;

			for (i = 0; i < 5; i++) {
				if (strcmp(BN[i], node->kids[0]->text)
				    == 0) {
					width = BW[i];
					k = BK[i];
					break;
				}
			}
			if (width < 0) {
				return 0;
			}
			if (fold_num(p, node->kids[1], &a) == 0) {
				return 0;
			}
			m = (((U128)1) << width) - 1;
			r.b = a.b & m;
			r.sgn = 0;
			if (k == 'f') {
				if (r.b == 0) {
					*out = mk_s(0, 0);  /* ffs(0)=0 */
					return 1;
				}
				*out = mk_s(0,
				    (U128)fv_bitlen(r.b & (0 - r.b)));
				return 1;
			}
			if (r.b == 0) {
				return 0;
			}
			if (k == 'z') {
				*out = mk_s(0,
				    (U128)(width - fv_bitlen(r.b)));
				return 1;
			}
			*out = mk_s(0,
			    (U128)(fv_bitlen(r.b & (0 - r.b)) - 1));
			return 1;
		}
	}
	if (node->kind == BLCC_AST_BINARY && node->text != 0
	    && node->n_kids == 2) {
		const char *op = node->text;
		Fv a, b;
		int w, sgn;

		if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
			if (fold_num(p, node->kids[0], &a) == 0) {
				return 0;
			}
			if (strcmp(op, "&&") == 0 && fx_zero(a)) {
				*out = mk_s(0, 0);
				return 1;
			}
			if (strcmp(op, "||") == 0 && !fx_zero(a)) {
				*out = mk_s(0, 1);
				return 1;
			}
			return fold_num(p, node->kids[1], out);
		}
		if (fold_num(p, node->kids[0], &a) == 0
		    || fold_num(p, node->kids[1], &b) == 0) {
			return 0;
		}
		if (strcmp(op, "<") == 0 || strcmp(op, "<=") == 0
		    || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0
		    || strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
			/* M6l C3: unsigned truth in the COMMON type. */
			int c, r;

			if (fold_cmp_light(p, node, &w, &sgn) != 0) {
				a = fv_wrap(a, w, sgn == 0);
				b = fv_wrap(b, w, sgn == 0);
			}
			c = fv_cmp(a, b);
			r = (strcmp(op, "<") == 0 && c < 0)
			    || (strcmp(op, "<=") == 0 && c <= 0)
			    || (strcmp(op, ">") == 0 && c > 0)
			    || (strcmp(op, ">=") == 0 && c >= 0)
			    || (strcmp(op, "==") == 0 && c == 0)
			    || (strcmp(op, "!=") == 0 && c != 0);
			*out = mk_s(0, r ? 1 : 0);
			return 1;
		}
		if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0) {
			long sh;
			U128 m;

			if (fx_neg(b) || b.b > 63) {
				return 0;
			}
			sh = (long)b.b;
			if (fold_promo_light(p, node->kids[0], &w, &sgn)
			    != 0) {
				Fv x;

				/* M6l C1: the shift happens in the
				 * promoted LEFT type; unsigned `>>` is
				 * LOGICAL, signed keeps arithmetic. */
				m = w >= 128 ? ~(U128)0
				    : (((U128)1) << w) - 1;
				x.b = a.b & m;
				x.sgn = 0;
				if (strcmp(op, "<<") == 0) {
					x.b = (x.b << sh) & m;
					*out = fv_wrap(x, w, sgn == 0);
					return 1;
				}
				if (!sgn) {
					x.b >>= sh;
					*out = fv_wrap(x, w, 1);
					return 1;
				}
				{
					I128 sa = (I128)x.b;

					if (w < 128 && ((x.b >> (w - 1))
					    & 1) != 0) {
						sa = (I128)(x.b - (((U128)1)
						    << w));
					}
					x.b = (U128)(sa >> sh);
					*out = fv_wrap(x, w, sgn == 0);
					return 1;
				}
			}
			/* legacy 64-bit law (era 326-328): shift then
			 * the sign-canonical 64 wrap. */
			if (strcmp(op, "<<") == 0) {
				*out = s64_of((a.b << sh) & MASK64);
			} else if (fx_neg(a)) {
				*out = s64_of((U128)(((I128)a.b) >> sh)
				    & MASK64);
			} else {
				*out = s64_of((a.b >> sh) & MASK64);
			}
			return 1;
		}
		if (strcmp(op, "|") == 0 || strcmp(op, "&") == 0
		    || strcmp(op, "^") == 0) {
			if (fold_ty_light(p, node, &w, &sgn) != 0) {
				Fv r;

				a = fv_wrap(a, w, sgn == 0);
				b = fv_wrap(b, w, sgn == 0);
				r.b = strcmp(op, "|") == 0 ? (a.b | b.b)
				    : strcmp(op, "&") == 0 ? (a.b & b.b)
				    : (a.b ^ b.b);
				r.sgn = 0;
				*out = fv_wrap(r, w, sgn == 0);
				return 1;
			}
			*out = s64_of(strcmp(op, "|") == 0
			    ? (a.b | b.b)
			    : strcmp(op, "&") == 0 ? (a.b & b.b)
			    : (a.b ^ b.b));
			return 1;
		}
		if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0
		    || strcmp(op, "*") == 0 || strcmp(op, "/") == 0
		    || strcmp(op, "%") == 0) {
			int car = fold_ty_light(p, node, &w, &sgn);
			Fv res;

			if (car) {
				a = fv_wrap(a, w, sgn == 0);
				b = fv_wrap(b, w, sgn == 0);
			}
			if (strcmp(op, "+") == 0) {
				res = fv_add(a, b);
			} else if (strcmp(op, "-") == 0) {
				res = fv_sub(a, b);
			} else if (strcmp(op, "*") == 0) {
				res = fv_mul(a, b);
			} else if (fx_zero(b)) {
				return 0;                 /* era b == 0 */
			} else {
				res = strcmp(op, "/") == 0 ? fv_div(a, b)
				    : fv_mod(a, b);
			}
			if (car) {
				res = fv_wrap(res, w, sgn == 0);
			}
			*out = res;
			return 1;
		}
		return 0;
	}
	return 0;
}

/* ---- the public entries --------------------------------------------------- */

int blcc_fold_truthy128(BlccParser *p, const BlccNode *n,
                        __uint128_t *bits, int *sgn)
{
	Fv v;

	if (n == 0 || fold_num(p, n, &v) == 0) {
		return 0;
	}
	*bits = v.b;
	*sgn = v.sgn;
	return 1;
}

int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out)
{
	Fv v;

	if (n == 0 || fold_num(p, n, &v) == 0) {
		return 0;
	}
	*out = (long)(long long)(unsigned long long)v.b;
	return 1;
}

/* ---- compat_law.py (123): THE one type-identity law text ----------------- */

/* _split_q: the top-level qualifier set (bit set) + unqualified spine. */
static unsigned split_q(BlccNode *ty, BlccNode **spine)
{
	unsigned q = 0;

	while (ty != 0 && ty->kind == BLCC_AST_QUALIFIED) {
		if (ty->text != 0 && strcmp(ty->text, "const") == 0) {
			q |= 1;
		} else if (ty->text != 0
		    && strcmp(ty->text, "volatile") == 0) {
			q |= 2;
		} else {
			q |= 4;   /* restrict (and any future top qual) */
		}
		ty = ty->kids[0];
	}
	*spine = ty;
	return q;
}

/* _resolve_tyof: the TYPE_OF walk (the C tree mints no TypeOf node —
 * §4.9 do-not-use; the loop stands in the era shape, never fires). */
static BlccNode *resolve_tyof(BlccParser *p, BlccNode *ty)
{
	(void)p;
	while (ty != 0 && ty->kind == BLCC_AST_TYPE_OF) {
		ty = ty->kids[0];   /* era: typ slot, else materialize */
	}
	return ty;
}

int blcc_ty_eq_strict(BlccParser *p, BlccNode *a, BlccNode *b)
{
	unsigned qa, qb;
	int i;

	qa = split_q(a, &a);
	qb = split_q(b, &b);
	if (qa != qb) {
		return 0;
	}
	a = resolve_tyof(p, a);
	b = resolve_tyof(p, b);
	qa = split_q(a, &a);
	qb = split_q(b, &b);
	if (qa != qb) {
		return 0;
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_BUILTIN_TYPE
	    && b->kind == BLCC_AST_BUILTIN_TYPE) {
		return strcmp(a->text, b->text) == 0;   /* char vs schar */
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_PTR_TYPE
	    && b->kind == BLCC_AST_PTR_TYPE) {
		return blcc_ty_eq_strict(p, a->kids[0], b->kids[0]);
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_ARRAY_TYPE
	    && b->kind == BLCC_AST_ARRAY_TYPE) {
		long sa, sb;

		if (a->n_kids < 2 || a->kids[1] == 0 || b->n_kids < 2
		    || b->kids[1] == 0) {
			return 0;   /* era size None → False (fam/incomp) */
		}
		/* era parse host CRASHES here (no _fold_ice — disclosed):
		 * the C port folds both sizes through the full kernel
		 * and answers NOT-compatible when one cannot fold. */
		if (blcc_fold_truthy(p, a->kids[1], &sa) == 0
		    || blcc_fold_truthy(p, b->kids[1], &sb) == 0) {
			return 0;
		}
		return sa == sb
		    && blcc_ty_eq_strict(p, a->kids[0], b->kids[0]);
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_STRUCT_TYPE
	    && b->kind == BLCC_AST_STRUCT_TYPE) {
		return strcmp(a->text, b->text) == 0;   /* nominal by TAG */
	}
	if (a != 0 && b != 0 && a->kind == BLCC_AST_FUNC_TYPE
	    && b->kind == BLCC_AST_FUNC_TYPE) {
		if ((a->imm & 1) != (b->imm & 1)
		    || a->n_kids != b->n_kids) {
			return 0;
		}
		if (blcc_ty_eq_strict(p, a->kids[0], b->kids[0]) == 0) {
			return 0;
		}
		for (i = 1; i < (int)a->n_kids; i++) {
			if (blcc_ty_eq_strict(p, a->kids[i],
			    b->kids[i]) == 0) {
				return 0;
			}
		}
		return 1;
	}
	return 0;
}

int blcc_types_compat(BlccParser *p, BlccNode *a, BlccNode *b)
{
	BlccNode *s;

	(void)split_q(resolve_tyof(p, a), &s);
	a = s;
	(void)split_q(resolve_tyof(p, b), &s);
	b = s;
	return blcc_ty_eq_strict(p, a, b);
}

/* The Generic node kids face: [control, ty0, expr0, …, default?]. */
static int generic_assoc_count(const BlccNode *g)
{
	int n = (int)g->n_kids - 1;

	return n % 2 == 0 ? n / 2 : (n - 1) / 2;
}

static BlccNode *generic_default(const BlccNode *g)
{
	int n = (int)g->n_kids - 1;

	return n % 2 == 1 ? g->kids[g->n_kids - 1] : 0;
}

int blcc_generic_dup_light(BlccParser *p, const BlccNode *gen)
{
	int n = generic_assoc_count(gen);
	int i, j;

	for (i = 0; i < n; i++) {
		for (j = i + 1; j < n; j++) {
			if (blcc_ty_eq_strict(p, gen->kids[1 + 2 * i],
			    gen->kids[1 + 2 * j])) {
				return 1;
			}
		}
	}
	return 0;
}

BlccNode *blcc_lvalue_convert_light(BlccParser *p, BlccNode *ty)
{
	BlccNode *s;

	ty = blcc_light_type_view(p, ty);
	(void)split_q(ty, &s);
	ty = s;
	if (ty != 0 && ty->kind == BLCC_AST_ARRAY_TYPE) {
		BlccNode *pt = blcc_ast_new(p->c, BLCC_AST_PTR_TYPE,
		    ty->file, ty->line, ty->col);

		if (pt == 0) {
			return 0;
		}
		blcc_ast_add(p->c, pt, ty->kids[0]);
		return pt;
	}
	return ty;
}

BlccNode *blcc_generic_match_light(BlccParser *p, const BlccNode *gen,
                                   BlccNode *cty)
{
	int n = generic_assoc_count(gen);
	int i;

	for (i = 0; i < n; i++) {
		if (blcc_ty_eq_strict(p, cty, gen->kids[1 + 2 * i])) {
			return gen->kids[2 + 2 * i];
		}
	}
	return generic_default(gen);
}

/* ---- parser_core.py: the unsizable-why + the flat offsetof walk ---------- */

/* era self._ff_why: set-once scratch, RESET at every resolve_offsetof
 * entry (the era attribute face; single-threaded harness). */
static const char *ff_why;

static const char *cat2(BlccParser *p, const char *a, const char *b)
{
	return blcc_msg(p, a, b, "");
}

static const char *why_unsizable(BlccParser *p, BlccNode *ty)
{
	BlccNode *s;

	if (ty == 0) {
		return "type not known to the fold";
	}
	(void)split_q(ty, &s);
	ty = s;
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		if (ty->imm == 1) {
			return cat2(p, "array of ",
			    why_unsizable(p, ty->kids[0]));
		}
		if (ty->n_kids < 2 || ty->kids[1] == 0) {
			return cat2(p, "incomplete array of ",
			    why_unsizable(p, ty->kids[0]));
		}
		{
			long v;

			if (blcc_fold_truthy(p, ty->kids[1], &v) == 0) {
				return cat2(p,
				    "array with a non-constant size of ",
				    why_unsizable(p, ty->kids[0]));
			}
			return cat2(p, "array of ",
			    why_unsizable(p, ty->kids[0]));
		}
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		int n;
		BlccNode **ms = blcc_tag_members(p, ty->text, &n);
		int i;

		if (ms == 0 || n == -1) {
			return blcc_msg(p, "'", ty->text,
			    "' is an incomplete type (no definition "
			    "here)");
		}
		for (i = 0; i < n; i++) {
			BlccNode *m = ms[i];

			if (m->imm > 0) {
				if (m->kids[0]->kind
				        != BLCC_AST_BUILTIN_TYPE
				    || blcc_type_size_of(
				           m->kids[0]->text) <= 0) {
					return blcc_msg(p, "'", ty->text,
					    "' has a bitfield whose unit "
					    "type is not a known scalar");
				}
				continue;
			}
			if (blcc_csize(p, m->kids[0]) < 0) {
				return blcc_msg(p, "'", ty->text,
				    blcc_msg(p, "' member '",
				        m->text != 0 ? m->text
				                      : "(anonymous)",
				        blcc_msg(p, "' unsizable: ",
				            why_unsizable(p, m->kids[0]),
				            "")));
			}
		}
		return blcc_msg(p, "'", ty->text,
		    "' layout needs info the fold cannot compute");
	}
	if (ty->kind == BLCC_AST_FUNC_TYPE) {
		return "a function type has no size";
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE
	    && blcc_type_size_of(ty->text) == 0) {
		return blcc_msg(p, "'", ty->text, "' has no size");
	}
	return "the fold cannot size this type";
}

static void ff(const char *why)
{
	if (ff_why == 0) {
		ff_why = why;
	}
}

/* _offsetof_flat: [(name, byte-offset, type)] with the anonymous nested
 * members PROMOTED and every union member at the base (FINDING c2-F1).
 * _malign_f = the packed-LOWERS law with NO member raise (the C member
 * wrappers carry no attrs — the T5c-disclosed layout-attr rail row;
 * the corpus never drives an attr-railed layout through the parse
 * fold; the rails are the DEFERRED T6c row). */
typedef struct {
	const char *nm;
	long off;
	BlccNode *ty;
} FlatItem;

typedef struct {
	FlatItem *v;
	int n, cap;
} FlatVec;

static int flat_push(BlccParser *p, FlatVec *f, const char *nm, long off,
                     BlccNode *ty)
{
	FlatItem *v = blcc_grow(p, f->v, &f->cap, f->n + 1,
	    sizeof(FlatItem));

	if (v == 0) {
		return 0;
	}
	f->v = v;
	v[f->n].nm = nm;
	v[f->n].off = off;
	v[f->n].ty = ty;
	f->n++;
	return 1;
}

static int offsetof_flat_one(BlccParser *p, BlccNode *ty, FlatVec *out)
{
	int n;
	BlccNode **ms = blcc_tag_members(p, ty->text, &n);
	int packed = blcc_tag_packed(p, ty->text);
	int i;

	if (ms == 0 || n == -1) {
		ff(blcc_msg(p, "'", ty->text,
		    "' is an incomplete type (no definition here)"));
		return -1;                       /* era None */
	}
	if (ty->imm) {
		/* UNION: every member sits at the base (§2.8). */
		for (i = 0; i < n; i++) {
			BlccNode *m = ms[i];

			if (blcc_csize(p, m->kids[0]) < 0
			    || blcc_calign(p, m->kids[0]) < 0) {
				ff(blcc_msg(p, "member '",
				    m->text != 0 ? m->text : "(anonymous)",
				    blcc_msg(p, "' of '", ty->text,
				        blcc_msg(p, "' unsizable: ",
				            why_unsizable(p, m->kids[0]),
				            ""))));
				return -1;
			}
			if (m->imm > 0) {
				continue;   /* bitfield: loudly absent */
			}
			if (m->text == 0) {
				FlatVec inner;
				int j;

				memset(&inner, 0, sizeof(inner));
				if (offsetof_flat_one(p, m->kids[0],
				    &inner) < 0) {
					return -1;
				}
				for (j = 0; j < inner.n; j++) {
					if (!flat_push(p, out, inner.v[j].nm,
					    inner.v[j].off, inner.v[j].ty)) {
						return -1;
					}
				}
			} else if (!flat_push(p, out, m->text, 0, m->kids[0])) {
				return -1;
			}
		}
		return 0;
	}
	{
		long bit = 0;

		for (i = 0; i < n; i++) {
			BlccNode *m = ms[i];
			BlccNode *mt = m->kids[0];

			if (m->imm > 0) {
				/* W-F: ONE bit cursor, no mid-walk byte
				 * rounding; packed BIT-CONTIGUOUS,
				 * unpacked §1 row 12 unit moves. */
				long u, ub, wb = m->imm - 1;

				if (mt->kind != BLCC_AST_BUILTIN_TYPE) {
					u = 0;
				} else {
					u = blcc_type_size_of(mt->text);
					if (u < 0) {
						u = 0;
					}
				}
				if (!u) {
					ff(blcc_msg(p, "'", ty->text,
					    "' has a bitfield whose unit "
					    "type is not a known scalar"));
					return -1;
				}
				ub = u * 8;
				if (wb == 0) {
					if (bit % ub) {
						bit = (bit / ub + 1) * ub;
					}
					continue;
				}
				if (!packed) {
					long base = (bit / ub) * ub;

					if (bit + wb > base + ub) {
						bit = base + ub;
					}
				}
				bit += wb;
				continue;
			}
			if (mt->kind == BLCC_AST_ARRAY_TYPE
			    && mt->imm == 1) {
				/* §1 row 13: FAM = header end aligned to
				 * the element (last; the cursor does not
				 * advance). */
				long mal = blcc_calign(p, mt);
				long o;

				if (mal < 0) {
					ff(blcc_msg(p,
					    "flexible array member '",
					    m->text,
					    blcc_msg(p, "' of '", ty->text,
					        "' has an unsizable "
					        "element")));
					return -1;
				}
				if (packed) {
					mal = 1;
				}
				o = (bit + 7) / 8;
				o = (o + mal - 1) / mal * mal;
				if (!flat_push(p, out, m->text, o, mt)) {
					return -1;
				}
				continue;
			}
			{
				long msz = blcc_csize(p, mt);
				long mal = blcc_calign(p, mt);
				long o;

				if (msz < 0 || mal < 0) {
					ff(blcc_msg(p, "member '",
					    m->text != 0 ? m->text
					                   : "(anonymous)",
					    blcc_msg(p, "' of '", ty->text,
					        blcc_msg(p, "' unsizable: ",
					            why_unsizable(p, mt), ""))));
					return -1;
				}
				if (packed) {
					mal = 1;
				}
				o = (bit + 7) / 8;
				o = (o + mal - 1) / mal * mal;
				if (m->text == 0) {
					FlatVec inner;
					int j;

					memset(&inner, 0, sizeof(inner));
					if (offsetof_flat_one(p, mt, &inner)
					    < 0) {
						return -1;
					}
					for (j = 0; j < inner.n; j++) {
						if (!flat_push(p, out,
						    inner.v[j].nm,
						    o + inner.v[j].off,
						    inner.v[j].ty)) {
							return -1;
						}
					}
				} else if (!flat_push(p, out, m->text, o, mt)) {
					return -1;
				}
				bit = (o + msz) * 8;
			}
		}
	}
	return 0;
}

BlccNode *blcc_resolve_offsetof(void *ud, BlccNode *ty,
                                const BlccOffItem *items, int n_items,
                                const Tok *at)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *cur = ty;
	long off = 0;
	BlccNode *dyn = 0;
	int i;

	ff_why = 0;
	while (cur != 0 && cur->kind == BLCC_AST_QUALIFIED) {
		cur = cur->kids[0];
	}
	for (i = 0; i < n_items; i++) {
		const BlccOffItem *it = &items[i];

		if (it->name == 0) {
			/* the W-J arm: folded constant index (val) or the
			 * runtime term (dyn). */
			BlccNode *idx = it->dyn;
			long esz;

			if (cur == 0 || cur->kind != BLCC_AST_ARRAY_TYPE) {
				blcc_perr(p, at,
				    "__builtin_offsetof: indexed member "
				    "is not an array (\xc2\xa7" "2.13)");
				return 0;
			}
			esz = blcc_csize(p, cur->kids[0]);
			if (esz < 0) {
				blcc_perr(p, at,
				    "__builtin_offsetof: element size "
				    "unknown (\xc2\xa7" "2.13)");
				return 0;
			}
			if (idx == 0) {
				off += it->val * esz;
			} else {
				BlccNode *term, *sz, *sum;

				sz = blcc_ast_new(p->c, BLCC_AST_INT_LIT,
				    at->file, at->line, at->col);
				term = blcc_ast_new(p->c, BLCC_AST_BINARY,
				    idx->file, idx->line, idx->col);
				if (sz == 0 || term == 0) {
					return 0;
				}
				sz->imm = esz;
				sz->text = "int";
				term->text = "*";
				blcc_ast_add(p->c, term, idx);
				blcc_ast_add(p->c, term, sz);
				if (dyn == 0) {
					dyn = term;
				} else {
					sum = blcc_ast_new(p->c,
					    BLCC_AST_BINARY, idx->file,
					    idx->line, idx->col);
					if (sum == 0) {
						return 0;
					}
					sum->text = "+";
					blcc_ast_add(p->c, sum, dyn);
					blcc_ast_add(p->c, sum, term);
					dyn = sum;
				}
			}
			cur = cur->kids[0];
			continue;
		}
		if (cur == 0 || cur->kind != BLCC_AST_STRUCT_TYPE) {
			blcc_perr(p, at, blcc_msg(p,
			    "__builtin_offsetof: '", it->name,
			    "' is a member path into a non struct/union "
			    "type (\xc2\xa7" "2.13)"));
			return 0;
		}
		{
			int n;
			BlccNode **members = blcc_tag_members(p, cur->text,
			    &n);
			FlatVec flat;
			int j, have = 0;
			long moff = 0;
			BlccNode *mty = 0;

			if (members == 0 || n == -1) {
				blcc_perr(p, at, blcc_msg(p,
				    "undefined struct/union '", cur->text,
				    "' (\xc2\xa7" "2.13)"));
				return 0;
			}
			memset(&flat, 0, sizeof(flat));
			if (offsetof_flat_one(p, cur, &flat) < 0) {
				const char *msg =
				    "__builtin_offsetof: incomplete "
				    "member layout (\xc2\xa7" "2.13)";

				if (ff_why != 0) {
					msg = cat2(p, msg, ": REAL BLOCKER ");
					msg = cat2(p, msg, ff_why);
				}
				blcc_perr(p, at, msg);
				return 0;
			}
			for (j = 0; j < flat.n; j++) {
				if (strcmp(flat.v[j].nm, it->name) == 0) {
					have = 1;
					moff = flat.v[j].off;
					mty = flat.v[j].ty;
					break;
				}
			}
			if (!have) {
				blcc_perr(p, at, blcc_msg(p,
				    blcc_msg(p, "no member '", it->name,
				        blcc_msg(p, "' in '", cur->text,
				            "'")),
				    " (\xc2\xa7" "2.13; a bitfield member "
				    "is a gcc ERROR and stays LOUD)", ""));
				return 0;
			}
			off += moff;
			cur = mty;
		}
	}
	if (dyn != 0) {
		BlccNode *head, *lit;

		lit = blcc_ast_new(p->c, BLCC_AST_INT_LIT, at->file,
		    at->line, at->col);
		head = blcc_ast_new(p->c, BLCC_AST_BINARY, at->file,
		    at->line, at->col);
		if (lit == 0 || head == 0) {
			return 0;
		}
		lit->imm = off;
		lit->text = "int";
		head->text = "+";
		blcc_ast_add(p->c, head, lit);
		blcc_ast_add(p->c, head, dyn);
		return head;
	}
	{
		BlccNode *lit = blcc_ast_new(p->c, BLCC_AST_INT_LIT,
		    at->file, at->line, at->col);

		if (lit == 0) {
			return 0;
		}
		lit->imm = off;
		lit->text = "int";
		return lit;
	}
}

long blcc_resolve_objsize(void *ud, BlccNode *e)
{
	BlccParser *p = (BlccParser *)ud;
	long off = 0;

	for (;;) {
		if (e->kind == BLCC_AST_CAST && e->n_kids == 2) {
			e = e->kids[1];
			continue;
		}
		if (e->kind == BLCC_AST_UNARY && e->text != 0
		    && strcmp(e->text, "&") == 0 && e->n_kids == 1) {
			e = e->kids[0];
			continue;
		}
		if (e->kind == BLCC_AST_INDEX) {
			e = e->kids[0];
			continue;
		}
		if (e->kind == BLCC_AST_BINARY && e->text != 0
		    && strcmp(e->text, "+") == 0 && e->n_kids == 2) {
			long v;

			if (blcc_fold_truthy(p, e->kids[1], &v) != 0) {
				off += v;
				e = e->kids[0];
				continue;
			}
			if (blcc_fold_truthy(p, e->kids[0], &v) != 0) {
				off += v;
				e = e->kids[1];
				continue;
			}
			return -1;
		}
		break;
	}
	{
		BlccNode *t = blcc_expr_type_light(p, e);
		long sz;

		if (t == 0) {
			return -1;
		}
		t = blcc_unqual(t);
		if (t != 0 && t->kind == BLCC_AST_PTR_TYPE) {
			return -1;   /* W21g: a pointer END answers -1 */
		}
		sz = blcc_csize(p, t);
		if (sz < 0) {
			return -1;
		}
		return sz > off ? sz - off : 0;
	}
}

/* ---- memfold.py (§2.17): THE fold law + the expansion TEXT ---------------
 * The REAL frame/temp/label host is T6a's emitter; the LAW and the text
 * live HERE (the differential harness drives them through the stub
 * face pinned in tests/test_c_rewrite_fold.py). `door` answers ok=0
 * where the host's _fold_const raises the §8 face. */

int blcc_mem_visible(const char *name, int defined)
{
	static const char *const F[4] = {
		"__builtin_memcpy", "__builtin_memset", "__builtin_memcmp",
		"__builtin_memmove"
	};
	static const char *const P[4] = { "memcpy", "memset", "memcmp",
	                                   "memmove" };
	int i;

	for (i = 0; i < 4; i++) {
		if (strcmp(F[i], name) == 0) {
			return 1;
		}
	}
	for (i = 0; i < 4; i++) {
		if (strcmp(P[i], name) == 0) {
			return defined ? 0 : 1;
		}
	}
	return 0;
}

/* the tiny arena formatters (the product never links libc printf —
 * test_main.c:760 furniture law): decimal and lowercase hex into a
 * caller-sized scratch, rendered into arena strings for the lines. */
static const char *dec_str(BlccMemHost *h, long long v)
{
	char buf[24];
	int i = 0, j, neg = v < 0;
	unsigned long long u = neg ? 0ULL - (unsigned long long)v
	    : (unsigned long long)v;
	char *s;

	do {
		buf[i++] = (char)('0' + (int)(u % 10));
		u /= 10;
	} while (u);
	if (neg) {
		buf[i++] = '-';
	}
	s = blcc_arena_alloc(&h->c->arena, (size_t)i + 1);
	if (s == 0) {
		return "";
	}
	for (j = 0; j < i; j++) {
		s[j] = buf[i - 1 - j];
	}
	s[i] = '\0';
	return s;
}

static const char *hex_str(BlccMemHost *h, unsigned long long v)
{
	static const char HEX[] = "0123456789abcdef";
	char buf[17];
	int i = 0, j;
	char *s;

	if (v == 0) {
		buf[i++] = '0';
	}
	while (v) {
		buf[i++] = HEX[v & 0xF];
		v >>= 4;
	}
	s = blcc_arena_alloc(&h->c->arena, (size_t)i + 1);
	if (s == 0) {
		return "";
	}
	for (j = 0; j < i; j++) {
		s[j] = buf[i - 1 - j];
	}
	s[i] = '\0';
	return s;
}

static void mem_push(BlccMemHost *h, const char *s)
{
	if (h->n_lines == h->cap_lines) {
		int cap = h->cap_lines ? h->cap_lines * 2 : 32;
		char **v = blcc_arena_alloc(&h->c->arena,
		    (size_t)cap * sizeof(char *));
		int i;

		if (v == 0) {
			return;
		}
		for (i = 0; i < h->n_lines; i++) {
			v[i] = h->lines[i];
		}
		h->lines = v;
		h->cap_lines = cap;
	}
	h->lines[h->n_lines++] = (char *)s;
}

/* _e: the "    " prefix law; the bare-label lines ride mem_push raw
 * (the era appends label rows to fn.lines UNINDENTED). */
static void mem_e(BlccMemHost *h, const char *pre, const char *mid,
                  const char *post)
{
	size_t n = strlen(pre) + strlen(mid) + strlen(post) + 5;
	char *s = blcc_arena_alloc(&h->c->arena, n);

	if (s == 0) {
		return;
	}
	s[0] = ' ';
	s[1] = ' ';
	s[2] = ' ';
	s[3] = ' ';
	memcpy(s + 4, pre, strlen(pre));
	memcpy(s + 4 + strlen(pre), mid, strlen(mid));
	memcpy(s + 4 + strlen(pre) + strlen(mid), post, strlen(post));
	s[n - 1] = '\0';
	mem_push(h, s);
}

static void mem_lab(BlccMemHost *h, const char *lab)
{
	mem_push(h, lab);
}

/* era _t: the slot law "8*(++top)(%rsp)". */
static const char *mem_t(BlccMemHost *h)
{
	h->temp_top++;
	return cat2(h->p, dec_str(h, 8LL * h->temp_top), "(%rsp)");
}

static const char *mem_label(BlccMemHost *h, const char *what)
{
	h->label_n++;
	return blcc_msg(h->p, ".L", blcc_msg(h->p, what, "_",
	    dec_str(h, h->label_n)), "");
}

static void mem_err(BlccMemHost *h, const BlccNode *at, const char *found,
                    const char *msg)
{
	h->err = 1;
	h->err_msg = msg;
	h->err_found = found;
	h->err_line = at->line;
	h->err_col = at->col;
}

/* _chunks(n): width decomposition 8→4→2→1 as (offset, width) pairs. */
static int chunks(int n, int offs[20], int ws[20])
{
	int cnt = 0, off = 0, wi;
	static const int W[4] = { 8, 4, 2, 1 };

	for (wi = 0; wi < 4; wi++) {
		while (n - off >= W[wi]) {
			offs[cnt] = off;
			ws[cnt] = W[wi];
			cnt++;
			off += W[wi];
		}
	}
	return cnt;
}

/* _copy_pairs: GP pairs; `down` = descending offsets (the memmove
 * backward-safe straight class). */
static void copy_pairs(BlccMemHost *h, int cn, int down)
{
	int offs[20], ws[20], cnt = chunks(cn, offs, ws);
	int i;

	for (i = 0; i < cnt; i++) {
		int k = down ? cnt - 1 - i : i;
		const char *o = dec_str(h, offs[k]);

		switch (ws[k]) {
		case 8:
			mem_e(h, "movq ", o, "(%rsi), %rax");
			mem_e(h, "movq %rax, ", o, "(%rdi)");
			break;
		case 4:
			mem_e(h, "movl ", o, "(%rsi), %edx");
			mem_e(h, "movl %edx, ", o, "(%rdi)");
			break;
		case 2:
			mem_e(h, "movzwl ", o, "(%rsi), %edx");
			mem_e(h, "movw %dx, ", o, "(%rdi)");
			break;
		default:
			mem_e(h, "movzbl ", o, "(%rsi), %edx");
			mem_e(h, "movb %dl, ", o, "(%rdi)");
			break;
		}
	}
}

/* the "load the count" arm: `movl $imm, %ecx` for a const, else the
 * size-slot load. */
static void load_count(BlccMemHost *h, long cn, int cn_ok,
                       const char *tn)
{
	if (cn_ok) {
		mem_e(h, "movl $", dec_str(h, cn), ", %ecx");
	} else {
		mem_e(h, "movq ", tn, ", %rcx");
	}
}

static void fold_memcpy(BlccMemHost *h, const char *td, const char *ts,
                        const char *tn, long cn, int cn_ok)
{
	mem_e(h, "movq ", td, ", %rdi");
	mem_e(h, "movq ", ts, ", %rsi");
	if (cn_ok && cn <= 16) {
		copy_pairs(h, (int)cn, 0);
		return;
	}
	load_count(h, cn, cn_ok, tn);
	mem_e(h, "rep movsb", "", "");
}

static void fold_memset(BlccMemHost *h, const char *td, const char *tf,
                        const char *tn, long cn, int cn_ok, long cf,
                        int cf_ok)
{
	static const char *const SIZE_STORE[9] = { "", "movb", "movw", "",
	    "movl", "", "", "", "movq" };

	mem_e(h, "movq ", td, ", %rdi");
	if (cn_ok && cn <= 16 && cf_ok) {
		int b = (int)(cf & 0xFF);
		int offs[20], ws[20], cnt = chunks((int)cn, offs, ws);
		int i;

		for (i = 0; i < cnt; i++) {
			const char *o = dec_str(h, offs[i]);
			char dst[32], dst2[34];
			size_t on = strlen(o);

			memcpy(dst, o, on);
			memcpy(dst + on, "(%rdi)", 7);
			dst2[0] = ',';
			dst2[1] = ' ';
			memcpy(dst2 + 2, dst, on + 7);
			dst2[on + 9] = '\0';
			if (b == 0) {
				mem_e(h, SIZE_STORE[ws[i]], " $0, ", dst);
				continue;
			}
			if (ws[i] == 8) {
				/* era fill class: %rax relay (movabsq then
				 * the store) — TWO rows, era-pinned. */
				mem_e(h, "movabsq $0x", hex_str(h,
				    (unsigned long long)b
				        * 0x0101010101010101ULL),
				    ", %rax");
				mem_e(h, "movq %rax, ", dst, "");
				continue;
			}
			if (ws[i] == 4) {
				long long v = (long long)b * 0x01010101;

				if (v >= (1LL << 31)) {
					v -= 1LL << 32;
				}
				mem_e(h, "movl $", dec_str(h, v), dst2);
				continue;
			}
			if (ws[i] == 2) {
				long long v = (long long)b * 0x0101;

				if (v >= (1LL << 15)) {
					v -= 1LL << 16;
				}
				mem_e(h, "movw $", dec_str(h, v), dst2);
				continue;
			}
			{
				long long v = b < 128 ? b : b - 256;

				mem_e(h, "movb $", dec_str(h, v), dst2);
			}
		}
		return;
	}
	if (cf_ok) {
		mem_e(h, "movabsq $0x", hex_str(h, (unsigned long long)
		    (cf & 0xFF) * 0x0101010101010101ULL), ", %rax");
	} else {
		mem_e(h, "movq ", tf, ", %rax");   /* only %al matters */
	}
	load_count(h, cn, cn_ok, tn);
	mem_e(h, "rep stosb", "", "");
}

static void fold_memcmp(BlccMemHost *h, const char *td, const char *ts,
                        const char *tn, long cn, int cn_ok)
{
	const char *lab = mem_label(h, "mc");

	mem_e(h, "movq ", td, ", %rdi");
	mem_e(h, "movq ", ts, ", %rsi");
	load_count(h, cn, cn_ok, tn);
	/* early-exit byte loop; result = UNSIGNED byte difference
	 * (glibc AND lib/string.c measured — FINDING c2-F2: the contract
	 * says "signed", the oracle-measured answer wins). */
	mem_lab(h, cat2(h->p, lab, "l:"));
		mem_e(h, "testq %rcx, %rcx", "", "");
		mem_e(h, "je ", lab, "e");
		mem_e(h, "movzbl (%rdi), %eax", "", "");
		mem_e(h, "movzbl (%rsi), %edx", "", "");
		mem_e(h, "cmpl %edx, %eax", "", "");
		mem_e(h, "jne ", lab, "n");
		mem_e(h, "incq %rdi", "", "");
		mem_e(h, "incq %rsi", "", "");
		mem_e(h, "decq %rcx", "", "");
		mem_e(h, "jmp ", lab, "l");
		mem_lab(h, cat2(h->p, lab, "n:"));
		mem_e(h, "subl %edx, %eax", "", "");
		mem_e(h, "movslq %eax, %rax", "", "");  /* sign-kept int */
		mem_e(h, "jmp ", lab, "d");
		mem_lab(h, cat2(h->p, lab, "e:"));
		mem_e(h, "xorl %eax, %eax", "", "");
	mem_lab(h, cat2(h->p, lab, "d:"));
}

static void fold_memmove(BlccMemHost *h, const char *td, const char *ts,
                         const char *tn, long cn, int cn_ok)
{
	const char *lab = mem_label(h, "mm");

	mem_e(h, "movq ", td, ", %rdi");
	mem_e(h, "movq ", ts, ", %rsi");
	mem_e(h, "cmpq %rsi, %rdi", "", "");
	mem_e(h, "jb ", lab, "f");              /* dst below src: forward */
	/* ---- backward path (dst >= src: copy from the tail) ---- */
	if (cn_ok && cn <= 16) {
		copy_pairs(h, (int)cn, 1);
		mem_e(h, "jmp ", lab, "d");
	} else {
		load_count(h, cn, cn_ok, tn);
		/* DONE jumps to END, NOT to `f`: the fwd block RELOADS
		 * %rcx and a rcx==0 fall-through would rep movsb the
		 * FULL count (T+8b: the found-and-fixed mv leg). */
		mem_lab(h, cat2(h->p, lab, "b:"));
		mem_e(h, "testq %rcx, %rcx", "", "");
		mem_e(h, "je ", lab, "d");
		mem_e(h, "decq %rcx", "", "");
		mem_e(h, "movzbl (%rsi,%rcx), %eax", "", "");
		mem_e(h, "movb %al, (%rdi,%rcx)", "", "");
		mem_e(h, "jmp ", lab, "b");
	}
	/* ---- forward path ---- */
	mem_lab(h, cat2(h->p, lab, "f:"));
	if (cn_ok && cn <= 16) {
		copy_pairs(h, (int)cn, 0);
	} else {
		load_count(h, cn, cn_ok, tn);
		mem_e(h, "rep movsb", "", "");
	}
	mem_lab(h, cat2(h->p, lab, "d:"));
}

int blcc_mem_fold(BlccMemHost *h, void *door_ud, BlccMemDoor door,
                  const BlccNode *call)
{
	const BlccNode *callee = call->kids[0];
	const char *name;
	const char *plain;
	int is_cmp, is_set, is_mv;
	long cn = 0, cf = 0;
	int cn_ok, cf_ok = 0;
	const char *td, *tm, *tn;

	if (callee->kind != BLCC_AST_IDENT || callee->text == 0) {
		return 0;
	}
	name = callee->text;
	if (call->n_kids - 1 != 3) {
		mem_err(h, call, name, blcc_msg(h->p, "'", name,
		    "' takes exactly 3 arguments (\xc2\xa7" "2.17)"));
		return -1;
	}
	/* the op is decided on the PLAIN tail: builtin and plain spell
	 * the SAME size classes (§2.17 fold law). */
	plain = name;
	if (strlen(name) > 10 && memcmp(name, "__builtin_", 10) == 0) {
		plain = name + 10;
	}
	is_cmp = strcmp(plain, "memcmp") == 0;
	is_set = strcmp(plain, "memset") == 0;
	is_mv = strcmp(plain, "memmove") == 0;
	{
		const BlccNode *a_d = call->kids[1], *a_m = call->kids[2];
		const BlccNode *a_n = call->kids[3];

		/* left-to-right arg emission (§2.12): each arg evaluates
		 * into %rax and parks in its slot. */
		mem_e(h, "EMIT ", blcc_ast_kind_name(a_d->kind), "");
		td = mem_t(h);
		mem_e(h, "movq %rax, ", td, "");
		mem_e(h, "EMIT ", blcc_ast_kind_name(a_m->kind), "");
		tm = mem_t(h);
		mem_e(h, "movq %rax, ", tm, "");
		mem_e(h, "EMIT ", blcc_ast_kind_name(a_n->kind), "");
		tn = mem_t(h);
		mem_e(h, "movq %rax, ", tn, "");
		cn = door(door_ud, a_n, &cn_ok);
		if (cn_ok && (cn < 0 || cn > 2147483648LL)) {
			mem_err(h, call, name,
			    blcc_msg(h->p, "mem* size constant ",
			        dec_str(h, cn),
			        " exceeds the implementation limit "
			        "(\xc2\xa7" "2.17)"));
			return -1;
		}
		if (is_set && cn_ok) {
			cf = door(door_ud, a_m, &cf_ok);
		} else {
			cf_ok = 0;
		}
		if (is_cmp) {
			fold_memcmp(h, td, tm, tn, cn, cn_ok);
		} else if (is_mv) {
			fold_memmove(h, td, tm, tn, cn, cn_ok);
		} else if (is_set) {
			fold_memset(h, td, tm, tn, cn, cn_ok, cf, cf_ok);
		} else {
			fold_memcpy(h, td, tm, tn, cn, cn_ok);
		}
		if (!is_cmp) {
			mem_e(h, "movq ", td, ", %rax");  /* the dst value */
		}
	}
	h->temp_top -= 3;
	return 1;
}
