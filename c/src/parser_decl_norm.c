/*
 * reason: the §1 row 10 normalizer (pd_norm_init_c, era parse_decl.py
 * 319-633) is ONE recursive law function (427 lines) — splitting it
 * would be a body edit; the HY2 law is TUs move, never law (card 13841).
 * c/src/parser_decl_norm.c — the §1 row 10 initializer NORMALIZER (the
 * desig walk, positional-RESUME, ZeroFill pad, merge last-wins) + the
 * fam-supplied refusal. The slot machinery rides parser_decl_slots.c (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_sema_tok(BlccParser *p, const Tok *t, const char *msg);
void blcc_sema_f(BlccParser *p, const Tok *t, const char *found,
                 const char *msg);
const char *blcc_astr(BlccParser *p, const char *s);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
void pd_fmt_idx(BlccParser *p, BlccNode *n, const char **out);
int pd_desig_code(const BlccNode *d);
BlccNode *pd_desig_value(BlccNode *d);
BlccNode *pd_desig_tail(BlccNode *d);
const char *pd_desig_field(BlccParser *p, BlccNode *d);
long pd_desig_idx(BlccParser *p, BlccNode *node, const Tok *at);
int pd_fam_slot_of(BlccNode *ty);
BlccNode **pd_fam_fallback_slots(BlccParser *p, BlccNode *ty,
    BlccNode *init, int *n);
BlccNode **pd_init_slots(BlccParser *p, BlccNode *ty, int lit, int *n);
int pd_find_field_slot(BlccParser *p, BlccNode **slots, int n,
                           BlccNode *ty, const char *name, const Tok *at,
                           int *descend);
BlccNode *pd_merge_init(BlccParser *p, BlccNode *a, BlccNode *b,
                            BlccNode *pos);
BlccNode *pd_norm_init_c(BlccParser *p, BlccNode *ty_in,
                             BlccNode *init_in, const Tok *at, int lit);
int pd_find_own_field(BlccParser *p, BlccNode *ty, const char *name);

extern int strcmp(const char *a, const char *b);

/* the W15d flex-supplied refusal (the SAME §5 sentence the codegen
 * KEEP-law speaks; the lit door raises it BEFORE any store). */
static int fam_supplied_refuse(BlccParser *p, BlccNode **slots, int n,
                               BlccNode **items, int n_items, const Tok *at)
{
	int i;

	for (i = 0; i < n; i++) {
		if (!pd_fam_slot_of(slots[i]->kids[0])) {
			continue;
		}
		if (i < n_items && items[i] != 0
		    && items[i]->kind != BLCC_AST_ZERO_FILL) {
			blcc_sema_f(p, at, "{", "a flexible array member "
			    "initializer is not in the subset "
			    "(\xc2\xa7""5 \xe2\x80\x94 \xc2\xa7""1 "
			    "row 13)");
			return 0;
		}
	}
	return 1;
}

