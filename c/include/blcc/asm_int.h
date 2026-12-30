#ifndef BLCC_ASM_INT_H
#define BLCC_ASM_INT_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define AS_MAX_SECTIONS 128
#define AS_MAX_SYMBOLS 32768
#define AS_MAX_LABELS 32768
#define AS_MAX_ITEMS 262144

/* Section flags (subset of ELF) */
#define ASF_WRITE 1
#define ASF_ALLOC 2
#define ASF_EXEC  4
#define ASF_NOBITS 8 /* .bss */

typedef struct {
    char name[64];
    int flags;          /* ASF_* */
    int align;          /* max requested alignment */
    int is_code;        /* AX: .align pads with NOPs, else zeros */
    unsigned char *data; /* PROGBITS bytes */
    size_t len, cap;
    int rela_off;       /* index into AsReloc array start, -1 none */
    int nrel;
    int used;           /* content (insn/data/label/.align) placed here */
    int first_content_item; /* item index of first content in this section, -1 */
    int first_switch_item;  /* item count at first switch to this section, -1 */
} AsSection;

/* symbol: bind 0 LOCAL 1 GLOBAL 2 WEAK; type 0 NOTYPE 1 OBJECT 2 FUNC 3 SECTION */
typedef struct {
    char name[128];
    int bind, type;
    long size;
    int ndx;            /* section index or -1 UND */
    long value;
    int defined;        /* label defined (value/ndx set by definition) */
    int is_section;     /* section symbol (name = section name) */
    int sec_idx;        /* for section symbols: section index */
    int first_reloc_item; /* item index of first reloc needing this section symbol, -1 */
    int create_item;       /* item count when this symbol was first created */
} AsSym;

typedef struct {
    int off;            /* offset in owner section */
    int sym;            /* AsSym index */
    int type;           /* R_X86_64_* */
    long addend;
    int owner;          /* section index */
    int defer;          /* cross-section branch: GNU as appends these last */
} AsReloc;

/* label: named (incl .L local) or numeric */
typedef struct {
    char name[128];     /* numeric labels: name = "N:" with dir resolved at use */
    int numeric;        /* 1 if name is a digit (1: style) */
    int sec_idx;
    long offset;
    int sym;            /* AsSym index if named and in symtab, else -1 */
    int stamp;          /* pass id when offset was last set */
    int item_no;        /* item index of this label's definition */
    int frag;           /* fragment id of the defining item */
} AsLabel;

typedef enum {
    IT_LABEL, IT_INSN, IT_ALIGN, IT_BYTE, IT_ZERO, IT_SKIP, IT_DIRECTIVE
} AsItemKind;

/* One parsed line. Operand text is kept raw; encoding happens in the
 * sizing/emit passes (as_encode.c) so branches can fixpoint. */
typedef struct {
    AsItemKind kind;
    char text[512];     /* insn mnemonic or directive payload (raw) */
    char label[2048];    /* IT_LABEL name / directive operands */
    int cur_sec;        /* section index at parse time */
    long offset;        /* offset in cur_sec (computed in sizing) */
    int size;           /* encoded size (insn/align/data), -1 unknown yet */
    int insn_no;        /* index into AsInsn for IT_INSN */
    int frag;           /* fragment id (breaks at .align/.skip/.zero/section switch) */
} AsItem;

/* Parsed instruction: mnemonic + operand strings. */
typedef struct {
    char mnem[32];
    char ops[4][160];
    int nops;
    int prefix; /* 0xF3/0xF2/0xF0 from a same-line rep/lock, else 0 */
} AsInsn;

typedef struct {
    AsSection secs[AS_MAX_SECTIONS];
    int nsecs;
    AsSym syms[AS_MAX_SYMBOLS];
    int nsyms;
    AsLabel labels[AS_MAX_LABELS];
    int nlabels;
    AsItem items[AS_MAX_ITEMS];
    int nitems;
    AsInsn insns[AS_MAX_ITEMS];
    int ninsns;
    AsReloc relocs[AS_MAX_ITEMS * 2];
    int nrelocs;
    long dot_off;         /* current location offset for `.` */
    int dot_sec;
    int cur_item;        /* item index currently being encoded */
    char err[256];
} AsAsm;

/* helpers (as_text.c) */
void sec_ensure_data(AsSection *s);
void sec_append(AsSection *s, const unsigned char *b, size_t n);
void as_fail(AsAsm *a, const char *msg);
void *as_xrealloc(void *p, size_t n);
int as_find_section(AsAsm *a, const char *name, int *created);
int as_current_section(AsAsm *a);
int as_parse(AsAsm *a, const char *text, size_t len);
int as_lookup_sym(AsAsm *a, const char *name); /* create if absent, named */
int as_find_label(AsAsm *a, const char *name, int numeric);
void as_build_label_index(AsAsm *a);
int as_nearest_label(AsAsm *a, const char *name, int cur_item);
int as_find_numref(AsAsm *a, int num, char dir, long cur_off, int cur_sec);

