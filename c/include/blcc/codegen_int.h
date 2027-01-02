/*
 * c/include/blcc/codegen_int.h — the INTERNAL faces shared across the
 * T6a codegen files (card 13844). codegen.h carries the public face;
 * these are the emitted-text scanners the TU face and the prologue
 * emitter share (the split's seams). Arena-owned, single-threaded.
 */
#ifndef BLCC_CODEGEN_INT_H
#define BLCC_CODEGEN_INT_H

#include "blcc/codegen.h"

/* The internal ICE trip (era assert posture): §8 asm-phase line,
 * then the harness sh_exit(2) (the TEST face may return; the product
 * face never does). */
void cg_panic(const char *what);

/* The frame highwater over EMITTED bytes (era _emitted_rbp_highwater):
 * max magnitude of the -N(%rbp) displacements the body emitted. */
long rbp_highwater(char **lines, int n);

/* Whole-word membership (era's \\b law: `_` is a word character, so a
 * minted .Lep_<fn>_1 stem never answers for <fn>). */
int word_in(const char *text, const char *name);

/* Section FIRST-mention memory (flags at first, plain after). */
int sec_seen_p(BlccCodegen *g, const char *s);

/* The weak-decl drain's ref law: a name survives the drain only with a
 * boundary OUTSIDE the quote regions (strip_quotes feeds this). */
int weak_ref_in(const char *text, const char *name);
char *strip_quotes(BlccCodegen *g, char **lines, int n);

/* Section FIRST-mention memory (flags at first, plain after). */
int sec_seen_p(BlccCodegen *g, const char *s);

/* The weak-decl drain: appends `.weak name` lines for extern weak
 * decls with no definition and a live-text reference. */
void cg_weak_drain(BlccCodegen *g, char **defname, int n_def);

/* The io_delay flag upgrade over g->blk (survivors in declaration
 * order; mutates each survivor's first line in place). */
/* T6c: the FLAGGED-name set (era _asm_done) is handed out so the
 * custom-section data blocks consult the SAME first-mention memory. */
void cg_flag_upgrade(BlccCodegen *g, char ***pdone, int *pnd, int *pdc);

/* Join a line vector with '\n' (trail adds the era trailing newline). */
char *join_lines(BlccCodegen *g, char **lines, int n, int trail);

/* ---- T6b faces (codegen_tail.c / codegen_call.c / codegen_case.c) -- */

/* era what.py: the §8 found-field naming (restricted shape set). */
const char *cg_what(BlccNode *n);
/* era sigs table: registration is declaration order, LAST wins. */
void cg_sig_add(BlccCodegen *g, BlccNode *fd);
BlccNode *cg_sig_get(BlccCodegen *g, const char *name);
/* era label_ref_counts + _collect_labels + _label_ref. */
void cg_fn_refs(BlccCodegen *g);
void cg_collect_labels(BlccCodegen *g);
void cg_walk_labels(BlccCodegen *g, BlccNode *body, long base_depth);
const char *cg_label_ref(BlccCodegen *g, BlccNode *at, const char *name);
void cg_se_enter(BlccCodegen *g, BlccNode *n);
void cg_se_leave(BlccCodegen *g);
/* the M6o fold law (types/_fold_unsafe.py + codegen/fold_ok.py). */
int cg_asm_const(BlccNode *n, long *k);
int cg_asm_const_fold(BlccCodegen *g, BlccNode *n, long *k);
BlccNode *cg_fold_find_body(BlccCodegen *g, const char *name);
int cg_fold_pure(BlccCodegen *g, BlccNode *n);
/* T11-pre69 constprop last-write map (codegen_constloc.c). */
void cg_constloc_init(BlccCodegen *g, BlccNode *fd);
int cg_constloc_lookup(BlccCodegen *g, const char *name, long *k);
void cg_constloc_forget_written(BlccCodegen *g, BlccNode *n);
void cg_constloc_before(BlccCodegen *g, BlccNode *n);
void cg_constloc_after(BlccCodegen *g, BlccNode *n);
void cg_constloc_record(BlccCodegen *g, BlccNode *n);
void cg_constloc_on_goto(BlccCodegen *g, BlccNode *n);
void cg_constloc_on_label(BlccCodegen *g, BlccNode *n);
void cg_constloc_seed(BlccCodegen *g, const char *name, long val, BlccNode *at);
/* T11-pre86 re-entry law: the goto/label survey (codegen_constloc_goto.c)
 * fills the label/goto tables and the backward-edge spans; the two shared
 * helpers keep ONE write law and ONE forget law. */