BlccNode *pd_norm_init_c(BlccParser *p, BlccNode *ty_in,
                             BlccNode *init_in, const Tok *at, int lit)
{
	BlccNode *ty = blcc_unqual(ty_in);
	BlccNode *init = init_in;
	BlccNode *pos;
	int i, has_desig = 0;

	/* the §1 row 11 byte-identical law: an AGGREGATE from a compound
	 * literal measures byte-identical to the brace list (W-T). */
	if (init->kind == BLCC_AST_COMPOUND_LIT
	    && (ty->kind == BLCC_AST_ARRAY_TYPE
	        || ty->kind == BLCC_AST_STRUCT_TYPE)) {
		init = init->kids[1];
	}
	if (init->kind == BLCC_AST_DESIG) {
		/* re-wrapped nested path: ride the brace-level walk */
		BlccNode *w = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0,
		    init->line, init->col);

		if (w == 0) {
			return 0;
		}
		blcc_ast_add(p->c, w, init);
		init = w;
	}
	if (init->kind != BLCC_AST_INIT_LIST) {
		return init;
	}
	for (i = 0; i < init->n_kids; i++) {
		if (init->kids[i]->kind == BLCC_AST_DESIG) {
			has_desig = 1;
		}
	}
	pos = init;
	if (!has_desig) {
		/* positional at THIS level: recurse the normalization to
		 * member/element depth (the designated-inner law). */
		BlccNode *out = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0,
		    pos->line, pos->col);
		BlccNode **slots = 0;
		int n_slots = -1;

		if (out == 0) {
			return 0;
		}
		if (ty->kind == BLCC_AST_ARRAY_TYPE) {
			for (i = 0; i < init->n_kids; i++) {
				BlccNode *r = pd_norm_init_c(p, ty->kids[0],
				    init->kids[i], at, lit);

				if (r == 0) {
					return 0;
				}
				blcc_ast_add(p->c, out, r);
			}
			return out;
		}
		slots = pd_init_slots(p, ty, lit, &n_slots);
		if (slots == 0 || n_slots < 0) {
			return init;     /* scalar: as written */
		}
		if (lit) {
			if (fam_supplied_refuse(p, slots, n_slots,
			    init->kids, (int)init->n_kids, at) == 0) {
				return 0;
			}
		}
		for (i = 0; i < (int)init->n_kids; i++) {
			BlccNode *r;

			if (i < n_slots) {
				r = pd_norm_init_c(p, slots[i]->kids[0],
				    init->kids[i], at, lit);
			} else {
				r = init->kids[i];
			}
			if (r == 0) {
				return 0;
			}
			blcc_ast_add(p->c, out, r);
		}
		return out;
	}
	pos = init;
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		BlccNode *outv;
		/* T11-pre: growable (was cells[256] / idxs[8]). */
		BlccNode **cells = 0;
		int n_cells = 0, cells_cap = 0;
		long cur = 0;
		long declared = -1;

		if (blcc_csize(p, ty->kids[0]) < 0) {
			blcc_sema_tok(p, at, "cannot size array elements "
			    "for the initializer "
			    "(\xc2\xa7""1 row 10)");
			return 0;
		}
		if (ty->n_kids >= 2 && ty->kids[1] != 0) {
			declared = pd_desig_idx(p, ty->kids[1], at);
			if (declared == -2) {
				return 0;
			}
		}
		for (i = 0; i < init->n_kids; i++) {
			BlccNode *it = init->kids[i];
			long *idxs = 0;
			int n_idx = 0, idxs_cap = 0;
			BlccNode *rest, *value;
			int j;

			if (it->kind == BLCC_AST_DESIG) {
				int code = pd_desig_code(it);

				if (code == 0) {
					blcc_sema_tok(p, at, "'.field' "
					    "designator in an array "
					    "initializer "
					    "(\xc2\xa7""1 row 10)");
					return 0;
				}
				rest = pd_desig_tail(it);
				value = rest != 0 ? rest : pd_desig_value(it);
				if (code == 1) {
					long k1 = pd_desig_idx(p,
					    it->kids[1], at);

					if (k1 == -2) {
						return 0;
					}
					idxs = blcc_grow(p, idxs, &idxs_cap,
					    n_idx + 1, sizeof(long));
					if (idxs == 0) {
						return 0;
					}
					idxs[n_idx++] = k1;
				} else {
					long lo = pd_desig_idx(p, it->kids[1],
					    at);
					long hi = pd_desig_idx(p,
					    it->kids[2], at);
					long k;

					if (lo == -2 || hi == -2) {
						return 0;
					}
					if (hi < lo) {
						const char *a_lo, *a_hi;

						pd_fmt_idx(p, it->kids[1],
						    &a_lo);
						pd_fmt_idx(p, it->kids[2],
						    &a_hi);
						blcc_sema_tok(p, at,
						    blcc_msg(p, blcc_msg(p,
						    "range designator '",
						    a_hi, "' beyond '"),
						    a_lo,
						    "' (\xc2\xa7""1 row 10)"));
						return 0;
					}
					if (hi - lo > 1048576) {
						blcc_sema_tok(p, at,
						    "range designator "
						    "exceeds the "
						    "implementation limit "
						    "(\xc2\xa7""4)");
						return 0;
					}
					for (k = lo; k <= hi; k++) {
						idxs = blcc_grow(p, idxs,
						    &idxs_cap, n_idx + 1,
						    sizeof(long));
						if (idxs == 0) {
							return 0;
						}
						idxs[n_idx++] = k;
					}
				}
			} else {
				rest = 0;
				value = it;
				if (declared >= 0 && cur >= declared) {
					char bufn[24];
					long v = declared;
					int q = 0, mm = 0;
					char tmp[24];

					while (1) {
						tmp[mm++] = (char)('0'
						    + v % 10);
						v /= 10;
						if (v == 0) {
							break;
						}
					}
					while (mm > 0) {
						bufn[q++] = tmp[--mm];
					}
					bufn[q] = '\0';
					blcc_sema_tok(p, at,
					    blcc_msg(p, "too many "
					    "initializers for ",
					    blcc_astr(p, bufn),
					    " elements "
					    "(\xc2\xa7""4)"));
					return 0;
				}
				idxs = blcc_grow(p, idxs, &idxs_cap,
				    n_idx + 1, sizeof(long));
				if (idxs == 0) {
					return 0;
				}
				idxs[n_idx++] = cur;
				cur = cur + 1;
			}
			for (j = 0; j < n_idx; j++) {
				BlccNode *r;

				if (declared >= 0 && idxs[j] >= declared) {
					const char *ds;
					char bufn[24];
					long v = declared;
					int q = 0, mm = 0;
					char tmp[24];

					while (1) {
						tmp[mm++] = (char)('0'
						    + v % 10);
						v /= 10;
						if (v == 0) {
							break;
						}
					}
					while (mm > 0) {
						bufn[q++] = tmp[--mm];
					}
					bufn[q] = '\0';
					ds = blcc_astr(p, bufn);
					blcc_sema_tok(p, at,
					    blcc_msg(p, "too many "
					    "initializers for ", ds,
					    " elements (\xc2\xa7""4)"));
					return 0;
				}
				while (n_cells <= (int)idxs[j]) {
					cells = blcc_grow(p, cells, &cells_cap,
					    n_cells + 1, sizeof(BlccNode *));
					if (cells == 0) {
						return 0;
					}
					cells[n_cells++] = 0;
				}
				r = pd_norm_init_c(p, ty->kids[0],
				    rest != 0 ? rest : value, at, lit);
				if (r == 0) {
					return 0;
				}
				cells[idxs[j]] = pd_merge_init(p,
				    cells[idxs[j]], r, pos);
			}
			if (rest != 0 || it->kind == BLCC_AST_DESIG) {
				cur = idxs[n_idx - 1] + 1;
			}
		}
		outv = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0, pos->line,
		    pos->col);
		if (outv == 0) {
			return 0;
		}
		for (i = 0; i < n_cells; i++) {
			if (cells[i] == 0) {
				BlccNode *z = blcc_ast_new(p->c,
				    BLCC_AST_ZERO_FILL, 0, pos->line,
				    pos->col);

				if (z == 0) {
					return 0;
				}
				cells[i] = z;
			}
			blcc_ast_add(p->c, outv, cells[i]);
		}
		return outv;
	}
	/* the struct/union arm */
	{
		BlccNode **slots;
		BlccNode **outc;
		int n_slots = -1;
		long cur = 0;
		int open_slot = -1;
		BlccNode **open_names = 0;   /* slot wrappers of the run */
		int open_n = 0, open_pos = 0;

		slots = pd_init_slots(p, ty, lit, &n_slots);
		if (slots == 0 || n_slots < 0) {
			/* a FAM struct with only non-FAM (or nested-
			 * designator) designators still normalizes
			 * (kernel_events, mm_init); a simple FAM
			 * designator keeps the as-written law. */
			slots = pd_fam_fallback_slots(p, ty, init, &n_slots);
			if (slots == 0 || n_slots < 0) {
				return init;     /* non-aggregate: as written */
			}
		}
		/* n_slots is unbounded (wide perf-event structs exceed
		 * 64 members); a fixed outc[64] smashed the stack. */
		outc = blcc_arena_alloc(&p->c->arena,
		    sizeof(BlccNode *) * (size_t)(n_slots + 1));
		if (outc == 0) {
			return 0;
		}
		for (i = 0; i < n_slots; i++) {
			outc[i] = 0;
		}
		for (i = 0; i < init->n_kids; i++) {
			BlccNode *it = init->kids[i];

			if (it->kind == BLCC_AST_DESIG) {
				const char *fname;
				int s_i, descend;
				BlccNode *rest, *value, *r;

				if (pd_desig_code(it) != 0) {
					blcc_sema_tok(p, at, "'[index]' "
					    "designator in a struct/union "
					    "initializer "
					    "(\xc2\xa7""1 row 10)");
					return 0;
				}
				fname = pd_desig_field(p, it);
				s_i = pd_find_field_slot(p, slots, n_slots, ty,
				    fname, at, &descend);
				if (s_i < 0) {
					return 0;
				}
				rest = descend ? it : pd_desig_tail(it);
				value = rest != 0 ? rest : pd_desig_value(it);
				r = pd_norm_init_c(p, slots[s_i]->kids[0],
				    value, at, lit);
				if (r == 0) {
					return 0;
				}
				outc[s_i] = pd_merge_init(p, outc[s_i], r,
				    pos);
				cur = s_i + 1;
				open_slot = -1;
				if (descend) {
					/* M6m positional-RESUME: the next
					 * positional continues INSIDE the
					 * descended aggregate. */
					int oi = pd_find_own_field(p,
					    slots[s_i]->kids[0], fname);

					if (oi >= 0) {
						int nn = -1;
						BlccNode **os = pd_init_slots(p,
						    slots[s_i]->kids[0],
						    lit, &nn);

						if (os != 0 && nn > 0
						    && oi + 1 < nn
						    && os[oi + 1]->text
						        != 0) {
							open_slot = s_i;
							open_names = os;
							open_n = nn;
							open_pos = oi + 1;
						}
					}
				}
			} else {
				if (open_slot >= 0
				    && open_pos < open_n
				    && open_names[open_pos]->text != 0) {
					const char *fname =
					    open_names[open_pos]->text;
					int s_i, descend;
					BlccNode *r;

					s_i = pd_find_field_slot(p, slots,
					    n_slots, ty, fname, at,
					    &descend);
					if (s_i < 0) {
						return 0;
					}
					r = pd_norm_init_c(p,
					    slots[s_i]->kids[0], it, at,
					    lit);
					if (r == 0) {
						return 0;
					}
					outc[s_i] = pd_merge_init(p, outc[s_i],
					    r, pos);
					open_pos++;
				} else {
					BlccNode *r;

					open_slot = -1;
					if (cur >= n_slots) {
						blcc_sema_tok(p, at,
						    "excess elements in "
						    "struct initializer "
						    "(\xc2\xa7""4)");
						return 0;
					}
					r = pd_norm_init_c(p,
					    slots[cur]->kids[0], it, at,
					    lit);
					if (r == 0) {
						return 0;
					}
					outc[cur] = r;
					cur++;
				}
			}
		}
		if (lit) {
			if (fam_supplied_refuse(p, slots, n_slots, outc,
			    n_slots, at) == 0) {
				return 0;
			}
		}
		{
			BlccNode *outn = blcc_ast_new(p->c,
			    BLCC_AST_INIT_LIST, 0, pos->line, pos->col);

			if (outn == 0) {
				return 0;
			}
			for (i = 0; i < n_slots; i++) {
				if (outc[i] == 0) {
					BlccNode *z = blcc_ast_new(p->c,
					    BLCC_AST_ZERO_FILL, 0,
					    pos->line, pos->col);

					if (z == 0) {
						return 0;
					}
					outc[i] = z;
				}
				blcc_ast_add(p->c, outn, outc[i]);
			}
			return outn;
		}
	}
}

/* the innermost aggregate directly declaring `name` (desig_owner):
 * returns its slot idx (the wrappers come from pd_init_slots again) or -1. */
int pd_find_own_field(BlccParser *p, BlccNode *ty, const char *name)
{
	int n = -1, i;
	BlccNode **slots = pd_init_slots(p, ty, 0, &n);

	if (slots == 0 || n < 0) {
		return -1;
	}
	for (i = 0; i < n; i++) {
		if (slots[i]->text != 0 && strcmp(slots[i]->text, name) == 0) {
			return i;
		}
	}
	return -1;
}
