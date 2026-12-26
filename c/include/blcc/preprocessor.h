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

/* ---- the sweep-split shared surface (MC 13792 phase-2 hygiene
 * sweep / card 13840: the PREPROC row's scheduled concern splits,
 * all named in DESIGN-v2 §3; the header-idiom above — shared types
 * live HERE, not in a new header). ---- */

/* Per-file label/forced state (era `st`): preprocessor.c owns the
 * cursor, pp_directives.c drives it (#line rewrites label/forced). */
typedef struct Code {
	const char *label;
	long forced;               /* -1 = unset (era None) */
} Code;

/* pp_directives.c — the directive dispatch (era _directive). */
int pp_directive(Pp *pp, Code *st, const char *base_dir, long ln,
                 PpTokVec *toks, long i0);

/* pp_define.c — THE shared #define/#undef readers: the directive
 * dispatch AND the -D/-U application order (preprocessor.c apply_cli)
 * ride the SAME law (libcpp synthetic-line, MC 12456/12458/12465). */
int pp_do_define(Pp *pp, const char *path, long ln, PpTokVec *toks,
                 long i0, const char *warn_ctx, const char *name_msg);
int pp_do_undef(Pp *pp, const char *path, long ln, PpTokVec *toks,
                long i0, const char *msg, const char *ctx);

/* pp_text.c — byte predicates (era charclasses, byte model): the
 * membership helper + the whitespace set (the era str.strip()/\s ASCII
 * half) + the ident-class members. pp_is_ws/pp_is_id above are the
 * fullmatch faces. */
int pp_in_set(const char *set, int b);
int pp_ident_cont(int b);
int pp_ident_start(int b);
extern const char WS_SET[];

/* pp_text.c — item vec helpers (arena copy-doubling, member-wise;
 * beside pp_iv_push above): extend(dst, src) appends a copy, copy is
 * the member-wise shallow bind (era `dst = src`), trim_ends strips
 * whitespace items both ends (era _strip_empty law). */
void pp_iv_extend(BlccCtx *c, PpItVec *dst, PpItVec *src);
void pp_iv_copy(PpItVec *dst, PpItVec *src);
void pp_iv_trim_ends(PpItVec *a);

/* pp_args.c — the group vec (era list-of-groups) + construction. */
typedef struct PpGrpVec { PpItVec *v; long n, cap; } PpGrpVec;

void pp_grp_new(PpGrpVec *g);
void pp_grp_open(BlccCtx *c, PpGrpVec *g);

/* pp_args.c — parameter laws + argument collection (era pp_args.py:
 * named_start, the _param_usage raw law, the paren matcher with the
 * C-vs-GNU separator law, the checks, the prescan with the empty-arg
 * guard re-run). in_one: membership of t in the punct-set (protect /
 * separator arms). */
long pp_named_start(PpMacro *m);
int pp_param_is_raw(PpMacro *m, const char *name);
int pp_in_one(const char *set, const char *t);
int pp_collect_args(Pp *pp, PpItVec *cur, long open_i, PpMacro *m,
                    PpMoreFn more, void *more_arg, const char *path,
                    long line, PpGrpVec *gs, long *close);
int pp_check_args(Pp *pp, PpGrpVec *gs, PpMacro *m, const char *path,
                  long line);
int pp_prescan_args(Pp *pp, PpGrpVec *gs, PpMacro *m,
                    const char *path, long line, PpMoreFn more,
                    void *more_arg, int protect);

/* pp_macros.c — hidden-name-set (blue paint) laws: membership +
 * union (era frozenset; arena result, *out = length). */
int pp_set_has(const char **v, long n, const char *t);
const char **pp_set_union(BlccCtx *c, const char **a, long na,
                          const char **b, long nb, long *out);

/* pp_subst.c — parameter substitution into the replacement list
 * (stringify-before-paste markers + paste across stringify
 * boundaries; era _substitute). */
int pp_substitute(Pp *pp, PpMacro *m, PpItVec *args, long n_args,
                  const char *path, long line, PpItVec *subst);

/* pp_builtin.c — the builtin use-site hook (era hooks/ package,
 * R18/R19): answers the painted item at cur[i] into `repl`, setting
 * *consumed; _Pragma re-enters pp_expand_items. */
int pp_builtin_hook(Pp *pp, PpMacro *m, PpItVec *cur, long i,
                    const char *path, long line, PpMoreFn more,
                    void *more_arg, PpItVec *repl, long *consumed);

/* pp_expand.c — THE cursor chain (era Expander.expand): prescan →
 * lookup → substitute → paste rescan, splice + head rescan; the
 * hidden set is this frame's paint. */
int pp_expand_items(Pp *pp, PpItVec *in, const char **hidden,
                    long nh, const char *path, long line,
                    PpMoreFn more, void *more_arg, int protect,
                    PpPeekFn peek, void *peek_arg, PpItVec *out);

/* pp_eval.c / pp_eval_num.c — the #if evaluator shared types +
 * faces (walk in pp_eval.c; literal-number + char model in
 * pp_eval_num.c). EV = (bits, u) (the era _V with every rank 64-wide,
 * the disclosed reading); pp_ev_err is the ONE error channel (first
 * error wins). */
typedef struct EV { long v; int u; } EV;

typedef struct EVP {
	BlccCtx *c;
	const char **toks;
	long n, i;
	const char *path;
	long line;
	int rc;
} EVP;

void pp_ev_err(EVP *p, const char *msg, const char *found);
EV pp_ev_zero(void);
EV pp_ev_number(EVP *p, const char *raw);
EV pp_ev_charc(EVP *p, const char *raw);

#endif /* BLCC_PREPROCESSOR_H */