int cg_constloc_survey(BlccCodegen *g, BlccNode *body);
const char *cg_constloc_write_name(BlccNode *n);
void cg_constloc_forget_name(BlccCodegen *g, const char *name);
int cg_fold_bare(BlccNode *n);
int cg_fold_unsafe(BlccCodegen *g, BlccNode *drop);
int cg_fold_ok(BlccCodegen *g, BlccNode *keep, BlccNode *drop);
/* the runtime-control arms + the Return door (codegen_core). */
void cg_if(BlccCodegen *g, BlccNode *n);
void cg_while(BlccCodegen *g, BlccNode *n);
void cg_do(BlccCodegen *g, BlccNode *n);
void cg_for(BlccCodegen *g, BlccNode *n);
void cg_return(BlccCodegen *g, BlccNode *n);
/* the value face + staged call (expr_emitter subset). */
const BlccLoc *cg_loc_find(BlccCodegen *g, const char *name);
/* era fn.statics: find (flat per function; callers check locals first)
 * + bind (a re-decl OVERWRITES the previous row, era dict law). */
const BlccStatic *cg_static_find(BlccCodegen *g, const char *name);
void cg_static_bind(BlccCodegen *g, const char *name, const char *sym,
                    const BlccTy *ty, const BlccNode *aty);
const BlccTy *cg_scalar_ty(BlccCodegen *g, BlccNode *n, int *known);
void cg_load(BlccCodegen *g, const BlccTy *ty, const char *mem,
             BlccNode *at);
/* T11-pre88: signed load (the oracle _load on a raw TypeOf node). */
void cg_load_lazy(BlccCodegen *g, const BlccTy *ty, const char *mem,
                  BlccNode *at);
void cg_conv(BlccCodegen *g, const BlccTy *to, BlccNode *at);
void cg_fp_guard(BlccCodegen *g, const BlccTy *src, const BlccTy *tgt,
                 BlccNode *at, const char *found);
void cg_val(BlccCodegen *g, BlccNode *n);
/* T7a expression emitter (expr_codegen.c + expr_emit_tail.c). */
const BlccTy *cg_expr_ty(BlccCodegen *g, BlccNode *n);
int cg_nc_get(BlccCodegen *g, const char *name, int kind, long *out);
void cg_nc_put(BlccCodegen *g, const char *name, int kind, long val);
void cg_expr(BlccCodegen *g, BlccNode *n);
void cg_expr_tail(BlccCodegen *g, BlccNode *n);
int cg_bf_read(BlccCodegen *g, BlccNode *n);
int cg_bf_probe(BlccCodegen *g, BlccNode *n);
void cg_bf_assign(BlccCodegen *g, BlccNode *n);
void cg_bf_assignop(BlccCodegen *g, BlccNode *n);
void cg_bf_incdec(BlccCodegen *g, BlccNode *n);
void cg_ex_addr(BlccCodegen *g, BlccNode *n);
void cg_overflow(BlccCodegen *g, BlccNode *n);
BlccNode *cg_generic_select(BlccCodegen *g, BlccNode *n);
const BlccTy *cg_generic_ty(BlccCodegen *g, BlccNode *n);
void cg_generic(BlccCodegen *g, BlccNode *n);
void cg_expr_store(BlccCodegen *g, const BlccTy *ty, const char *mem,
    const char *src, BlccNode *at);
const BlccTy *common_ty(BlccCodegen *g, BlccNode *n);
void cg_i128_binary(BlccCodegen *g, BlccNode *n, int signed_);
const BlccTy *cg_sd_member(BlccCodegen *g, BlccSD *sd, const char *name);
void cg_se_collect(BlccCodegen *g, BlccNode *s);
const BlccTy *cg_stmtexpr_ty(BlccCodegen *g, BlccNode *n);
const BlccTy *cg_member_ty(BlccCodegen *g, BlccNode *n);
void cg_init_local_at(BlccCodegen *g, const BlccTy *ty, long off,
    BlccNode *init, BlccNode *at);
void cg_copy_block(BlccCodegen *g, long sz);
void cg_zero_local(BlccCodegen *g, long off, long nbytes);
int cg_i128_signed(BlccCodegen *g, const BlccTy *lt, const BlccTy *rt);
int cg_i128_cast(BlccCodegen *g, BlccNode *n, const BlccTy *ty);
long cg_i128_value(BlccCodegen *g, BlccNode *e);
void ex_binary(BlccCodegen *g, BlccNode *n);
void ex_cond(BlccCodegen *g, BlccNode *n);
void cg_expr_ptr_add(BlccCodegen *g, BlccNode *n, const char *op,
    const BlccTy *elem_ty);
