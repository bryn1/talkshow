/*
 * c/src/parser_decl_slots.c — the initializer slot model faces: flat-name scan, slot resolution, the merge law (the normalizer's machinery) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
void blcc_sema_tok_m(BlccParser *p, const Tok *t, const char *pre,
                     const char *nm, const char *post);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
BlccNode *blcc_unqual(BlccNode *ty);
long blcc_csize(BlccParser *p, BlccNode *ty);
int pd_find_field_slot(BlccParser *p, BlccNode **slots, int n,
                           BlccNode *ty, const char *name, const Tok *at,
                           int *descend);
BlccNode *pd_merge_init(BlccParser *p, BlccNode *a, BlccNode *b,
                            BlccNode *pos);

extern int strcmp(const char *a, const char *b);

/* flat field names of a tag, through anonymous struct members (T+7). */
static int flat_has_name(BlccParser *p, const char *tag, const char *name,
                         int depth)
{
	int n = 0;
	BlccNode **m;
	int i;

	if (depth > 8) {
		return 0;
	}
	m = blcc_tag_members(p, tag, &n);
	if (m == 0 || n < 0) {
		return 0;
	}
	for (i = 0; i < n; i++) {
		if (m[i]->text != 0 && strcmp(m[i]->text, name) == 0) {
			return 1;
		}
		if (m[i]->text == 0 && m[i]->n_kids > 0
		    && blcc_unqual(m[i]->kids[0])->kind
		    == BLCC_AST_STRUCT_TYPE) {
			if (flat_has_name(p, m[i]->kids[0]->text, name,
			    depth + 1)) {
				return 1;
			}
		}
	}
	return 0;
}

int pd_fam_slot_of(BlccNode *ty)
{
	return ty != 0 && ty->kind == BLCC_AST_ARRAY_TYPE && ty->imm == 1;
}

/* era _init_slots: the slot-view. Returns wrapper nodes (n slots); -1 =
 * the None posture. */
BlccNode **pd_init_slots(BlccParser *p, BlccNode *ty, int lit, int *n)
{
	BlccNode *u = blcc_unqual(ty);
	int n_m = 0, i, k;
	BlccNode **m, **slots, **keep;

	*n = -1;
	if (u == 0 || u->kind != BLCC_AST_STRUCT_TYPE) {
		return 0;
	}
	m = blcc_tag_members(p, u->text, &n_m);
	if (m == 0 || n_m == -1) {
		return 0;
	}
	/* Slots are a subset of members, so n_m bounds keep exactly
	 * (the +1 keeps a zero-member tag allocatable, as before);
	 * a fixed [64] here overflowed on wide structs (perf-event
	 * tables), smashing the stack canary. */
	keep = blcc_arena_alloc(&p->c->arena,
	    sizeof(BlccNode *) * (size_t)(n_m + 1));
	if (keep == 0) {
		return 0;
	}
	k = 0;
	for (i = 0; i < n_m; i++) {
		BlccNode *mt = m[i]->kids[0];

		if (m[i]->imm == 1) {     /* width-0 pad: NO init slot */
			continue;
		}
		if (m[i]->imm > 1) {      /* bitfield: unit type answers */
			keep[k++] = m[i];
			continue;
		}
		if (blcc_csize(p, mt) < 0 && lit && pd_fam_slot_of(mt)) {
			/* the LIT flex arm: a ZERO-size slot (W15d) */
			keep[k++] = m[i];
			continue;
		}
		if (blcc_csize(p, mt) < 0) {
			return 0;         /* the §2.13 None posture */
		}
		keep[k++] = m[i];
	}
	slots = blcc_arena_alloc(&p->c->arena,
	    sizeof(BlccNode *) * (size_t)(k > 0 ? k : 1));
	if (slots == 0) {
		return 0;
	}
	for (i = 0; i < k; i++) {
		slots[i] = keep[i];
	}
	*n = k;
	return slots;
}

/* era _find_field_slot: named wins; else a promoted anon name (descend).
 * Returns the slot idx or -1 (with the era LOUD). */
int pd_find_field_slot(BlccParser *p, BlccNode **slots, int n,
                           BlccNode *ty, const char *name, const Tok *at,
                           int *descend)
{
	int i;

	*descend = 0;
	for (i = 0; i < n; i++) {
		if (slots[i]->text != 0 && strcmp(slots[i]->text, name) == 0) {
			return i;
		}
	}
	for (i = 0; i < n; i++) {
		BlccNode *st = blcc_unqual(slots[i]->kids[0]);

		if (slots[i]->text == 0 && st->kind == BLCC_AST_STRUCT_TYPE
		    && flat_has_name(p, st->text, name, 1)) {
			*descend = 1;
			return i;
		}
	}
	blcc_sema_tok_m(p, at, "designator: no member '", name,
	    "' in the initialized aggregate (\xc2\xa7""1 row 10)");
	return -1;
}

