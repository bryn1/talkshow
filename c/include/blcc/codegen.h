/*
 * c/include/blcc/codegen.h — the codegen surface (DESIGN-v2 §3 CODEGEN-
 * TEXT row; MC 13792 phase 2 / card 13844, T6a). ONE header serves
 * codegen.c (TU driver + prologue emitter), codegen_stmt.c (statement
 * emitters) and the later codegen_tail.c/expr faces (T6b/T7): the
 * shared text-emitter state and the primitives every emitter rides
 * (era codegen_core.py Codegen state, the _e/_label/_slot primitives).
 * The §4.4 face: blcc_compile_tu returns the asm TEXT (arena string),
 * byte-parity law vs the Python oracle on the differential corpus.
 * T6a slice: function prologue + the no-expression statement face;
 * calls/labels/switch/data/expression ranges are census-deferred to
 * T6b/T6c/T7 (line-by-line census: .tmp/T6a-evidence.md).
 */
#ifndef BLCC_CODEGEN_H
#define BLCC_CODEGEN_H

#include "blcc.h"
#include "ast.h"
#include "types.h"

/* One frame-slot binding (era _FnState.locals; the era tuple's type/
 * role slots serve the expression face (T7) and ride the census row). */
typedef struct BlccLoc {
	const char *name;
	long off;
	const BlccTy *ty;            /* era locals tuple [1]: the raw
	                              * declared type (arrays UNDECAYED —
	                              * the _ex_ident leaq-vs-load door) */
	const BlccNode *aty;         /* T6b W20c: the RAW AST type node (the
	                              * converted QUAL drops the qualifier
	                              * keyword; the effect-free walk reads
	                              * volatile off the AST) */
	const char *reg;             /* T11-pre16 (§3.10 register-asm
	                              * bind): phys reg name ("rbx") or 0.
	                              * Stable binds (rbx/r12-r15/rsp/rbp)
	                              * keep the value in the register;
	                              * scratch binds live in the shadow
	                              * slot only. */
	int tyof_lazy;               /* T11-pre88: the bind's declared type
	                              * spelled a bare expression `typeof`
	                              * — the oracle stores the raw TypeOf
	                              * node (C-write skips _convert; _load
	                              * treats it as non-unsigned/signed). */
} BlccLoc;

/* One function-scope `static` local (era fn.statics: name -> (sym, ty,
 * init, raw type)). The name resolves %rip-relative through sym; a
 * live fn.locals entry of the same name wins (the splice law). */
typedef struct BlccStatic {
	const char *name;
	const char *sym;            /* era "{name}.{static_n}" */
	const BlccTy *ty;           /* the sized (array-completed) type */
	const BlccNode *aty;        /* the RAW AST type node */
} BlccStatic;

/* A struct registration (era self.structs entry: tag identity -> the
 * StructDecl node (0 = the forward-decl None) + the converted members
 * for the layout registry). */
typedef struct BlccSD {
	const char *tag;
	BlccNode *node;            /* 0 = registered-only (era None) */
	int is_union;
	BlccTyMember *ms;
	int n;
} BlccSD;

/* One collected function block (era fnblocks entry (name, fd, lines)). */
typedef struct BlccFnBlock {
	const char *name;
	BlccNode *fd;
	char **lines;
	int n, cap;
	char *text;                /* joined text (fixpoint word scan) */
	int keep;
} BlccFnBlock;

/* One data block (era datablocks entry (name, vd, lines), T6c), plus
 * the bucket placement the era compile() walk decided: 0 rodata,
 * 1 data, 2 bss, 3 custom section (sec/flags ride). */
typedef struct BlccDataBlock {
	const char *name;
	BlccNode *vd;
	char **lines;
	int n, cap;
	char *text;
	int keep;
	int bucket;
	const char *sec;           /* bucket 3: the named section */
	const char *flags;         /* bucket 3: "aw" / "a" */
} BlccDataBlock;

/* The loop stack (era self.loops: (end-label, step-label-or-None)). */
typedef struct BlccLoop {
	const char *end;
	const char *step;          /* 0 = no step label (do-while/for) */
} BlccLoop;

