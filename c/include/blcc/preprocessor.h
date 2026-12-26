/*
 * c/include/blcc/preprocessor.h — the PREPROC face (DESIGN-v2 §4.3;
 * §3 PREPROC row, M8 T4, MC 13792). §4.3's public struct + blcc_pp_run
 * are pinned there; the §4.3 "deps ride the ONE resolver" law ports the
 * blcc/depfile.py event order. The rest of this header is the row's
 * INTERNAL shared surface: §3 names six .c files and ONE header, and
 * "files not named never exist", so the shared types (stream items,
 * macro table, per-run state) live here rather than in a new header.
 *
 * Item model (§4.3, ported from the blcc/pp_tok.py primitives): a
 * stream item is a token text plus its per-token hidden set — the
 * "blue paint" of expander F-3/MC 12436 (a token produced by an
 * expansion may never answer to the macros named in its paint). The
 * sets are tiny (chain depth); they ride as arena arrays with linear
 * membership, never a second mechanism.
 */
#ifndef BLCC_PREPROCESSOR_H
#define BLCC_PREPROCESSOR_H

#include "blcc.h"

/* ---- §4.3 public face ---- */
typedef struct BlccPpOpts {
	const char **inc;      /* -I dirs, argv order (R17)             */
	long n_inc;
	const char **isystem;  /* -isystem dirs, searched after -I      */
	long n_isystem;
	const char **preincl;  /* -include operands, in order           */
	long n_preincl;
	const char **du_op;    /* -D/-U "D"/"U", argv ORDER (the R17    */
	const char **du_arg;   /* left-to-right assembly law)           */
	long n_du;
	const char *std;       /* NULL -> gnu17 (driver validates, T8)  */
	int nostdinc;          /* recorded (blcc searches no default)   */
	int emit_pragmas;      /* 1 ONLY in -E mode (driver pins)       */
} BlccPpOpts;

typedef struct BlccPpDep { const char *path; int is_system; } BlccPpDep;

/* rc 0 ok / 2 diagnostic (§4.3 pinned; rc law 0/2/3, tier 2 here). */
int blcc_pp_run(BlccCtx *c, const BlccPpOpts *o, const char *path,
                char ***lines_out, int *n_lines,
                BlccPpDep **deps, int *n_deps);

/* Harness dump (§4.3 predefines byte check): the builtins(std) macro
 * table, name-sorted, one row per macro, printed on fd 1 as
 * hex(name) ' ' kind ' ' hex(params|"N") ' ' hex(body-tokens\x01). */
int blcc_pp_dump_defs(BlccCtx *c, const char *std);

/* ---- internal shared surface (the §3 PREPROC row's six .c files) ---- */

typedef struct PpTokVec { const char **v; long n, cap; } PpTokVec;

typedef struct PpItem {
	const char *tok;        /* plain() face — the token text        */
	const char **ex;        /* paint: hidden names (era frozenset)  */
	long nex;
} PpItem;
typedef struct PpItVec { PpItem *v; long n, cap; } PpItVec;

/* Macro kinds: era Macro.kind strings (pp_predefines/pmacro.py) — the
 * hook kinds answer at the USE SITE (R18/R19), never from a body. */
enum {
	PP_STD, PP_LINE, PP_FILE, PP_BASE, PP_COUNTER,
	PP_DATE, PP_TIME, PP_HASATTR, PP_PRAGMA
};

typedef struct PpMacro {
	const char *name;
	const char **body; long n_body;      /* tokenize(body)           */
	const char **params; long n_params;        /* params==NULL: object     */
	const char *var_name;                /* "..." or the named tail  */
	int variadic, kind, builtin;
	struct PpMacro *next;
} PpMacro;

typedef struct PpMacro PpMacro;
typedef struct PpDefs { PpMacro **bucket; long nb; } PpDefs;

typedef struct PpCond { long parent, taken, any; } PpCond;
typedef struct PpCondOpen { const char *label; long line; } PpCondOpen;
typedef struct PpDepVec { BlccPpDep *v; long n, cap; } PpDepVec;

typedef struct Pp Pp;
struct Pp {
	BlccCtx *c;
	const BlccPpOpts *opts;
	PpDefs defs;
	PpTokVec out;            /* SourceLine.text face (§4.1 order)    */
	PpTokVec stack;          /* ACTIVE include abspaths (R20)        */
	PpTokVec dep_keys;       /* .d object keys (depfile.py law)      */
	PpDepVec deps;           /* resolver events (§4.3 deps)          */
	long counter;            /* __COUNTER__ (§4.3 use-site hook)     */
	long budget;             /* era _MAX_EXPANSIONS runaway guard    */
	const char *main_file;
	const char *cur_file;    /* expander warn label (era _cur_file)  */
	long *base_v; long n_base, cap_base;   /* _cond_base per file    */
	PpCond *cond_v; long n_cond, cap_cond; /* era _conds             */
	PpCondOpen *co_v; long n_co, cap_co;   /* era _cond_open         */
	int rc;                  /* sticky 2 (rc law) once a diag fired  */
};

