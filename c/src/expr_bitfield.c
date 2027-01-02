/*
 * c/src/expr_bitfield.c — bitfield member emission (MC 13792 phase 2 /
 * T11-pre12): era expr_emitter.py _ex_bitfield/_bf_store/_bf_assignop/
 * _bf_incdec UNPACKED arms. The C layout (type_layout.c) is
 * unpacked-only (packed=False), so the descriptor is the era
 * (unit_byte, bit-in-unit, width, unit-name) tuple from the layout
 * slots; the packed byte-window arms have no C layout to ride.
 * int128-unit: LOUD, as the Python _bf_access_guard.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
extern int strcmp(const char *a, const char *b);

typedef struct { long unit_byte; int bit; int width; const char *unit; } BfD;

static const BlccTy *mkb(BlccCodegen *g, const char *name, BlccNode *at)
{
	int bid = blcc_ty_builtin_id(name);
	return bid >= 0 ? blcc_ty_builtin(g->c, bid, g->path, at->line,
	    at->col) : 0;
}

static int bf_uns_name(const char *un, const char **out)
{
	if (strcmp(un, "char") == 0 || strcmp(un, "signed char") == 0
	    || strcmp(un, "unsigned char") == 0 || strcmp(un, "_Bool") == 0) {
		*out = "unsigned char"; return 1;
	}
	if (strcmp(un, "short") == 0 || strcmp(un, "unsigned short") == 0) {
		*out = "unsigned short"; return 1;
	}
	if (strcmp(un, "int") == 0 || strcmp(un, "unsigned int") == 0) {
		*out = "unsigned int"; return 1;
	}
	if (strcmp(un, "long") == 0 || strcmp(un, "unsigned long") == 0) {
		*out = "unsigned long"; return 1;
	}
	if (strcmp(un, "long long") == 0
	    || strcmp(un, "unsigned long long") == 0) {
		*out = "unsigned long long"; return 1;
	}
	return 0;
}
static int bf_signed(const char *un)
{
	const char *u = 0;
	return strcmp(un, "_Bool") != 0 && bf_uns_name(un, &u)
	    && strcmp(u, un) != 0;
}
/* Descriptor for a SELECT, 0 when not a bitfield (or ICE on bad unit). */
int cg_bf_find(BlccCodegen *g, BlccNode *n, BfD *d)
{
	const BlccTy *bt = cg_decay(g, cg_expr_ty(g, n->kids[0]));
	BlccTyLayout out;
	int i;
	if (n->n_kids < 1 || bt == 0) return 0;
	if (n->imm != 0) {
		if (bt->kind != BLCC_TY_PTR) return 0;
		bt = cg_decay(g, bt->inner);
	}
	while (bt->kind == BLCC_TY_QUAL) bt = bt->inner;
	if (bt->kind != BLCC_TY_STRUCT
	    || blcc_ty_layout(&g->tm, bt, 0, &out) != 0) return 0;
	for (i = 0; i < out.n_slots; i++) {
		if (out.slots[i].name != 0 && out.slots[i].is_bit
		    && strcmp(out.slots[i].name, n->text) == 0) {
			const char *u = 0;
			if (out.slots[i].bit.width <= 0
			    || out.slots[i].bit.width > 64
			    || !bf_uns_name(out.slots[i].bit.unit_name, &u)) {
				cg_ice(g, "bitfield unit type has no extraction model");
				return 0;
			}
			d->unit_byte = out.slots[i].bit.unit_byte;
			d->bit = out.slots[i].bit.bit;
			d->width = out.slots[i].bit.width;
			d->unit = out.slots[i].bit.unit_name;
			return 1;
		}
	}
	return 0;
}
int cg_bf_probe(BlccCodegen *g, BlccNode *n)
{
	BfD d;
	return cg_bf_find(g, n, &d);
}
static void bf_addr(BlccCodegen *g, BlccNode *n)
{
	if (n->imm != 0) cg_expr(g, n->kids[0]);
	else cg_ex_addr(g, n->kids[0]);
}
/* %rax = field value; base address (incl. unit_byte) is in %rax.
 * base_slot (non-null) reloads the parked unit base first — era
 * _bf_field_at_base `movq base_slot, %rax`, shared by assignop/incdec. */