/* The emitter state (era Codegen + _FnState, T6a-carved fields). */
typedef struct BlccCloEnt { const char *nm; long v; } BlccCloEnt;
typedef struct BlccCodegen {
	BlccCtx *c;
	const char *path;          /* §8 face (era node.file: "<input>") */
	BlccTyMap tm;              /* struct layouts (era self.structs) */
	int fail;                  /* a §8 diag fired: compile aborts */
	int lbl_quiet;              /* splice label-walk: dup = already minted */
	int label_n;               /* era _label_n (per-TU counter) */
	/* era _discarding/_discarded_parent (W-V COMMIT-V): a one-level
	 * ask from a discard context to the next expression dispatch.
	 * `disc` is consumed at cg_expr dispatch into `disc_parent`; only
	 * the immediate expression node sees `disc_parent`, and a handler
	 * that descends into a value position clears it (dispatcher law). */
	int disc;
	int disc_parent;

	char **out;                /* the TU text (era compile out list) */
	int n_out, cap_out;

	BlccFnBlock *blk;          /* collected blocks (declaration order) */
	int n_blk, cap_blk;
	char **sec_seen;           /* era _sec_seen (flag-at-first-mention) */
	int n_sec, cap_sec;

	BlccSD *sd;                /* struct registry (era self.structs) */
	int n_sd, cap_sd;

	char **wk_decl;            /* weak-declared names (era drain list) */
	int n_wk, cap_wk;
	char **wk_def;             /* defined names (era _wk_defined) */
	int n_wdk, cap_wdk;

	/* T6b: the M6h TU-level minted-label universe (the collision
	 * bump's used set; era _lbl_used) */
	char **lbl_used;
	int n_lu, cap_lu;
	/* era self.sigs: file-scope FuncDecls + block-scope re-decls
	 * (first-mention order; lookups scan) */
	BlccNode **sig_fd;
	const char **sig_name;
	int n_sig, cap_sig;

	/* per-function state (era _FnState `self.fn`) */
	BlccNode *fd;
	char **body;               /* fn.lines while emitting */
	int n_body, cap_body;
	long frame;
	/* era fn.asm_t: callee-saved asm save slot per register,
	 * cached for the whole function (one slot per register,
	 * not one per asm statement). */
	const char *asm_t_reg[6];
	long asm_t_off[6];
	int n_asm_t;
	BlccLoc *loc;
	int n_loc, cap_loc;
	/* T11-pre16 (§3.10 file-scope binds): name -> phys reg.
	 * A REG fact only — never a storage object. */
	const char **gb_name;
	const char **gb_reg;
	BlccNode **gb_ty; /* decl type node (kids[0]) for the type view */
	int n_gb, cap_gb;
	BlccStatic *st;            /* era fn.statics (flat, per function) */
	int n_st, cap_st;
	long static_n;             /* era _static_n (per-TU sym suffix) */
	BlccLoop loops[16];
	int n_loops;
	long temp_top;             /* era fn.temp_top (the T-slot stack) */
	long temp_high;            /* expression temps: 0 on this slice */
	/* T11-pre69 constprop last-write map (era _const_loc): live only
	 * when cg_constloc_init accepts the body; never-track names
	 * (address-taken / volatile / static / asm-bind) ride nt_*. */
	int constloc_on;
	const char **clo_name; long *clo_val; int n_clo, cap_clo;
	const char **clo_nt; int n_nto, cap_nto;
	/* T11-pre69 forward-goto join state (label pre-scan). */
	const char **clo_lbl; int clo_nlbl, clo_caplbl;
	BlccNode **clo_goto; const char **clo_goto_nm; int clo_ngoto, clo_capgoto;
	long *clo_goto_ord; long *clo_lbl_ord;
	int *clo_lbl_bwd; /* per label: a backward goto targets it */
	int *clo_jsnap; /* per label: snapshot count */
	BlccCloEnt **clo_jent;
	int *clo_jent_n, *clo_jent_cap, **clo_jsnap_off;
	/* T11-pre86 backward-edge spans (era _w20d_bw): per label, the
	 * names its [label, goto] regions write; forgotten at the head. */
	const char ***clo_bw;
	int *clo_bw_n, *clo_bw_cap;
	/* era fn_labels + _lbl_depth (the _collect_labels pre-pass map) */
	const char **lm_name;
	const char **lm_asm;
	long *lm_depth;
	int n_lm, cap_lm;
	/* era _fn_lref: NAME -> reference count over the whole function */
	const char **fr_name;
	int *fr_cnt;
	int n_fr;
	/* T6b era _collect_labels bookkeeping: the (scope,name) dup key,
	 * the per-name k (M6h bump carried), the min-depth record */
	BlccNode **ldef_sc;        /* era dups dict keys */
	const char **ldef_nm;
	long *ldef_k;
	const char **ldef_asm;     /* minted .L name per ldef row (group defs) */
	int n_ld;
	BlccNode *se_stack[16];    /* era _se_chain: active statement-expr groups */
	int se_loc[16];            /* era _se_run saved fn.locals: n_loc per group */
	int n_se;
	int se_skip;               /* groups beyond the stack cap (balanced) */
	const char **ldp_name;     /* era _lbl_depth (min per name) */
	long *ldp_depth;
	int n_ldp;
	BlccNode **cl_node;        /* era _case_lbl: marker node -> asm */
	const char **cl_lbl;
	int n_cl;
	BlccNode **mk;             /* _switch_marks: source-order markers */
	int n_mk;
	int fold_refused;          /* the M6o drop-walk verdict scratch */
	const BlccTy *ret_ty;      /* the conv return type (return door) */
	int variadic;
	long fn_named;     /* named params of the current function (§2.7 va_start) */
	long var_save;             /* §2.7 save-area base */
	int var_save_on;           /* era `fn.var_save is not None` */
	const BlccTy *sret;        /* struct-by-value return, or 0 */
	long sret_sz;
	long hidden;               /* hidden-pointer slot (0 = none) */
	const char *epilogue;
	/* T11-pre37: cg_expr_ty memo (node pointer -> type), reset per
	 * function in cg_compile_block (loc/static state is fixed once
	 * the prologue binds, and type queries run only after it). */
	struct BlccCgTyCache { const void *key; void *val; int used; }
	    *ty_cache;
	long ty_cap;
	/* T11-pre37: direct-mapped name->table-entry memo for the
	 * gl/sig/static finders (linear scans over TU-wide tables,
	 * hit per IDENT). nc_gen bumps when any of the tables grows. */
	struct BlccNameCache { const char *name; int kind; long val; int gen; }
	    nc[512];
	int nc_gen;
	/* T11-pre: expression string literals (era _str_order: .LC
	 * labels, .byte stream, dedup by bytes) */
	const char **str_lab;
	const char **str_val;
	long *str_len;
	int n_str, cap_str;

	/* ---- T6c data face (era self.globals / datablocks / anons) ---- */
	const char **gl_name;      /* era globals dict: insertion order */
	BlccNode **gl_node;
	int n_gl, cap_gl;
	struct BlccParser *fp;     /* fold shell: enum scope + the kernel */
	BlccDataBlock *db;         /* datablocks (globals insertion order) */
	BlccNode **st_obj;         /* era static_objs (synthetic VarDecls) */
	int n_sto, cap_sto;
	const char *df_self;       /* era _fold_static: st_obj symbol being emitted */
	long df_grp;               /* era _fold_siblings group: current function */
	long *sto_grp;             /* per-st_obj group id (parallel to st_obj) */
	int cap_sto_grp;
	int n_db, cap_db;
	BlccNode **an_lit;         /* anon statics: era _clit_anons */
	char **an_lab;
	int n_an, cap_an;
	char *anon_text;           /* era _clit_text (fixpoint tail leg) */
	/* T11-pre2 inline-splice state (codegen_inl.c): alpha-rename
	 * table (orig -> fresh binding), recursion guard, and the
	 * n_loc base at splice entry for shadow-aware lookup. */
	const char **inl_from;
	const char **inl_to;
	int inl_n, inl_base;
	int inl_arg; /* 1 while a splice emits a caller arg: arg
	 * expressions resolve in caller scope, never via the
	 * splice rename table (codegen_inl.c param loop). */
	int inl_arg_n; /* inl_n at arg entry: rename entries below
	 * this belong to OUTER splices and stay visible. */
	const char **inl_active;
	int inl_active_n;
	int in_generic; /* 1 while emitting a _Generic arm: the oracle's
	 * _inl_sites never descends Generic assocs, so a call inside an
	 * arm keeps the call+copy posture (no splice). */
	/* T11-pre24 asm imm-map (era _inl_imm): param -> folded caller
	 * arg value, for 'i'-class asm operands inside a splice. */
	const char **inl_imm_name;
	long *inl_imm_val;
	int inl_imm_n;
	/* T11-pre84: the ACTIVE splice's imm-map window [lo, hi) in
	 * the inl_imm arrays; Python's _inl_imm is replaced per splice
	 * and restored on exit, so a nested splice's args see the
	 * enclosing map while its body sees only its own. */
	int inl_imm_lo;
	int inl_imm_hi;
	/* W-R per-site asm-goto label mint (T11-pre3): orig label ->
	 * minted .L name, active only during a spliced body; consulted
	 * first by cg_label_ref (def, asm-goto list and %l[] together). */
	const char **inl_lab_from;
	const char **inl_lab_to;
	int inl_lab_n;
	/* the pending fold error (era DiagError the _const doors CATCH) */
	int d_err;
	BlccNode *d_at;
	const char *d_msg;
	const char *d_found;
} BlccCodegen;