/* continuation callbacks (era more/peek closures, §4.3 expand face):
 * more appends the next ACTIVE code line's tokens to dst (executing
 * directive lines on the way); returns 1 appended, 0 nothing, -1 err. */
typedef int (*PpMoreFn)(void *arg, PpItVec *dst);
typedef const char *(*PpPeekFn)(void *arg);

/* pp_text.c — pass-0/pass-1 mechanics + the -E serializer (the
 * blcc/pp_text.py + pp_tok.py + tokenize.py/escape/decode laws). */
int pp_is_ws(const char *t);
int pp_is_id(const char *t);
void pp_tokenize(BlccCtx *c, const char *text, PpTokVec *out);
typedef struct PpLine { char *text; long origin; } PpLine;
int pp_lines(BlccCtx *c, const char *text, PpLine **out, long *n);
char *pp_emit_join(BlccCtx *c, const char **toks, long n);
const char *pp_spell(BlccCtx *c, const char *path);
int pp_merge_id_runs(Pp *pp, const char **toks, long n,
                     const char *path, long ln, PpTokVec *out);
char *pp_escape_string(BlccCtx *c, const char *s);
char *pp_decode_string(BlccCtx *c, const char *tok);
char *pp_decode_string_raw(BlccCtx *c, const char *tok);
const char *pp_canon_attr(BlccCtx *c, const char *name);
char *pp_text_of(BlccCtx *c, const char **v, long i, long n);
char *pp_sp_of(BlccCtx *c, const char **v, long i, long n);
const char *pp_scat(BlccCtx *c, const char *a, const char *b);
char *pp_ltoa(BlccCtx *c, long v);
long pp_skip_ws(const char **v, long n, long i);
void pp_tv_push(BlccCtx *c, PpTokVec *a, const char *s);
void pp_tv_take(BlccCtx *c, PpTokVec *a, const char **v, long n);
void pp_iv_push(BlccCtx *c, PpItVec *a, const char *tok,
                const char **ex, long nex);

/* pp_expand.c — the macro table + the expansion engine. */
void pp_defs_init(BlccCtx *c, PpDefs *d);
PpMacro *pp_def_get(PpDefs *d, const char *name);
void pp_def_put(BlccCtx *c, PpDefs *d, PpMacro *m);
PpMacro *pp_def_del(BlccCtx *c, PpDefs *d, const char *name);
PpMacro *pp_macro_new(BlccCtx *c, const char *name,
                      const char **body, long n_body,
                      const char **params, long n_params,
                      int variadic, const char *var_name,
                      int kind, int builtin);
int pp_expand(Pp *pp, PpTokVec *src, long src0, const char *path,
              long line, PpMoreFn more, void *more_arg, PpPeekFn peek,
              void *peek_arg, int protect, PpTokVec *out);

/* pp_eval.c — the #if constant-expression evaluator (era pp_eval.py). */
int pp_eval_tokens(BlccCtx *c, const char **toks, long n,
                   const char *path, long line, long *out);

/* pp_predefines.c — the builtins(std) assembly from the GENERATED
 * table (c/data/predefines.inc, scripts/gen_predefines_table.py — the
 * ONE macro table), the __has_attribute capture and the use-site hook
 * clocks (era time.localtime: no clock on either build — the dev-host
 * definition lives in test_main.c, the selfhost one in the T12 shim). */
void pp_builtins(Pp *pp, const char *std);
int pp_has_attribute(const char *name);
extern const char *pp_now_date(void);
extern const char *pp_now_time(void);

/* io (sh_open/sh_read/sh_lseek/sh_close, §4.1): pp_read_file returns
 * arena bytes (NUL after), sets *len and *found; a directory, a device
 * read failure or an open failure is NOT found (era isfile gate:
 * O_DIRECTORY probe — devices slip through as files, a disclosed
 * non-port: no corpus input includes one). */
const char *pp_read_file(BlccCtx *c, const char *path, long *len_out,
                         int *found);

/* pp_include.c — THE include-search law (blcc/pp_include.py). */
int pp_include_line(Pp *pp, const char *label, long ln,
                    PpTokVec *toks, long i0, const char *base_dir);
int pp_include(Pp *pp, const char *label, long ln, const char *operand,
               const char *base_dir, int preinclude);

/* preprocessor.c — the per-file state machine + §8 channels. */
void pp_warn(Pp *pp, const char *path, long ln, const char *msg);
/* msg is the ASSEMBLED diagnostic text (no libc varargs in the C
 * engine — blcc_diag owns the fmt renderer, callers pp_scat). */
int pp_err(Pp *pp, const char *path, long ln, const char *found,
           const char *msg);
int pp_process_file(Pp *pp, const char *path, const char *content,
                    const char *base_dir);
long pp_cond_base(Pp *pp);
int pp_eval_directive(Pp *pp, const char *path, long ln,
                      PpTokVec *toks, long i0, long *taken_out);

#endif /* BLCC_PREPROCESSOR_H */