void cg_addr(BlccCodegen *g, BlccNode *n);
void cg_truth(BlccCodegen *g, BlccNode *cond);
void cg_call(BlccCodegen *g, BlccNode *call);
/* T11-pre2: the inline-splice pass (codegen_inl.c): 1 = spliced. */
int cg_inl_splice(BlccCodegen *g, BlccNode *call, BlccNode *fd);
int cg_inl_splicable(BlccCodegen *g, BlccNode *fd);
int cg_inl_unsplicable_types_only(BlccCodegen *g, BlccNode *fd);
int active_in_splice(BlccCodegen *g, BlccNode *fd);
/* the W20c D-A2 discard door (codegen_w20c.c; era codegen_core 2307-
 * 2368): 1 = this statement-tail call touches nothing — emit NOTHING. */
int cg_w20c_discard(BlccCodegen *g, BlccNode *call);
/* the switch family (codegen_core 3175-3489). */
void cg_stmt_switch(BlccCodegen *g, BlccNode *sw);
const char *cg_case_lbl(BlccCodegen *g, BlccNode *marker);

/* ---- T6c data face (data.c / data_const.c / data_bytes.c; era
 * data.py). The byte stream: kind 0 ('b', v=byte), 1 ('q', lab),
 * 2 ('z', v=count). DfVal: int or ("lab", lab) + the lab-side type
 * (the address-arithmetic scale rail). --------------------------------- */
typedef struct DfVal {
	int is_lab;
	long v;
	const char *lab;
	const BlccTy *ty;
} DfVal;

typedef struct BlccByte {
	int kind;
	long v;
	const char *lab;
} BlccByte;

typedef struct BlccBVec {
	BlccByte *e;
	int n, cap;
} BlccBVec;

/* the array fill plan (data_fill.c feeds data_bytes.c; era _fill_plan) */
typedef struct PlanItem {
	long off;
	const BlccTy *ety;
	BlccNode *node;
} PlanItem;

typedef struct Plan {
	BlccBVec v;                 /* kinds: 2 zero(count), 3 init(idx) */
	PlanItem *it; int n_it, cap_it;
} Plan;

int df_gl_find(BlccCodegen *g, const char *name);
void df_gl_reg(BlccCodegen *g, BlccNode *d);
void df_blocks_emit(BlccCodegen *g);
char *df_anon_text(BlccCodegen *g);
const char *df_anon(BlccCodegen *g, BlccNode *lit);
const BlccTy *df_untype(const BlccTy *ty);
int df_const(BlccCodegen *g, BlccNode *n, DfVal *out);
/* era FloatLit bits: decimal spelling -> IEEE-754 bits for the
 * FLOAT_LIT node (fsize 4/8 from the suffix law). Returns 1 on
 * success (bits may legitimately be 0 for a 0.0 literal). */
int df_float_bits(BlccCodegen *g, BlccNode *n, unsigned long long *bits,
    int *fsize);
/* era §1 row 14 float/double storage: IEEE bytes iff the literal
 * width matches the storage type; else the §1 LOUD. */
void df_float_emit(BlccCodegen *g, const BlccTy *ty, BlccNode *init,
    long sz, BlccBVec *out);
int df_fold_ice(BlccCodegen *g, BlccNode *n, long *out);
int df_root(BlccCodegen *g, const char *name, const char **sym, BlccNode **node);
int df_member_off(BlccCodegen *g, const BlccTy *sty, const char *name, long *off, const BlccTy **ty);
int df_fold_addr(BlccCodegen *g, BlccNode *n, const char **lab, long *off, const BlccTy **ty);
int df_scale(BlccCodegen *g, const BlccTy *ty, long *out);
int lab_sym_eq(const char *a, const char *b);
long lab_off_of(const char *s);
void df_bytes(BlccCodegen *g, const BlccTy *ty, BlccNode *init,
              BlccNode *at, BlccBVec *out);
int whole_elem(const BlccTy *inner, BlccNode *it);
long leaf_cap(const BlccTy *ty);
long df_fill_plan(BlccCodegen *g, const BlccTy *aty,
    BlccNode **items, int n_items, Plan *plan);
void df_bvec_push(BlccCodegen *g, BlccBVec *v, int kind, long val,
                  const char *lab);
long df_bytelen(BlccBVec *v);
void df_err_set(BlccCodegen *g, BlccNode *at, const char *msg,
                const char *found);
void df_err_clear(BlccCodegen *g);
int df_err_flush(BlccCodegen *g);
/* bitfield initializer (data_bf.c; era data.py _bf_*) */
typedef struct { long uoff; int bit; int width; long ub; long long v; } DfBfSup;
int df_bf_collect(BlccCodegen *g, BlccNode *init, const BlccTyBit *bd,
                  DfBfSup *s);
void df_bf_merge(BlccCodegen *g, long total, BlccBVec *out,
                 const DfBfSup *sup, int n_sup, BlccNode *init);

#endif /* BLCC_CODEGEN_INT_H */