/* ---- the §4.4 face (refined at T6a: the era §8 path is a node field
 * the C mirror keeps as the compile argument) ---- */
char *blcc_compile_tu(BlccCtx *c, const char *path, BlccNode *tu);

/* ---- shared emitter primitives (definitions: c/src/codegen.c) ------ */
/* the arena printf: %s and %ld ONLY (any other spec HALTS LOUD). */
char *cg_fmt(BlccCtx *c, const char *fmt, ...);
void cg_vec_add(BlccCtx *c, char ***vec, int *n, int *cap, const char *s);
/* era _err: the §8 line + the found 'X' tail (found==0: no tail). */
void cg_err(BlccCodegen *g, BlccNode *at, const char *phase,
            const char *found, const char *msg);
/* §4.1 ICE: a shape the shipped era EMITS that this slice has not
 * ported (census-deferred): never a silent skip, never a wrong byte. */
void cg_ice(BlccCodegen *g, const char *what);
/* era _label: ".L<what>_<k>", k = the per-TU counter, pre-increment. */
const char *cg_label(BlccCodegen *g, const char *what);
/* body pushes: cg_e carries the era 4-space indent, cg_line none. */
void cg_e(BlccCodegen *g, const char *s);
void cg_line(BlccCodegen *g, const char *s);
/* era _slot: the frame grows DOWN; returns the negative offset. */
long cg_slot(BlccCodegen *g, const BlccTy *ty, BlccNode *at);
long cg_size(BlccCodegen *g, const BlccTy *ty, BlccNode *at);
const BlccTy *cg_decay(BlccCodegen *g, const BlccTy *ty);
const char *cg_str_label(BlccCodegen *g, const char *val, long len);
int cg_ty_is_fp(const BlccTy *ty);
int cg_struct_has_fp(BlccCodegen *g, const BlccTy *ty);
/* AST type node -> BlccTy (the layout bridge; ICE on unportable). */
const BlccTy *cg_conv_ty(BlccCodegen *g, BlccNode *node);
/* the struct registry (era self.structs): find + the (re)definition law
 * (era _collect file arm and _stmt StructDecl arm; at_file picks the
 * same-node re-emit tolerance). */
