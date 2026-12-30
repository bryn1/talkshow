/*
 * reason: one concern — FLOAT_LIT decimal spelling -> IEEE-754 bits,
 * the era FloatLit face (lex_scan.py struct.pack). data_bytes.c is
 * already at the 600-line hard limit, so the bits law lives here,
 * not beside the byte-stream switch.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern double strtod(const char *, char **);
extern void *memcpy(void *, const void *, unsigned long);

/* era §1 row 14: float/double STORAGE = IEEE-754 bytes, only when
 * the literal's width matches the storage type; anything else (a
 * float literal in an int/ptr slot, an f-suffix in double storage)
 * is the §1 LOUD — the oracle's FloatLit arm verbatim. */
void df_float_emit(BlccCodegen *g, const BlccTy *ty, BlccNode *init,
    long sz, BlccBVec *out)
{
	int fsize = 0;
	unsigned long long bits = 0;
	long i;

	if (!df_float_bits(g, init, &bits, &fsize)
	    || ty->kind != BLCC_TY_BUILTIN
	    || (ty->bid != BLCC_B_FLOAT && ty->bid != BLCC_B_DOUBLE)
	    || fsize != sz) {
		df_err_set(g, init,
		    "'double'/'float' initializer needs the matching "
		    "storage type (§1 row 14)",
		    "floating literal");
		return;
	}
	for (i = 0; i < sz; i++) {
		df_bvec_push(g, out, 0, (bits >> (8 * i)) & 255, 0);
	}
}

/* The sole FP use in the engine: parse the decimal spelling to its
 * IEEE-754 bits (era struct.pack("<f"/"<d", float(raw))). No FP
 * arithmetic anywhere — bits only, matching the oracle byte-for-byte
 * (strtod is correctly rounded, as is Python's float()). */
int df_float_bits(BlccCodegen *g, BlccNode *n, unsigned long long *bits,
    int *fsize)
{
	const char *s;
	size_t len;
	char *buf;
	double d;

	if (n->text == 0 || n->len == 0) {
		return 0;
	}
	s = n->text;
	len = n->len;
	if (len > 0 && (s[len - 1] == 'f' || s[len - 1] == 'F')) {
		*fsize = 4;
		len--;
	} else {
		*fsize = 8;
		if (len > 0 && (s[len - 1] == 'l' || s[len - 1] == 'L')) {
			len--;
		}
	}
	buf = blcc_arena_alloc(&g->c->arena, len + 1);
	if (buf == 0) {
		return 0;
	}
	memcpy(buf, s, len);
	buf[len] = 0;
	d = strtod(buf, 0);
	if (*fsize == 4) {
		float f = (float)d;
		memcpy(bits, &f, sizeof(float));
	} else {
		memcpy(bits, &d, sizeof(double));
	}
	return 1;
}