/* expressions (as_expr.c) */
typedef struct {
    int is_reloc;      /* involves an undefined/global symbol */
    int sym;           /* AsSym index when is_reloc */
    int sec;           /* section index when local label in a section */
    long offset;       /* local label offset, or absolute value */
    long imm;          /* absolute part */
    int bad;
    int stamp;         /* pass id when the label offset was set */
    int global_sym;    /* target is a global/weak defined symbol */
    int label_sym;     /* AsSym index for a defined-label target */
} AsExpr;
int as_eval_expr(AsAsm *a, const char *s, AsExpr *e); /* numeric/label/+/- */
int as_eval_expr_end(AsAsm *a, const char *s, AsExpr *e, const char **end);
long as_eval_num(AsAsm *a, const char *s); /* absolute-only, 0 on label/bad */

/* encode globals (defined in as_encode_helpers.c) */
extern int g_sizing, g_prefix, g_enc_sec, g_suppress_rex, g_0f, g_pass, g_numref_defer, g_force_size;

/* encode helpers (as_encode_helpers.c) */
int is_reg_op(const char *op);
int is_mem_op(const char *op);
int is_imm_op(const char *op);
int emit_mem(AsAsm *a, const char *s, int reg, int width, int sec, long off,
             unsigned char *buf, int *used, int pre);
int enc_rm2(AsAsm *a, const char *src, const char *dst, int width, int sec, long off,
            unsigned char *buf, int *used, int src_to_dst, int dst_to_src);
int emit_imm_rm(AsAsm *a, const char *src, const char *dst, int width, int sec, long off,
                unsigned char *buf, int *used, int op8, int op32, int op64, int force64);
int as_emit_reloc_defer(AsAsm *a, int sec, long off, int type, int sec_idx, long addend);
int emit_group(AsAsm *a, const char *dst, int width, int sub, int sec, long off,
               unsigned char *buf, int *used, int op);
int cc_num(const char *cc);

/* encode (as_encode.c) */
int as_emit_families(AsAsm *a, AsInsn *in, const char *base, int defw,
                     int width, int sec, long off, unsigned char *buf, int *used);
int as_size_insn(AsAsm *a, AsInsn *in, int sec, long off, int *sz);
int as_emit_insn(AsAsm *a, AsInsn *in, int sec, long off,
		 unsigned char *buf, int *used);
void as_align_pad(int is_code, long *pos, int align, unsigned char *buf,
		  size_t *blen, size_t *bcap);
int as_encode_all(AsAsm *a);
int as_encode_special(AsAsm *a, AsInsn *in, int sec, long off,
		      unsigned char *buf, int *used, int *handled);
int as_parse_mem(AsAsm *a, const char *s, int *seg, char *base, char *index,
		 int *scale, char *disp, int *is_rip);
int as_reg_num(const char *name, int *width, int *is_reg);
int as_width_of(const char *suf);
int as_suffix_of(const char *mnem, char *base, size_t cap);
long as_eval_expr2(AsAsm *a, const char *s, AsExpr *e); /* with * and / */
void as_put16(unsigned char *b, long v);
void as_put32(unsigned char *b, long v);
void as_put64(unsigned char *b, long long v);
int as_emit_reloc(AsAsm *a, int sec, long off, int type, int sym, long addend);
int as_emit_reloc_sec(AsAsm *a, int sec, long off, int type, int sec_idx, long addend);

/* object writer (as_obj.c) */
int as_write_elf(AsAsm *a, unsigned char **out, size_t *out_len);


#include "blcc/codegen.h"
/* T7b inline-asm face (pre-existing, restored) */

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
	int form;            /* 0 reg, 1 mem, 2 imm, 3 match, 4 bind */
	long shadow;         /* bind shadow rbp offset (-1: global/none) */
	int bind_stable;     /* bind: value lives in the register */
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
void addr_emit(BlccCodegen *g, AsmOp *o, BlccNode *stmt, int is_in);
const char *plus_off(char *buf, size_t cap, long off);
void asm_bad(BlccCodegen *g, BlccNode *at, const char *found,
    const char *msg);
char *asm_fmt(BlccCodegen *g, const char *fmt, ...);
const char *asm_reg_name(BlccCodegen *g, const char *reg, long w,
    const char *mod, BlccNode *at);
long cg_slot_long(BlccCodegen *g, BlccNode *at);


#endif /* BLCC_ASM_INT_H */