BlccSD *cg_sd_find(BlccCodegen *g, const char *tag);
void cg_reg_struct(BlccCodegen *g, BlccNode *sd, int at_file);
/* block-scoped local binding (name -> last push wins; Compound scopes
 * truncate; the frame NEVER rolls back). */
void cg_loc_bind(BlccCodegen *g, const char *name, long off,
                 const BlccTy *ty, const BlccNode *aty);
/* T11-pre16 §3.10: file-scope register-asm binds. Returns reg
 * (phys name) or 0; caller sets *stable. */
const char *cg_global_bind(BlccCodegen *g, const char *name, int *stable);
BlccNode *cg_global_bind_ty(BlccCodegen *g, const char *name);
void cg_global_bind_reg(BlccCodegen *g, BlccNode *d);
/* the T-slot stack + the immediate (era _t/_unt/_imm: temp slots are
 * 8*temp_top(%rsp), the stack grows UP the negative offsets). */
const char *cg_t(BlccCodegen *g);
void cg_unt(BlccCodegen *g, long k);
void cg_imm(BlccCodegen *g, long v);
/* the era attr lookup faces (node attrs: parser T6a wiring). */
const char *cg_attr_section(BlccNode *n);   /* section str or 0 */
const char *cg_attr_str(BlccNode *n, const char *nm); /* attr str arg or 0 */
int cg_attr_has(BlccNode *n, const char *nm);
long cg_attr_aligned(BlccNode *n);          /* aligned(N) value, 0 = none */
int cg_emit_fn_aliases(BlccCodegen *g, char **an_name, char **an_tgt,
    BlccNode **an_node, int n_an, char **defname, int n_def);
/* prologue faces (definitions: c/src/codegen.c; the TU driver's pair,
 * exposed for the driver-side sequence only). */
void cg_emit_prologue(BlccCodegen *g);
void cg_finish_func(BlccCodegen *g, char ***dst, int *dn, int *dcap);

/* ---- the statement face (definitions: c/src/codegen_stmt.c) -------- */
void cg_stmt_seq(BlccCodegen *g, BlccNode **stmts, int n);
void cg_stmt(BlccCodegen *g, BlccNode *n);

#endif /* BLCC_CODEGEN_H */
