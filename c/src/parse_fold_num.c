/*
 * reason: THE constant-fold kernel (_fold_num, parse_fold.py 121-369)
 * is ONE arm-for-arm law function (417 lines) — splitting it would be a
 * body edit; the HY2 law is TUs move, never law (card 13841).
 * c/src/parse_fold_num.c — the fold kernel (arm for arm), its bswap
 * helper, and the public truthy entries that drive it (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
long blcc_calign(BlccParser *p, BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
int pf_fx_neg(Fv f)          /* era value < 0? */;
Fv pf_mk_s(int sgn, U128 mag)   /* era value = sgn ? -mag : mag */;
int pf_fx_zero(Fv f);
Fv pf_fv_neg(Fv v);
Fv pf_fv_add(Fv x, Fv y);
Fv pf_fv_sub(Fv x, Fv y);
Fv pf_fv_mul(Fv x, Fv y);
Fv pf_fv_div(Fv x, Fv y)      /* era: truncation toward zero */;
Fv pf_fv_mod(Fv x, Fv y)      /* era: a - b*q  → sign of a */;
int pf_fv_cmp(Fv x, Fv y)     /* era python-int order */;
Fv pf_fv_wrap(Fv v, int w, int un);
Fv pf_s64_of(U128 p);
int pf_fv_bitlen(U128 v);
int pf_fold_ty_light(BlccParser *p, const BlccNode *n, int *w, int *sgn);
int pf_fold_promo_light(BlccParser *p, const BlccNode *n, int *w,
                            int *sgn);
int pf_fold_cmp_light(BlccParser *p, const BlccNode *node, int *w,
                          int *sgn);
int pf_node_is_type_kind(const BlccNode *n);
int pf_call_named(const BlccNode *n, const char *nm);
int blcc_fold_truthy128(BlccParser *p, const BlccNode *n,
                        __uint128_t *bits, int *sgn);
int blcc_types_compat(BlccParser *p, BlccNode *a, BlccNode *b);

extern int strcmp(const char *a, const char *b);
extern void *memset(void *d, int c, size_t n);