static void bf_read_at_base(BlccCodegen *g, BlccNode *n, const BfD *d,
    const char *base_slot)
{
	const char *u = 0; int left, right;
	bf_uns_name(d->unit, &u);
	if (base_slot != 0) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rax", base_slot));
	}
	if (d->unit_byte) cg_e(g, cg_fmt(g->c, "addq $%ld, %%rax", d->unit_byte));
	cg_load(g, mkb(g, u, n), "(%rax)", n);
	left = 64 - d->bit - d->width;
	if (left) cg_e(g, cg_fmt(g->c, "shlq $%ld, %%rax", (long)left));
	right = 64 - d->width;
	if (right)
		cg_e(g, cg_fmt(g->c, "%s $%ld, %%rax",
		    bf_signed(d->unit) ? "sarq" : "shrq", (long)right));
}
/* Stored-value re-intern (era _bf_store tail). */
static void bf_reintern(BlccCodegen *g, const BfD *d)
{
	int left = 64 - d->width;
	if (left) {
		cg_e(g, cg_fmt(g->c, "shlq $%ld, %%rax", (long)left));
		cg_e(g, cg_fmt(g->c, "%s $%ld, %%rax",
		    bf_signed(d->unit) ? "sarq" : "shrq", (long)left));
	}
}
int cg_bf_read(BlccCodegen *g, BlccNode *n)
{
	BfD d;
	if (!cg_bf_find(g, n, &d)) return 0;
	bf_addr(g, n);
	bf_read_at_base(g, n, &d, 0);
	return 1;
}
/* value in %rax when value_ready; else evaluate kids[1] (plain assign).
 * base_slot: register holding the struct-base address (incl. unit_byte
 * NOT yet added), or 0 to evaluate the base here. */
