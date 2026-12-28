#ifndef BLCC_LINKER_H
#define BLCC_LINKER_H

/* Internal static linker (DESIGN-v2 §4.7, §5.3; PLAN-v2 T10).
 * Parses ELF64 relocatable objects, merges sections by flag class
 * (blob first, then argv order), resolves symbols per the §4.7 law
 * and emits a static non-PIE ET_EXEC. Loud failures are rc 3. */
#include "blcc.h"

typedef struct {
	char *name;          /* owned copy, or NULL for unnamed */
	unsigned long long type, flags, addr, offset, size, addralign;
	unsigned int link, info;      /* link/info fields of the section header */
	int is_class;                 /* 0 text, 1 rodata, 2 data, 3 bss */
	unsigned char *data;          /* file bytes (NULL for SHT_NOBITS) */
	unsigned long long placed;    /* final vaddr, set by layout */
	unsigned long long foff;      /* final file offset */
	int present;
} BlccLinkSec;

typedef struct {
	char *name;
	unsigned char info;           /* bind<<4 | type */
	unsigned short shndx;
	unsigned long long value, size;
unsigned long long placed; /* COMMON allocation vaddr */
} BlccLinkSym;

typedef struct {
	int sec;                      /* target section index */
	unsigned long long offset;    /* r_offset */
	int sym;                      /* symbol index */
	int type;
	long long addend;             /* r_addend */
} BlccLinkRel;

typedef struct BlccObj {
	char *path;
	BlccLinkSec *secs;
	int n_secs, cap_secs;
	BlccLinkSym *syms;
	int n_syms, cap_syms;
	BlccLinkRel *rels;                /* all relocs, target sec in .sec */
	int n_rels, cap_rels;
} BlccObj;

BlccObj *blcc_obj_read(BlccCtx *c, const char *path);
int blcc_link(BlccCtx *c, BlccObj *const *objs, int n_objs,
	      BlccObj *blob_obj, const char *out_path);

/* Internal seams between the three link files. */
int blcc_layout(BlccCtx *c, BlccObj *const *objs, int n_objs,
		BlccObj *blob_obj);
int blcc_apply_relocs(BlccCtx *c, BlccObj *const *objs, int n_objs);
int blcc_write_exe(BlccCtx *c, BlccObj *const *objs, int n_objs,
		   const char *out_path);
unsigned long long blcc_sym_addr(BlccObj *o, const BlccLinkSym *s);
unsigned long long blcc_resolve_global(BlccCtx *c, BlccObj *const *objs,
				       int n, BlccObj *o, int sym_idx,
				       int *err);
void blcc_link_err(BlccCtx *c, const char *fmt, const char *arg);

#endif /* BLCC_LINKER_H */
