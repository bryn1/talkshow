/*
 * reason: the era data.py bitfield fold (_bf_data_guard/_bf_norm/
 * _bf_merge) is one law; it rides beside data_bytes.c, which calls
 * it from the struct and union initializer arms.
 * c/src/data_bf.c — bitfield initializer emission (T11-pre17, MC
 * 13792 phase 2): split from data_bytes.c at the 600-line cap.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* ---- bitfield initializer (era data.py _bf_data_guard/_bf_norm/_bf_merge) */
/* DfDfBfSup is declared in codegen_int.h. */

/* era _BF_UNS: the extraction-model unit set (expr_emitter.py). */
static int df_bf_unit_ok(const char *un)
{
	return strcmp(un, "char") == 0 || strcmp(un, "signed char") == 0
	    || strcmp(un, "unsigned char") == 0
	    || strcmp(un, "short") == 0 || strcmp(un, "unsigned short") == 0
	    || strcmp(un, "int") == 0 || strcmp(un, "unsigned int") == 0
	    || strcmp(un, "long") == 0 || strcmp(un, "unsigned long") == 0
	    || strcmp(un, "long long") == 0
	    || strcmp(un, "unsigned long long") == 0
	    || strcmp(un, "_Bool") == 0;
}

/* era _bf_norm: _Bool normalizes to 0/1 before the width mask. */
static long long df_bf_norm(BlccNode *init, const BlccTyBit *bd, long v)
{
	(void)init;
	if (strcmp(bd->unit_name, "_Bool") == 0) {
		return v != 0 ? 1 : 0;
	}
	return v;
}

/* Fold one bitfield initializer into a DfBfSup; 0 on guard/fold failure. */
int df_bf_collect(BlccCodegen *g, BlccNode *init,
                         const BlccTyBit *bd, DfBfSup *s)
{
	DfVal v;

	if (bd->width <= 0 || bd->width > 64 || !df_bf_unit_ok(bd->unit_name)) {
		cg_ice(g, "bitfield unit type has no extraction model");
		return 0;
	}
	if (!df_const(g, init, &v)) {
		return 0;
	}
	if (v.is_lab) {
		df_err_set(g, init, "address initializer inside a bitfield "
		           "slot is not in the subset (§5)", "initializer");
		return 0;
	}
	s->uoff = bd->unit_byte;
	s->bit = bd->bit;
	s->width = bd->width;
	s->v = df_bf_norm(init, bd, v.v);
	return 1;
}

/* era _bf_merge + _entries_from_maps: fold bit contributions into the
 * entry stream, rebuilding exactly `total` bytes (labels overlap a bit
 * unit LOUD). */
void df_bf_merge(BlccCodegen *g, long total, BlccBVec *out,
                        const DfBfSup *sup, int n_sup, BlccNode *init)
{
	unsigned char *vals;
	const char **labs;
	long pos = 0;
	int k, i;

	vals = blcc_arena_alloc(&g->c->arena, (size_t)total);
	labs = blcc_arena_alloc(&g->c->arena,
	    sizeof(char *) * (size_t)(total + 1));
	if (vals == 0 || labs == 0) {
		return;
	}
	for (i = 0; i < total; i++) {
		vals[i] = 0;
		labs[i] = 0;
	}
	labs[total] = 0;
	for (k = 0; k < out->n; k++) {
		if (out->e[k].kind == 0) {
			vals[pos] = (unsigned char)out->e[k].v;
			pos++;
		} else if (out->e[k].kind == 2) {
			pos += out->e[k].v;
		} else {
			long p;
			for (p = pos; p < pos + 8; p++) {
				labs[p] = out->e[k].lab;
			}
			pos += 8;
		}
	}
	for (k = 0; k < n_sup; k++) {
		long long cur = 0;
		long p;
		for (p = sup[k].uoff; p < sup[k].uoff + sup[k].ub; p++) {
			if (labs[p] != 0) {
				df_err_set(g, init,
				    "address initializer inside a bitfield "
				    "unit is not in the subset (§5)",
				    "initializer");
				return;
			}
		}
		for (p = sup[k].uoff; p < sup[k].uoff + sup[k].ub; p++) {
			cur |= (long long)vals[p] << (8 * (p - sup[k].uoff));
		}
		if (sup[k].width < 64) {
			long long mask = ((long long)1 << sup[k].width) - 1;
			cur = ((cur & ~(mask << sup[k].bit))
			       | ((sup[k].v & mask) << sup[k].bit))
			    & (((long long)1 << (8 * sup[k].ub)) - 1);
		} else {
			cur = (sup[k].v << sup[k].bit);
		}
		for (p = sup[k].uoff; p < sup[k].uoff + sup[k].ub; p++) {
			vals[p] = (unsigned char)(cur >> (8 * (p - sup[k].uoff)));
		}
	}
	out->n = 0;
	for (i = 0; i < total;) {
		if (labs[i] != 0) {
			df_bvec_push(g, out, 1, 0, labs[i]);
			i += 8;
		} else if (vals[i]) {
			df_bvec_push(g, out, 0, vals[i], 0);
			i++;
		} else {
			int j = i;
			while (j < total && !vals[j] && labs[j] == 0) {
				j++;
			}
			df_bvec_push(g, out, 2, j - i, 0);
			i = j;
		}
	}
}