static void bf_store(BlccCodegen *g, BlccNode *sel, BlccNode *n,
    const BfD *d, int value_ready, const char *base_slot)
{
	const char *u = 0; const char *t; long long keep;
	bf_uns_name(d->unit, &u);
	if (!value_ready) {
		cg_fp_guard(g, cg_expr_ty(g, n->kids[1]), mkb(g, d->unit, sel), sel, "bitfield");
		cg_expr(g, n->kids[1]);
	}
	if (strcmp(d->unit, "_Bool") == 0) cg_conv(g, mkb(g, "_Bool", n), n);
	t = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t));
	if (base_slot != 0) {
		cg_e(g, cg_fmt(g->c, "movq %s, %%rdx", base_slot));
	} else {
		bf_addr(g, sel);
		cg_e(g, "movq %rax, %rdx");
	}
	cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t));
	if (64 - d->width) {
		cg_e(g, cg_fmt(g->c, "shlq $%ld, %%rcx", (long)(64 - d->width)));
		cg_e(g, cg_fmt(g->c, "shrq $%ld, %%rcx", (long)(64 - d->width)));
	}
	if (d->bit) cg_e(g, cg_fmt(g->c, "shlq $%ld, %%rcx", (long)d->bit));
	cg_load(g, mkb(g, u, n),
	    d->unit_byte ? cg_fmt(g->c, "%ld(%%rdx)", d->unit_byte) : "(%rdx)", n);
	{
		unsigned long long m = d->width == 64 ? ~0ULL
		    : (((1ULL << d->width) - 1) << d->bit);
		keep = (long long)(~m);
	}
	if ((unsigned long long)keep >= (1ULL << 63)) keep -= 0; /* keep is
	    already the signed image of ~m */
	if (keep >= -(1LL << 31) && keep < (1LL << 31))
		cg_e(g, cg_fmt(g->c, "andq $%ld, %%rax", (long)keep));
	else {
		cg_e(g, cg_fmt(g->c, "movabsq $%ld, %%rsi", (long)keep));
		cg_e(g, "andq %rsi, %rax");
	}
	cg_e(g, "orq %rcx, %rax");
	cg_expr_store(g, mkb(g, u, n),
	    d->unit_byte ? cg_fmt(g->c, "%ld(%%rdx)", d->unit_byte) : "(%rdx)", "a", n);
	cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t));
	bf_reintern(g, d);
	cg_unt(g, 1);
}
void cg_bf_assign(BlccCodegen *g, BlccNode *n)
{
	BfD d;
	if (cg_bf_find(g, n->kids[0], &d)) bf_store(g, n->kids[0], n, &d, 0, 0);
}
static const BlccTy *bf_promote(BlccCodegen *g, const BlccTy *ty, BlccNode *at)
{
	if (ty->kind == BLCC_TY_BUILTIN
	    && (ty->bid == BLCC_B_CHAR || ty->bid == BLCC_B_SIGNED_CHAR
	        || ty->bid == BLCC_B_UNSIGNED_CHAR || ty->bid == BLCC_B_SHORT
	        || ty->bid == BLCC_B_UNSIGNED_SHORT || ty->bid == BLCC_B_BOOL))
		return mkb(g, "int", at);
	return ty;
}
void cg_bf_assignop(BlccCodegen *g, BlccNode *n)
{
	BfD d; const BlccTy *nty; const char *op, *t0, *t1; const char *vt;
	if (!cg_bf_find(g, n->kids[0], &d)) return;
	op = n->text;
	vt = 0; (void)vt;
	nty = bf_promote(g, cg_decay(g, cg_expr_ty(g, n)), n);
	cg_fp_guard(g, cg_expr_ty(g, n->kids[1]), nty, n, "bitfield");
	cg_expr(g, n->kids[1]);
	cg_conv(g, nty, n);
	t0 = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t0));
	bf_addr(g, n->kids[0]);
	t1 = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t1));
	bf_read_at_base(g, n, &d, t1);
	cg_e(g, cg_fmt(g->c, "movq %s, %%rcx", t0));   /* era E2: t0 -> rcx */
	if (strcmp(op, "/=") == 0 || strcmp(op, "%=") == 0) {
		if (blcc_ty_is_unsigned(nty)) { cg_e(g, "xorl %edx, %edx"); cg_e(g, "divq %rcx"); }
		else { cg_e(g, "cqto"); cg_e(g, "idivq %rcx"); }
		if (strcmp(op, "%=") == 0) cg_e(g, "movq %rdx, %rax");
	} else if (strcmp(op, "<<=") == 0 || strcmp(op, ">>=") == 0) {
		cg_e(g, cg_fmt(g->c, "%s %%cl, %%rax",
		    strcmp(op, "<<=") == 0 ? "shlq"
		    : (blcc_ty_is_unsigned(nty) ? "shrq" : "sarq")));
	} else if (strcmp(op, "*=") == 0) {
		cg_e(g, "imulq %rcx, %rax");
	} else {
		cg_e(g, cg_fmt(g->c, "%s %%rcx, %%rax", op[0] == '+' ? "addq"
		    : op[0] == '-' ? "subq" : op[0] == '&' ? "andq"
		    : op[0] == '|' ? "orq" : "xorq"));
	}
	bf_store(g, n->kids[0], n, &d, 1, t1);
	cg_unt(g, 2);
}
void cg_bf_incdec(BlccCodegen *g, BlccNode *n)
{
	BfD d; const char *t1, *t2 = 0;
	if (!cg_bf_find(g, n->kids[0], &d)) return;
	bf_addr(g, n->kids[0]);
	t1 = cg_t(g);
	cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t1));
	bf_read_at_base(g, n, &d, t1);
	if (n->imm == 0) { /* postfix: yield the old value */
		t2 = cg_t(g);
		cg_e(g, cg_fmt(g->c, "movq %%rax, %s", t2));
	}
	cg_e(g, cg_fmt(g->c, "addq $%ld, %%rax",
	    strcmp(n->text, "--") == 0 ? -1 : 1));
	bf_store(g, n->kids[0], n, &d, 1, t1);
	if (t2) { cg_e(g, cg_fmt(g->c, "movq %s, %%rax", t2)); cg_unt(g, 2); }
	else cg_unt(g, 1);
	cg_conv(g, cg_expr_ty(g, n->kids[0]), n);
}
