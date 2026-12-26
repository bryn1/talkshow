/*
 * c/src/parse_fold_off1.c — parser_core.py: the unsizable-why + the flat offsetof walk (the FLAT layout face) + the shared message composer pf_cat2 (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
void *blcc_grow(BlccParser *p, void *ptr, int *cap, int need, size_t esz);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
int blcc_tag_packed(BlccParser *p, const char *ident);
long blcc_type_size_of(const char *name);
long blcc_calign(BlccParser *p, BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
unsigned pf_split_q(BlccNode *ty, BlccNode **spine);
const char *pf_cat2(BlccParser *p, const char *a, const char *b);

extern void *memset(void *d, int c, size_t n);

/* ---- parser_core.py: the unsizable-why + the flat offsetof walk ---------- */

/* era self._ff_why: set-once scratch, RESET at every resolve_offsetof
 * entry (the era attribute face; single-threaded harness). */
const char *pf_ff_why;

const char *pf_cat2(BlccParser *p, const char *a, const char *b)
{
	return blcc_msg(p, a, b, "");
}

static const char *why_unsizable(BlccParser *p, BlccNode *ty)
{
	BlccNode *s;

	if (ty == 0) {
		return "type not known to the fold";
	}
	(void)pf_split_q(ty, &s);
	ty = s;
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		if (ty->imm == 1) {
			return pf_cat2(p, "array of ",
			    why_unsizable(p, ty->kids[0]));
		}
		if (ty->n_kids < 2 || ty->kids[1] == 0) {
			return pf_cat2(p, "incomplete array of ",
			    why_unsizable(p, ty->kids[0]));
		}
		{
			long v;

			if (blcc_fold_truthy(p, ty->kids[1], &v) == 0) {
				return pf_cat2(p,
				    "array with a non-constant size of ",
				    why_unsizable(p, ty->kids[0]));
			}
			return pf_cat2(p, "array of ",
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

void pf_ff(const char *why)
{
	if (pf_ff_why == 0) {
		pf_ff_why = why;
	}
}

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

int pf_offsetof_flat_one(BlccParser *p, BlccNode *ty, FlatVec *out)
{
	int n;
	BlccNode **ms = blcc_tag_members(p, ty->text, &n);
	int packed = blcc_tag_packed(p, ty->text);
	int i;

	if (ms == 0 || n == -1) {
		pf_ff(blcc_msg(p, "'", ty->text,
		    "' is an incomplete type (no definition here)"));
		return -1;                       /* era None */
	}
	if (ty->imm) {
		/* UNION: every member sits at the base (§2.8). */
		for (i = 0; i < n; i++) {
			BlccNode *m = ms[i];

			if (blcc_csize(p, m->kids[0]) < 0
			    || blcc_calign(p, m->kids[0]) < 0) {
				pf_ff(blcc_msg(p, "member '",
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
				if (pf_offsetof_flat_one(p, m->kids[0],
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
					pf_ff(blcc_msg(p, "'", ty->text,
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
					pf_ff(blcc_msg(p,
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
					pf_ff(blcc_msg(p, "member '",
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
					if (pf_offsetof_flat_one(p, mt, &inner)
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
