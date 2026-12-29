/*
 * c/src/parser_layout.c — the _csize/_calign parse-side layout MIRROR (the initializer normalizer reads slot COMPLETENESS through it; the corpus bitfield/packed shapes ride these arms byte-exactly) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
BlccNode *blcc_unqual(BlccNode *ty);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);

extern int strcmp(const char *a, const char *b);

/* ---- _csize / _calign: the parse-side layout mirror --------------------- */

long blcc_type_size_of(const char *name)
{
	static const char *const NAMES[] = {
		"_" "Bool", "char", "signed char", "unsigned char",
		"short",
		"unsigned short", "int", "unsigned" " int", "long",
		"unsigned" " long", "long long",
		"unsigned" " long" " long",
		"__int128", "unsigned __int128", "float", "double", "void"
	};
	static const long SIZES[] = {
		1, 1, 1, 1, 2, 2, 4, 4, 8, 8, 8, 8, 16, 16, 4, 8, 0
	};
	int i;

	for (i = 0; i < 17; i++) {
		if (strcmp(NAMES[i], name) == 0) {
			return SIZES[i];
		}
	}
	return -1;   /* era .get() miss: "not a scalar" */
}

/* the literal-only fold host is RETIRED at T5e: the FULL fold kernel
 * (c/src/parse_fold.c, the era blcc/parse_fold.py port) answers every
 * former call site through blcc_fold_truthy — one fold home, not two
 * (the replace-do-not-add-beside law). */

long blcc_calign(BlccParser *p, BlccNode *ty)
{
	int n;

	ty = blcc_unqual(ty);
	if (ty == 0) {
		return -1;
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		long s;

		if (strcmp(ty->text, "void") == 0) {
			return 1;      /* W-K mirror: __alignof__(void) 1 */
		}
		s = blcc_type_size_of(ty->text);
		return s < 0 ? -1 : s;
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		return 8;
	}
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		return blcc_calign(p, ty->kids[0]);
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		BlccNode **m = blcc_tag_members(p, ty->text, &n);
		long a = 1;
		int i;

		if (m == 0 || n == -1) {
			return -1;
		}
		for (i = 0; i < n; i++) {
			BlccNode *w = m[i];   /* wrapper: text name/NULL,
			                           * imm = width + 1 (0 => -1) */
			long ma;

			if (w->imm > 0) {              /* bitfield */
				long u;

				if (w->imm == 1 || w->text == 0) {
					continue;  /* :0 / anon: no contribution */
				}
				if (w->kids[0]->kind != BLCC_AST_BUILTIN_TYPE) {
					return -1;
				}
				u = blcc_type_size_of(w->kids[0]->text);
				if (u <= 0) {
					return -1;
				}
				ma = u;
			} else {
				ma = blcc_calign(p, w->kids[0]);
			}
			if (ma < 0) {
				return -1;
			}
			if (ma > a) {
				a = ma;
			}
		}
		return a;
	}
	return -1;
}

long blcc_csize(BlccParser *p, BlccNode *ty)
{
	int n;

	ty = blcc_unqual(ty);
	if (ty == 0) {
		return -1;
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		if (strcmp(ty->text, "void") == 0) {
			return 1;      /* W-K: GNU sizeof(void) is 1 */
		}
		return blcc_type_size_of(ty->text);
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		return 8;
	}
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		long esz, cnt;

		if (ty->n_kids < 2 || ty->kids[1] == 0) {
			return -1;     /* fam/unsized: None */
		}
		if (blcc_fold_truthy(p, ty->kids[1], &cnt) == 0) {
			return -1;
		}
		esz = blcc_csize(p, ty->kids[0]);
		if (esz < 0) {
			return -1;
		}
		return cnt * esz;
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		BlccNode **m = blcc_tag_members(p, ty->text, &n);
		int i;

		if (m == 0 || n == -1) {
			return -1;
		}
		if (ty->imm) {   /* union: max member extent (F1 law) */
			long best = 0;
			int saw = 0;

			for (i = 0; i < n; i++) {
				BlccNode *w = m[i];
				long cs;

				if (w->imm > 0) {
					if (w->imm == 1) {
						continue;
					}
					cs = (w->imm - 1 + 7) / 8;
				} else {
					cs = blcc_csize(p, w->kids[0]);
				}
				if (cs < 0) {
					return -1;
				}
				saw = 1;
				if (cs > best) {
					best = cs;
				}
			}
			if (!saw && n > 0) {
				return -1;   /* padding-only union posture */
			}
			return best;
		}
		{
			long off = 0, a;

			for (i = 0; i < n; i++) {
				BlccNode *w = m[i];
				long msz, mal, o;

				if (w->imm == 1) {
					continue;   /* :0 pad consumes nothing */
				}
				if (w->imm > 0) {
					off += (w->imm - 1 + 7) / 8;
					continue;
				}
				if (w->kids[0]->kind == BLCC_AST_ARRAY_TYPE
				    && w->kids[0]->imm == 1) {
					continue;   /* FAM: zero size contribution
						 * (§1 row 13; align via
						 * blcc_calign below) */
				}
				msz = blcc_csize(p, w->kids[0]);
				mal = blcc_calign(p, w->kids[0]);
				if (msz < 0 || mal <= 0) {
					return -1;
				}
				o = (off + mal - 1) / mal * mal;
				off = o + msz;
			}
			a = blcc_calign(p, ty);
			if (a <= 0) {
				a = 1;
			}
			return (off + a - 1) / a * a;
		}
	}
	return -1;
}