/* era _merge_init: later designation overwrites leaf-by-leaf; ZeroFill
 * never erases. */
BlccNode *pd_merge_init(BlccParser *p, BlccNode *a, BlccNode *b,
                            BlccNode *pos)
{
	if (a == 0 || a->kind == BLCC_AST_ZERO_FILL) {
		return b;
	}
	if (b != 0 && b->kind == BLCC_AST_ZERO_FILL) {
		return a;
	}
	if (a->kind == BLCC_AST_INIT_LIST && b->kind == BLCC_AST_INIT_LIST) {
		BlccNode *out = blcc_ast_new(p->c, BLCC_AST_INIT_LIST, 0,
		    pos->line, pos->col);
		long i, n = a->n_kids > b->n_kids ? a->n_kids : b->n_kids;

		if (out == 0) {
			return 0;
		}
		for (i = 0; i < n; i++) {
			BlccNode *x = i < a->n_kids ? a->kids[i] : 0;
			BlccNode *y = i < b->n_kids ? b->kids[i] : 0;
			BlccNode *zf;

			if (x == 0 || y == 0) {
				zf = blcc_ast_new(p->c, BLCC_AST_ZERO_FILL,
				    0, pos->line, pos->col);
				if (x == 0) {
					x = zf;
				}
				if (y == 0) {
					y = zf;
				}
			}
			blcc_ast_add(p->c, out,
			    pd_merge_init(p, x, y, pos));
		}
		return out;
	}
	return b;
}

/* ---- the designated-struct FAM fallback (parser_decl_norm arm) ------ */
int pd_desig_code(const BlccNode *d);
BlccNode *pd_desig_value(BlccNode *d);
BlccNode *pd_desig_tail(BlccNode *d);
const char *pd_desig_field(BlccParser *p, BlccNode *d);

/* true when the node tree contains a DESIG (a nested designator). */
static int pd_tree_has_desig(BlccNode *n)
{
	long i;

	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_DESIG) {
		return 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (pd_tree_has_desig(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

/* FAM-tolerant slot fallback for the DESIGNATED struct arm: pd_init_slots
 * returns the §2.13 None posture when a member is unsizable, so a FAM
 * struct (kernel_events __empty_callchain: `{ .nr = 0, }`) would leak a
 * raw Desig to the data layer. Build slots keeping sized members,
 * bitfields and the FAM, skipping width-0 pads; any other unsizable
 * member (anonymous inner struct, incomplete member) is kept too — an
 * undesignated slot zero-fills, a designated one recurses into its
 * type. Returns 0 when the struct is not a plain struct, the tag has
 * no stored members, or an initializer designates the FAM member with
 * a SIMPLE value (the era parse-level law keeps a FAM designator raw
 * for the data layer's placement; a nested-designator FAM value, e.g.
 * the init_mm cpu_bitmap range run, still normalizes). */
BlccNode **pd_fam_fallback_slots(BlccParser *p, BlccNode *ty,
    BlccNode *init, int *n)
{
	BlccNode *u = blcc_unqual(ty);
	int n_m = 0, i, k = 0;
	BlccNode **m, **keep;
	const char *fam_name = 0;

	*n = -1;
	if (u == 0 || u->kind != BLCC_AST_STRUCT_TYPE || u->imm) {
		return 0;
	}
	m = blcc_tag_members(p, u->text, &n_m);
	if (m == 0 || n_m == -1) {
		return 0;
	}
	keep = blcc_arena_alloc(&p->c->arena,
	    sizeof(BlccNode *) * (size_t)(n_m + 1));
	if (keep == 0) {
		return 0;
	}
	for (i = 0; i < n_m; i++) {
		BlccNode *mt = m[i]->kids[0];

		if (m[i]->imm == 1) {
			continue;
		}
		if (m[i]->imm > 1 || blcc_csize(p, mt) >= 0) {
			keep[k++] = m[i];
			continue;
		}
		if (pd_fam_slot_of(mt)) {
			fam_name = m[i]->text;
		}
		keep[k++] = m[i];
	}
	if (fam_name != 0) {
		for (i = 0; i < (int)init->n_kids; i++) {
			const char *fname;
			BlccNode *rest, *value;

			if (init->kids[i]->kind != BLCC_AST_DESIG
			    || pd_desig_code(init->kids[i]) != 0) {
				continue;
			}
			fname = pd_desig_field(p, init->kids[i]);
			if (fname == 0 || strcmp(fname, fam_name) != 0) {
				continue;
			}
			rest = pd_desig_tail(init->kids[i]);
			value = rest != 0 ? rest : pd_desig_value(init->kids[i]);
			if (!pd_tree_has_desig(value)) {
				return 0;
			}
		}
	}
	*n = k;
	return keep;
}