static int fold_num(BlccParser *p, const BlccNode *node, Fv *out);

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
		/* era _fold_num: `return node.value` — the era value
		 * returned RAW (fold_truthy unwraps; no leaf wrap). T3g:
		 * node->imm carries the era value EXACT (__int128_t slot,
		 * the §4.9 i128 spelling): a source literal mints
		 * positive from the Tok masked-64 pattern; a SYNTHESIZED
		 * leaf (the objsize -1 sentinel) arrives SIGNED from the
		 * host and stays -1 (the T5f collision — same (pattern,
		 * itype), two era truths — resolved: the era-exact
		 * carrier answers BOTH). */
		v.b = (U128)node->imm;
		v.sgn = 1;
		*out = v;
		return 1;
	}
	if (node->kind == BLCC_AST_CHAR_LIT) {
		long x = node->imm;                  /* (32, True) carrier */

		if (x > 127) {
			x -= 256;
		}
		*out = pf_mk_s(x < 0 ? 1 : 0, x < 0 ? (U128)(0 - x) : (U128)x);
		return 1;
	}
	if (node->kind == BLCC_AST_IDENT) {
		BlccSym *s = blcc_lookup(p, node->text);

		if (s == 0 || s->kind != BLCC_SYM_ENUM) {
			return 0;
		}
		*out = pf_mk_s(s->val < 0 ? 1 : 0,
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
			*out = pf_mk_s(0, pf_fx_zero(a) ? 1 : 0);
			return 1;
		}
		car = pf_fold_promo_light(p, node->kids[0], &w, &sgn);
		if (car == 0) {
			if (strcmp(node->text, "-") == 0) {
				*out = pf_fv_neg(a);
				return 1;
			}
			if (strcmp(node->text, "~") == 0) {
				*out = pf_s64_of(~a.b & MASK64);
				return 1;
			}
			*out = a;
			return 1;
		}
		if (strcmp(node->text, "-") == 0) {
			*out = pf_fv_wrap(pf_fv_neg(a), w, sgn == 0);
		} else if (strcmp(node->text, "~") == 0) {
			v.b = ~a.b;
			v.sgn = 0;
			*out = pf_fv_wrap(v, w, sgn == 0);
		} else {
			*out = pf_fv_wrap(a, w, sgn == 0);
		}
		return 1;
	}
	if (node->kind == BLCC_AST_CAST && node->n_kids == 2) {
		Fv a;
		int w, sgn;

		if (fold_num(p, node->kids[1], &a) == 0) {
			return 0;
		}
		if (pf_fold_ty_light(p, node, &w, &sgn) == 0) {
			*out = a;      /* unnamed target: rides unwrapped */
			return 1;
		}
		*out = pf_fv_wrap(a, w, sgn == 0);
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
			if (!pf_fx_zero(t)) {
				*out = t;
				return 1;
			}
			return fold_num(p, node->kids[1], out);
		}
		chosen = !pf_fx_zero(t) ? node->kids[1] : node->kids[2];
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

				if (pf_fold_ty_light(p, &q, &w, &sgn) == 0) {
					return 1;      /* era: raw r rides */
				}
				*out = pf_fv_wrap(*out, w, sgn == 0);
			}
		}
		return 1;
	}
	if (node->kind == BLCC_AST_SIZEOF && node->n_kids >= 1) {
		BlccNode *kid = node->kids[0];
		long sz;

		if (pf_node_is_type_kind(kid)) {
			sz = blcc_csize(p, kid);
			if (sz < 0) {
				return 0;    /* era (None,None): fold None */
			}
			*out = pf_mk_s(0, (U128)sz);
			return 1;
		}
		if (kid->kind == BLCC_AST_STR_LIT) {
			*out = pf_mk_s(0, (U128)kid->len + 1);   /* M4 W-J */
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
			*out = pf_mk_s(0, (U128)sz);
			return 1;
		}
	}
	if (node->kind == BLCC_AST_ALIGNOF && node->n_kids >= 1) {
		BlccNode *kid = node->kids[0];
		long al;

		if (pf_node_is_type_kind(kid)) {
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
		*out = pf_mk_s(0, (U128)al);
		return 1;
	}
	if (pf_call_named(node, "__builtin_types_compatible_p")) {
		if (node->n_kids - 1 != 2) {
			return 0;
		}
		*out = pf_mk_s(0, (U128)(blcc_types_compat(p, node->kids[1],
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
					*out = pf_mk_s(0, 0);  /* ffs(0)=0 */
					return 1;
				}
				*out = pf_mk_s(0,
				    (U128)pf_fv_bitlen(r.b & (0 - r.b)));
				return 1;
			}
			if (r.b == 0) {
				return 0;
			}
			if (k == 'z') {
				*out = pf_mk_s(0,
				    (U128)(width - pf_fv_bitlen(r.b)));
				return 1;
			}
			*out = pf_mk_s(0,
			    (U128)(pf_fv_bitlen(r.b & (0 - r.b)) - 1));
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
			if (strcmp(op, "&&") == 0 && pf_fx_zero(a)) {
				*out = pf_mk_s(0, 0);
				return 1;
			}
			if (strcmp(op, "||") == 0 && !pf_fx_zero(a)) {
				*out = pf_mk_s(0, 1);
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

			if (pf_fold_cmp_light(p, node, &w, &sgn) != 0) {
				a = pf_fv_wrap(a, w, sgn == 0);
				b = pf_fv_wrap(b, w, sgn == 0);
			}
			c = pf_fv_cmp(a, b);
			r = (strcmp(op, "<") == 0 && c < 0)
			    || (strcmp(op, "<=") == 0 && c <= 0)
			    || (strcmp(op, ">") == 0 && c > 0)
			    || (strcmp(op, ">=") == 0 && c >= 0)
			    || (strcmp(op, "==") == 0 && c == 0)
			    || (strcmp(op, "!=") == 0 && c != 0);
			*out = pf_mk_s(0, r ? 1 : 0);
			return 1;
		}
		if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0) {
			long sh;
			U128 m;

			if (pf_fx_neg(b) || b.b > 63) {
				return 0;
			}
			sh = (long)b.b;
			if (pf_fold_promo_light(p, node->kids[0], &w, &sgn)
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
					*out = pf_fv_wrap(x, w, sgn == 0);
					return 1;
				}
				if (!sgn) {
					x.b >>= sh;
					*out = pf_fv_wrap(x, w, 1);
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
					*out = pf_fv_wrap(x, w, sgn == 0);
					return 1;
				}
			}
			/* legacy 64-bit law (era 326-328): shift then
			 * the sign-canonical 64 wrap. */
			if (strcmp(op, "<<") == 0) {
				*out = pf_s64_of((a.b << sh) & MASK64);
			} else if (pf_fx_neg(a)) {
				*out = pf_s64_of((U128)(((I128)a.b) >> sh)
				    & MASK64);
			} else {
				*out = pf_s64_of((a.b >> sh) & MASK64);
			}
			return 1;
		}
		if (strcmp(op, "|") == 0 || strcmp(op, "&") == 0
		    || strcmp(op, "^") == 0) {
			if (pf_fold_ty_light(p, node, &w, &sgn) != 0) {
				Fv r;

				a = pf_fv_wrap(a, w, sgn == 0);
				b = pf_fv_wrap(b, w, sgn == 0);
				r.b = strcmp(op, "|") == 0 ? (a.b | b.b)
				    : strcmp(op, "&") == 0 ? (a.b & b.b)
				    : (a.b ^ b.b);
				r.sgn = 0;
				*out = pf_fv_wrap(r, w, sgn == 0);
				return 1;
			}
			*out = pf_s64_of(strcmp(op, "|") == 0
			    ? (a.b | b.b)
			    : strcmp(op, "&") == 0 ? (a.b & b.b)
			    : (a.b ^ b.b));
			return 1;
		}
		if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0
		    || strcmp(op, "*") == 0 || strcmp(op, "/") == 0
		    || strcmp(op, "%") == 0) {
			int car = pf_fold_ty_light(p, node, &w, &sgn);
			Fv res;

			if (car) {
				a = pf_fv_wrap(a, w, sgn == 0);
				b = pf_fv_wrap(b, w, sgn == 0);
			}
			if (strcmp(op, "+") == 0) {
				res = pf_fv_add(a, b);
			} else if (strcmp(op, "-") == 0) {
				res = pf_fv_sub(a, b);
			} else if (strcmp(op, "*") == 0) {
				res = pf_fv_mul(a, b);
			} else if (pf_fx_zero(b)) {
				return 0;                 /* era b == 0 */
			} else {
				res = strcmp(op, "/") == 0 ? pf_fv_div(a, b)
				    : pf_fv_mod(a, b);
			}
			if (car) {
				res = pf_fv_wrap(res, w, sgn == 0);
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
