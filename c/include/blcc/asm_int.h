/*
 * c/include/blcc/asm_int.h — the T7b inline-asm internal face
 * (MC 13792 phase 2 / card 13866): the constraint record, the
 * per-operand codegen record, and the substitution/folding faces
 * shared by asm_subst.c and asm_gen.c.
 */
#ifndef BLCC_ASM_INT_H
#define BLCC_ASM_INT_H

#include "blcc/codegen.h"

typedef struct AsmCI {
	char cls;          /* r q m p g i I N n f c x */
	char fixed[4];
	char alt;
	int match;         /* numeric match or -1 */
	char *sym;         /* [name] match */
	char cc[4];
	int early;
	int readwrite;
} AsmCI;

typedef struct AsmOp {
	BlccNode *node;      /* ASM_OPERAND node */
	AsmCI ci;
	int form;            /* 0 reg, 1 mem, 2 imm, 3 match */
	const char *reg;
	const char *mem;
	int is_sym;
	long imm;
	const char *sym_name;
	long sym_off;
	const char *vslot;
	long aslot;
} AsmOp;

int asm_parse_constraint(BlccCodegen *g, const char *cstr, BlccNode *at,
    AsmCI *ci);
int asm_norm_clobber(BlccCodegen *g, BlccNode *at, const char *raw,
    char *out, size_t cap);
void asm_implicit(const char *tmpl, const char **uses, int *n_use,
    const char **defs, int *n_def);
int asm_fold(BlccCodegen *g, BlccNode *e, int *is_sym, long *val,
    const char **sym_name, long *sym_off);
const char *asm_static(BlccCodegen *g, BlccNode *e);
const char *asm_static_value(BlccCodegen *g, BlccNode *e);
char *asm_subst(BlccCodegen *g, const char *tmpl, AsmOp *ops, int nops,
    BlccNode *stmt);
void cg_stmt_asm(BlccCodegen *g, BlccNode *n);
void alloc_ops(BlccCodegen *g, AsmOp *ops, int nops, int n_out,
    char **clo, int n_clo, const char **iuse, int n_use,
    const char **idef, int n_def, BlccNode *stmt);
long op_width(BlccCodegen *g, AsmOp *o, BlccNode *at);
void eval_in(BlccCodegen *g, AsmOp *o, BlccNode *stmt);
void addr_emit(BlccCodegen *g, AsmOp *o);
const char *plus_off(char *buf, size_t cap, long off);
void asm_bad(BlccCodegen *g, BlccNode *at, const char *found,
    const char *msg);
char *asm_fmt(BlccCodegen *g, const char *fmt, ...);
const char *asm_reg_name(BlccCodegen *g, const char *reg, long w,
    const char *mod, BlccNode *at);
long cg_slot_long(BlccCodegen *g, BlccNode *at);

#endif /* BLCC_ASM_INT_H */
