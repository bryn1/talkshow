# blcc Python→C Rewrite — DESIGN v2 (cycle 2, MC 13792 / T2b, record card 13811)

REVISED-C3 (2026-12-25, bounded seams-FIX propagation round; MC 13792 / T2b c3, record card
13811; gate card 13812). The seams-DA (DA-verdict-v2.md) returned FIX with a bounded
propagation list; S1–S3 routed here, plus the DESIGN half of S4 (S5–S6 are PLAN-side and
this round does NOT touch PLAN-v2.md — the plan fixer runs beside this round). Pinned this
round: §3 names `scripts/harvest_c_objs.py` (S1), carries the lettered waves T5a–e/T6a–c/
T7a–c/T12a–c and the five split files they create (S2), adds the `docs/C-SUBSET.md` row;
§4.9 carries the checkable C-subset table (S3, delta #2); `tests/test_c_rewrite_linker.py`
is the ONE T10 test name throughout (S4, lead's single-name decision — zero mentions of the
old name remain); §12 is the finding→section map, §13 records the seams-DA's fix-at-touch
ledger (the design-side rows name their sections). Base re-verified this round: HEAD
d66fbcd80c379282baede9e4d1966fb6def734f9, `status --porcelain` empty (end-of-round check).

REVISED-C2 (2026-12-25, fix round on the DA-design.md FIX verdict; MC 13792 / T2b FIX, record
card 13811; DA gate card 13812). This round pins F1–F4 and the named P2 rows; §11 is the
finding→section map. New measurements landed with this revision, all scratch under
`cycle2/.tmp/c2fix/` (era as/ld 2.38 on this host — ruling-legal instruments): the `.align`
fill ladder (padk1..padk16), an attribution-bearing golden object driven through the kept
oracle copy (`toy_init.c` → `toy_init.o`), and planted link-law cases (`c1`–`c4`, `m_exe`).
Base re-verified this round: HEAD d66fbcd, `status --porcelain` empty (end-of-round check).

VERSION: v2. Extends (does not restate) PLAN-v2 (/home/claudecode/Blaha/.tmp/m8-plan/cycle2/PLAN-v2.md,
VERIFIED base d66fbcd80c379282baede9e4d1966fb6def734f9, status empty — re-verified this session).
v1's external-tool contract stays superseded (owner ruling 2026-12-25: "No external tools at all"
on the FINAL SELF-HOST PATH).

LINES reason (file hygiene, owner 2026-09-23): one design document for one architecture; splitting
module boundaries from the interface contract would let the two drift — the exact failure the
versioned-truth law forbids. C3 growth (§4.9 subset table, §12 map, §13 ledger): the subset law binds
every module row, the map names the sections it pins, and the ledger is the recording vehicle the
seams-DA named for THIS document — each new section lives beside the sections it governs, same
one-document mechanism.

## 0. OPENING — placement plan (workspace-convention v4, home-canonical)

- Planning artifacts are dispatch-pinned where they are: `/home/claudecode/Blaha/.tmp/m8-plan/cycle2/`
  (scratch plane, correct for a planning cycle; this file + `.tmp/` scratch only).
- Product code lands **inside the repo tree** at `c/` — every path verbatim from PLAN-v2 T1–T12.
  No sibling naming scheme is invented; the ladder doctrine (docs/CODELAYOUT.md, owner 2026-12-16)
  governs file cohesion inside `c/` exactly as inside `blcc/`.
- `docs/ARCHITECTURE.md` **already exists** (§1–§11, §10 currently names `/usr/bin/as` + `/usr/bin/ld`
  as runtime deps). It is EXTENDED at T11, never recreated: §2 gains the `--link-static` mode, §10's
  as/ld dep line is retired (grep-to-zero for the retired claim, fleet law), §6 gains the BC-4/BC-5
  pointer. `docs/CODELAYOUT.md` stays as-is (the ladder law is unchanged).
- This design ADDS files PLAN-v2 did not name (flagged DELTA in the breakdown): `c/selfhost/shim.{c,h}`,
  `c/selfhost/files.lst`, one new driver mode, and the T7 `c/data/builtins_table.inc`. Each is forced
  by a real gap closed in §1/§7 below; none adds a second mechanism for an existing concern.

## 1. Ratify / refute — the owner-pending defaults (plan OQ rows)

1. **Seven-pin builtin table UNMOVED: RATIFY** (evidence corrected at F6; decision UNCHANGED).
   The v2 evidence row mis-attributed a trap: it claimed self-host object/exe writes could go via
   the blob's `_sys_open` (mode 000 → exec fails). They cannot — every file write on the self-host
   build path crosses `sh_open` (§4.8: syscall 2, **real mode**); the blob's `_sys_open`
   (runtime.py, `xorl %edx,%edx` — mode 0 measured in `oracle/g/hello_link.s`) is TARGET-program
   furniture, and nothing on the build path creates files through it. The ratification never
   needed that leg: the table stays UNMOVED because extending it moves a sealed leg
   (`test_builtin_symbol_table_matches_seven_pin`) for zero gain — open-with-mode rides the shim
   (§4.8) either way. Right conclusion, corrected evidence (DA F6).
2. **BC-2 golden corpus in-repo compressed under `tests/fixtures/m8_asm_golden/`: RATIFY.** Once the
   Python oracle retires at T11 cutover, the corpus IS the assembler's only sealed face; a sealed
   face that lives outside the repo can be destroyed by any wave. Size 1–3 MB compressed is cheap.
3. **Build orchestration = one shell line + explicit argv file list: RATIFY.** A shell is process
   launch, not a compiler tool. No `--build-self` mode, no readdir in blcc (the internal linker
   reader also never scans dirs; every input arrives by name in argv). `c/selfhost/files.lst` is
   the explicit manifest the two recipes read.
4. **BC-5 ELF personality: RATIFY, now measured.** This session I linked the base oracle's output
   with the era `ld` (scratch copy in the cycle `.tmp/`, repo untouched) — the frozen personality
   below (§5.3) is the measured face: ET_EXEC non-PIE, entry `_start` at `0x401000`, static, no
   dynamic section, no PT_GNU_STACK. Moving it after T12 re-opens BC-4 (plan's warning stands).
5. **Era-reproduction scope (OQ-2): RATIFY the plan's reading.** VM350 instruments (binutils 2.38,
   gcc 11.4) keep running golden harvests and differential oracles; the ruling binds the FINAL
   SELF-HOST PATH only. The no-external-tools proof is the PATH-stub leg (§7), never the dev bench.
6. **OPEN-CONFIRM (F1 scoping — owner / seams-DA veto right).** The C `blcc-cc` is
   ERA/KBUILD-HARNESS FURNITURE: it runs on VM350 under owner ruling (2) ("era reproduction
   instruments + VM350 harness keep binutils/gcc"), its C port KEEPS the wrapper's two gcc
   delegation execs as-is (probe guard `cc_wrapper.py:138`; L4 delegate classes asm/sprod/host/
   isa:* at `:165` — both VERIFIED in base this round), and it is **EXCLUDED from the T12
   no-external-tools proof**, whose scope is blcc-proper only (compile + assemble + link +
   self-rebuild, §7). The alternatives DA named — adding `sh_fork/sh_execve` to §4.8, or a LOUD
   rc-2 delegation replacement — were REJECTED: both re-pin a sealed ledger/ISA face for a surface
   the ruling already carves out of scope. Consequences pinned at §4.5 (interface), §6.2 (cutover
   flip), §8 (reuse ledger). If the owner rules that `blcc-cc` too must be external-tool-free,
   that is a NEW ruling and T12 grows an exec mechanism + ledger re-pin — this row carries the veto.

## 2. Architecture at one glance — the pipeline and every crossing datum

```
 main.c → driver.c ── argv (argv.c)
   ├─ -E:  preprocessor.c(+pp_*.c) → text lines → stdout/-o      [datum: pp text]
   ├─ -c:  lexer.c → tokens → parser.c/expr_parser.c → AST
   │        → types.c/type_layout.c → codegen.c/data.c/expr_codegen.c
   │        → asm text (string, arena-owned)                      [datum: AT&T asm text]
   │        → asm/{as_text,as_expr,as_encode}.c → sections/syms/relocs
   │        → asm/as_obj.c → ELF64 relocatable object → -o        [datum: ELF .o bytes]
   ├─ link:  RUNTIME_ASM (runtime.c, generated) + asm text
   │        → assemble → blcc_link(objs + blob) → ET_EXEC         [datum: ELF .o → ELF exe]
   └─ -Wp,-MMD: depfile.c → .d text                               [datum: depfile text]
 cc_wrapper.c → argv split + delegation ledger + gcc delegation   [datum: ledger lines]
   (VM350 kbuild FURNITURE under ruling (2)/§1.6 — outside the FINAL path and the §7 proof)
```
Data named at every boundary: **asm text** (codegen→assembler, `--emit-asm`, BC-2 rows),
**ELF relocatable objects** (assembler→linker; BC-1 object shas are its seal), **the runtime blob**
(RUNTIME_ASM text → assembled once → `blob_obj` into the linker), **sealed manifests** (BC-1 json,
BC-2 corpus: cross the Python/C divide only inside pytest harnesses, never at runtime).

## 3. MODULE TASK BREAKDOWN

| Module | Path(s) | Task | depends_on | CAPABILITY needs |
|---|---|---|---|---|
| PY-HYGIENE | `blcc/lexer.py` (split), `blcc/pp_predefines_data.py` (regenerated), `scripts/gen_predefines_table.py`, `tests/test_m8_hygiene_rows.py` | T0 | — (first, parallel-safe) | [type:code] Python |
| C-SKELETON | `c/Makefile`, `c/src/main.c`, `c/src/{test_main,test_foundation,test_lexer,test_pp,test_types,test_ser,test_expr,test_decl,test_stmt,test_fold,test_codegen}.c`, `c/include/blcc/harness_int.h`, `scripts/harvest_asm_golden.py`, `tests/fixtures/m8_asm_golden/`, `tests/test_c_rewrite_baseline.py`, `.gitignore` | T1 (HY3 sweep: the scheduled harness mode-face split landed, card 13843) | T0 (same generator) | [type:code], [type:test] |
| FOUNDATION | `c/include/blcc/{blcc,arena,diagnostic,source,argv}.h`, `c/src/{context,arena,diagnostic,source,argv}.c` | T2 | T1 | [type:code] |
| LEXER-AST | `c/include/blcc/{token,ast}.h`, `c/src/{lexer,lex_tables,lex_number,lex_literal,ast}.c` | T3 (HY1 sweep: the scheduled table/scan split landed, card 13840) | T2 | [type:code], [type:test] |
| PREPROC | `c/include/blcc/preprocessor.h`, `c/src/{preprocessor,pp_directives,pp_define,pp_dump,pp_text,pp_tok,pp_emit,pp_include,pp_expand,pp_macros,pp_args,pp_subst,pp_builtin,pp_eval,pp_eval_num,pp_predefines}.c`, `c/data/predefines.inc` | T4 (HY1 sweep: the scheduled concern splits landed, card 13840) | T2 | [type:code], [type:test] |
| PARSER-SEMA | `c/include/blcc/{parser,parser_int,types}.h`, `c/src/{parser,parser_msg,parser_tag,parser_fn,parser_layout,parser_decl,parser_decl_tok,parser_decl_spec,parser_decl_attr,parser_decl_cast,parser_decl_type,parser_decl_tag,parser_decl_member,parser_decl_declarator,parser_decl_param,parser_decl_init,parser_decl_slots,parser_decl_norm,parser_decl_complete,parser_decl_typedef,parser_decl_wire,parser_stmt,parser_stmt_util,parser_stmt_type,parser_stmt_width,parser_stmt_body,parser_stmt_tu,parser_stmt_switch,parser_stmt_control,parser_stmt_dispatch,expr_parser,expr_what,expr_lvalue,expr_callable,expr_unary,expr_postfix,expr_builtin,expr_generic,expr_ts,expr_arith_light,expr_type_light,parse_fold,parse_fold_num,parse_fold_compat,parse_fold_off1,parse_fold_off2,parse_fold_text,parse_fold_ops,types,type_layout,type_map}.c` | T5 (WAVE T5a–T5e; HY2 sweep: the scheduled concern splits landed and fv_wrap was retired — blcc_wrapw is the ONE wrap law, card 13841; HY3 sweep: the scheduled type_layout registry+cycle-guard split landed into type_map.c, card 13843) | T3, T4 | [type:code], [type:test] |
| CODEGEN-TEXT | `c/include/blcc/{codegen.h,codegen_int.h}`, `c/src/{codegen,codegen_ty,codegen_scan,codegen_prologue,codegen_tu,codegen_stmt}.c` (T6a landed: prologue + statement face); **T6b LANDED** the remainder as SIX era-seam files: `codegen_tail.c` (label prepass + control-flow arms), `codegen_call.c` (the `_stage_call` staging law), `codegen_value.c` (the restricted value/load/conv faces), `codegen_case.c` (the switch machinery, both dispatch legs), `codegen_fold.c` (the M6o condition-fold), `codegen_w20c.c` (the D-A2 discard door); `codegen_w20c.c` (the D-A2 discard door); **T6c LANDED** the data emission as FOUR files: `data.c` (globals table + registration law, `_emit_global` bucket placement, stream writer, anon-static door, prefix/section splice law), `data_const.c` (the `fold_const` mirror: constant/arm-table + the Select/Index address-fold), `data_bytes.c` (the `_bytes_of` byte-stream switch: scalars, arrays, structs, unions, FAM tail, string-door), `data_fill.c` (the era `_fill_plan` brace-elision stream + zero-run law); asm-text differential green over the 60-row data corpus | T6 (WAVE T6a–T6c **LANDED** — asm-text differential green) | T5 | [type:code], [type:test] |
| EXPRASM-RUNTIME | `c/src/{expr_codegen,expr_emit_tail,asm_subst,asm_gen,runtime}.c`, `c/data/runtime_asm.inc`, `c/data/builtins_table.inc` (DELTA), `scripts/gen_c_runtime.py` | T7 (WAVE T7a–T7c) | T6 | [type:code], [type:test] |
| DRIVER | `c/include/blcc/{driver,depfile}.h`, `c/src/{driver,depfile,cc_wrapper}.c`, `c/bin/blcc`, `c/bin/blcc-cc` | T8 | T2, T5 (interfaces; ∥ T6/T7) | [type:code], [type:test] |
| ASSEMBLER | `c/include/blcc/asm.h`, `c/src/asm/{as_text,as_expr,as_encode,as_obj}.c`, `c/data/opcode_table.inc`, `scripts/gen_opcode_table.py` | T9 | T1 (BC-2), T2 | [type:code], [type:research] (census→table) |
| LINKER | `c/include/blcc/linker.h`, `c/src/linker/{link_input,link_layout,link_reloc}.c`, `docs/ELF-LAYOUT.md`, `tests/test_c_rewrite_linker.py` (named by F2.2; ONE name per the lead's seams ruling C3/S4 — the planted symbol-law RED tests live here) | T10 | T9 | [type:code], [type:test] |
| CUTOVER | `bin/blcc`, `bin/blcc-cc`, `c/src/driver.c` (G3 deletion), `scripts/harvest_c_objs.py` (the C-path BC-1 harvest instrument — interface at §6 row 4), `tests/test_c_rewrite_parity.py`, `LEDGER.md`, `README.md`, `docs/ARCHITECTURE.md` | T11 | T8, T9, T10 | [type:code], [type:test] |
| SELFHOST | `c/selfhost/{shim.h,shim.c,files.lst}` (DELTA: shim+lst), `c/scripts/seed.sh`, `c/scripts/selfhost.sh`, `docs/SELFHOST.md`, `tests/test_c_rewrite_selfhost.py` | T12 (WAVE T12a–T12c) | T11 | [type:code], [type:test], [type:infra] (noa run legs) |
| C-SUBSET-DOC | `docs/C-SUBSET.md` | T12a (repo commit; the CONTENT is §4.9, authored now and binding from T2) | T2 (from the first `c/` source onward; §4.9 is the interim authority until this commit lands) | [type:code] |

Every PLAN-v2 task T0–T12 maps to ≥1 row; every row traces to exactly one task. Files not named
here never exist; a wave that needs one is a plan amendment, not a local decision.

Delta #3 honoured (seams S2): the top-level ids T0–T12 stay the table keys (PLAN F3); the LETTERED
subtasks are the executable units — T5a–T5e, T6a–T6c, T7a–T7c, T12a–T12c, each RED-first with its own
Step-5 commit (the PLAN T5/T6/T7/T12 sections are home truth). The five split files land in their
module rows, one concern each: `parser_decl.c` (specifiers/declarations/declarators slice, T5c),
`parser_stmt.c` (statements/blocks/externals slice, T5d), `codegen_stmt.c` (function prologue +
statement emitters, T6a); T6b landed the calls/labels/switch/fold/discard remainder as SIX files
at ERA seams, not one `codegen_tail.c`: PLAN's single-file name met the ≤400 hygiene gate and
PLAN's own split law (one concern per file) — `codegen_tail.c` (label prepass, control-flow arms,
the return door), `codegen_call.c` (`_stage_call`), `codegen_value.c` (value/load/conv faces),
`codegen_case.c` (switch machinery), `codegen_fold.c` (condition fold), `codegen_w20c.c` (the
W20c D-A2 discard door). TWO product fixes landed with T6b (era single-parse posture, visible
only to the repeated-parse faces): `parser.c`'s `blcc_parser_init` now RESETS the file-scope
`pd_g_out` vector (a carried cap re-points it at the previous parse's arena — stale AST), and
FOR nodes carry a clause-presence mask in `imm` (`for(;;i++)` vs `for(i=0;;)` no longer collide
in shape). `expr_emit_tail.c`
(expression-emitter slice tail, T7a — PLAN's conditional slice law; named so its creation is lawful
when the slice law demands), plus `expr_binary.c` (T7a era-seam sibling: the binary /
short-circuit / conditional arms split from `expr_codegen.c` at the 400-LOC law). The seam was FILE-level, not header-level: `parser.h` serves
`parser.c`/`parser_decl.c`/`parser_stmt.c`; `codegen.h` serves `codegen.c`/`codegen_stmt.c`/
`codegen_tail.c` AND carries the emitter entry points `codegen.c` calls into `expr_codegen.c`/
`expr_emit_tail.c` (the one named codegen-surface header). No new header is named or needed. HY1 sweep honoured (MC 13792 phase 2 / card 13840 — the splits the T3/T4 header
reason lines SCHEDULED, now executed; every file ≤400 LOC, the reason lines removed with the
schedule discharged): the LEXER-AST row gains `lex_tables.c` (the scan tables: keyword set,
charclasses, §2.3 escape map, kind names), `lex_number.c` (the §2.1 suffix-typing chain + number
scan), `lex_literal.c` (the §2.3 escape core + literal scan + juxtaposed-string merge); `lexer.c`
keeps the token vector, §8 lex channel, punct classifier (PUNCT rides its matcher) and the
tokenize driver. The PREPROC row gains `pp_directives.c` (conditional stack + directive
dispatch + defined-pass), `pp_define.c` (THE shared #define/#undef readers + redefinition law —
the dispatch AND apply_cli ride them), `pp_dump.c` (the ppdefs dump face), `pp_tok.c` (tokenizer
+ pass-0/pass-1 logical lines), `pp_emit.c` (the -E serializer + CLI operand merger),
`pp_macros.c` (macro hash map + hidden-set laws — pure state), `pp_args.c` (parameter laws +
argument collection), `pp_subst.c` (substitute/stringify/paste laws), `pp_builtin.c` (builtin
use-site hooks; the _Pragma arm re-enters the ONE cursor), `pp_eval_num.c` (the #if
literal-number + char model; the scheduled "pp_eval_parse" half keeps the row name `pp_eval.c` —
the precedence walk). The seam was FILE-level again: `token.h` gained the LEXER-AST row's
internal shared surface (the preprocessor.h idiom); `preprocessor.h` serves all sixteen PREPROC
files; no new header named or needed.

Hygiene sweep HY3 honoured (MC 13792 phase 2 / card 13843 — the splits BOTH T5-era
reason lines SCHEDULED, now executed; every file named above exists only through this
row). The C-SKELETON row's in-process harness `test_main.c` (2194 LOC at the HY2 base)
split by mode face: `test_foundation.c` (the §4.8 sh_* dev-host definitions — the T2
link seam unchanged — + the §8 diag pair + the T2 CHECKs), `test_lexer.c` (the `lex`
mode + the AST mirror/walk faces + the T3 legs), `test_pp.c` (the `pp`/`ppdeps` modes +
the dev-host clock furniture + the T4 legs), `test_types.c` (the `types` differential
mode + prefix-grammar reader), `test_expr.c` (the expr fixture hooks, case driver and
tyexpr builder — carries a test-file-class reason line at 471 LOC < 600), `test_ser.c`
(the era _dump-mirror node serializer the expr/decl/stmt faces SHARE — its own file:
with it the expr face would cross the 600 cap), `test_decl.c` (the `decl` mode),
`test_stmt.c` (the `stmt` mode), `test_fold.c` (the full era python-int print + the
literal door the F/M rows ride); `test_main.c` keeps the dispatcher face (the main.o
link seam, the pinned version/usage CHECKs, the mode dispatch, the verdict). The CHECK
law and the cross-face externs ride `c/include/blcc/harness_int.h` (the parser_int.h
idiom; test furniture ONLY — no product source includes it). The link seam is
unchanged: ONE C test binary (the T1 pinned law), the new faces join its object list.
The PARSER-SEMA row gains `type_map.c` (the layout-table registry + the §2.13 cycle
guard — exactly what the `type_layout.c` reason line scheduled: registry + guard leave
the walk); the cross-TU helpers ride mechanical row-prefix renames `tm_find_def` /
`tm_cp` / `tm_guard_enter` / `tm_guard_exit` (the HY2 idiom; the seam is the row's own
per-file extern block — no new header named or needed on this row); `type_layout.c`
keeps the ONE law fn `layout_walk` and its arms at 490 LOC with the law-fn reason line
(the HY2 survival precedent) — the SPLIT-SCHEDULED text left with the schedule
discharged.

## 4. Interfaces — the headers, with function signatures

Every interface below is a C function signatures contract (no prose hand-waving); implementations
are T-waves. All memory is arena-owned (§4.1); no module ever calls `malloc`/`free` — the fleet's
one allocation mechanism in C is the arena. All error paths surface through the §8 diagnostic
format + rc law 0/2/3 (driver.py's contract, ported verbatim). The LANGUAGE every `c/` source is
written in is pinned at §4.9 (C subset, binding from T2).

### 4.1 FOUNDATION (`blcc.h`, `arena.h`, `diagnostic.h`, `source.h`, `argv.h`)

```c
typedef struct BlccArena BlccArena;            /* bump allocator, reset-per-invocation */
void  blcc_arena_init(BlccArena *a, void *mem, size_t cap);
void *blcc_arena_alloc(BlccArena *a, size_t n);           /* ICE-diag+halt if exhausted */
char *blcc_arena_strdup(BlccArena *a, const char *s, size_t n);
typedef struct BlccCtx { BlccArena arena; int rc; int diag_seen; } BlccCtx;
void  blcc_diag(BlccCtx *c, const char *phase, const char *path,
                int line, int col, const char *found, const char *fmt, ...);
     /* emits `path:line:col: phase: fmt, found 'found'` — the §8 format, byte-law ported
        from blcc/lexer.py DiagError + driver.py §2/§8; marks diag_seen (rc 2 tier). */
typedef struct BlccSrc { const char *text; size_t len; const char *path; } BlccSrc;
int   blcc_source_read(BlccCtx *c, const char *path, BlccSrc *out); /* via sh_* only (§4.8) */
typedef struct BlccArgv { /* classified operands of ONE blcc invocation */
  const char **ins; int n_ins;   /* ORDERED input list, argv order (F2.1: replaces v2's single
                                    in_path; every mode reads its inputs here) */
  const char *out_path; int emit_asm, verbose,
  pp_only, compile_only, link_static;
  /* pp opts mirror PpOpts. The v2 `link_ins` field is REMOVED (F2.1): the era
     argv grammar has no -l at all — grep of blcc/driver.py shows zero `-l`
     handling — so the field was a phantom surface, not a carried concept. */ } BlccArgv;
int   blcc_argv_parse(BlccCtx *c, int argc, char **argv, BlccArgv *out); /* rc 2 usage */
        /* Mode arity law (F2.1, now signature-backed, no prose):
           -E / -c / link-one: n_ins == 1 (0 or ≥2 inputs → rc 2 usage);
           --link-static: n_ins ≥ 1, EVERY entry must end in ".o" — a .c/.o mix
           or any non-.o input is LOUD rc 2 naming the offending operand (§7);
           out_path required by -c/--link-static (link-one keeps its era shape). */
```

### 4.2 LEXER-AST (`token.h`, `ast.h`)

```c
typedef struct Tok { int kind; int file, line, col; const char *text; size_t len;
                     unsigned long long imm; } Tok;   /* imm law: §4.9 T3g row */
int  blcc_lex(BlccCtx *c, const BlccSrc *src, Tok **out, int *n);   /* laws ported from
        the T0-split blcc/lexer.py; differential-pinned by tests/test_core_m2_lex.py fixtures */
/* ast.h: tagged unions mirroring blcc/ast.py shapes: BlccTu { decls }; BlccFuncDecl
   { name, params, body, ... }; expression/statement node kinds with file/line/col pinned
   in every node. Constructors: BlccNode *blcc_ast_new(BlccCtx*, int kind, ...); a single
   walker int blcc_ast_walk(BlccNode*, BlccAstCb, void*) serves fold + codegen passes. */
```

### 4.3 PREPROC (`preprocessor.h`)

```c
typedef struct BlccPpOpts { char **inc, **isystem, **preincl; const char *std;
                            int nostdinc, emit_pragmas; /* -D/-U rides as (op,name,tokens) */ } BlccPpOpts;
typedef struct BlccPpDep { const char *path; int is_system; } BlccPpDep;   /* resolver's events */
int  blcc_pp_run(BlccCtx *c, const BlccPpOpts *o, const char *path,
                 char ***lines_out, int *n_lines, BlccPpDep **deps, int *n_deps);
     /* rc 0 ok / 2 diagnostic. deps ride the ONE resolver (blcc/depfile.py event law ported);
        predefines come ONLY from c/data/predefines.inc (generated) + the use-site hooks. */
```

### 4.4 PARSER-SEMA / CODEGEN-TEXT / EXPRASM-RUNTIME

```c
int   blcc_parse(BlccCtx *c, const Tok *toks, int n, BlccTu **out);       /* parser.h;
        loud-rejection law (ARCHITECTURE §5) ported construct-by-construct */
long  blcc_ty_size(BlccTy *t); long blcc_ty_align(BlccTy *t);             /* types.h */
char *blcc_compile_tu(BlccCtx *c, BlccTu *tu);       /* codegen.h: returns the asm text
        (arena string). Deterministic ordering; every emitter shape byte-matches the Python
        oracle on the differential corpus — this text is BC-2's future input. */
/* runtime.h: */
extern const char BLCC_RUNTIME_ASM[];      /* = RUNTIME_ASM, generated .inc, byte-equal */
extern const struct BlccBuiltin BLCC_BUILTINS[N];   /* the seven-pin table, generated —
        derived from blcc/runtime.py BUILTINS by gen_c_runtime.py (ONE source) */
extern const char *const BLCC_CALL_SYMBOLS_from[2], *const BLCC_CALL_SYMBOLS_to[2];
```

### 4.5 DRIVER (`driver.h`, `depfile.h`)

```c
int blcc_driver_main(BlccCtx *c, int argc, char **argv);   /* rc 0/2/3; modes: -E, -c,
        link (single .c + blob), NEW --link-static (§7 self-host need) */
int blcc_assemble_to_object(BlccCtx *c, const char *asm_text, const char *out_path);
        /* the ONLY -c object producer post-T11; replaces the `as --64` call site */
int blcc_link_one(BlccCtx *c, const char *asm_text, const char *out_path);
        /* blob_obj + TU object → blcc_link; replaces `ld -static` */
int blcc_link_static(BlccCtx *c, const char *const *ins, int n_ins,
                     const char *out_path);
        /* --link-static engine (§7 DELTA mode; F2.1/F2.2/F2.3). Inputs arrive in
           argv order via BlccArgv.ins/n_ins (.o only, §4.1 arity law); the blob
           is assembled ONCE and prepended (blob first, then ins[] in order);
           resolution law + merged-layout law + their RED tests are §4.7. */
int blcc_depfile_write(BlccCtx *c, const char *dpath, char **targets, int n_t,
                       const char *src, char **deps, int n_d);
        /* ported verbatim from blcc/depfile.py: write point = right after pp ends,
           73-col wrap, accumulate -MT, stem+.o default — its measured laws are the contract */
int blcc_cc_wrapper_main(int argc, char **argv);           /* §3.2 ladder L1–L6 + §3.4 ledger
        rows, one os.write-equivalent per line — ported from cc_wrapper.py INCLUDING the two
        gcc delegation execs (probe guard cc_wrapper.py:138; L4 delegate classes at :165).
        SCOPE (F1, ruling (2) + §1.6): blcc-cc is VM350 kbuild FURNITURE — the C port keeps
        gcc delegation because the wrapper is NOT on the FINAL SELF-HOST PATH and is NOT in
        the §7 no-external-tools proof. §4.8's surface stays seven functions: NO sh_fork /
        sh_execve is added, because the wrapper is outside the proof, not inside it. The v2
        promise that "as-is" applied to the FINAL path is RETIRED; §8 says the same. */
```

### 4.6 ASSEMBLER (`asm.h`) — G1

Grammar = exactly what the emitter writes (census §5.1); unknown construct = LOUD
diagnostic `asm:` rc 3 (tool-failure tier — the internal assembler's "as said no").

```c
int blcc_assemble_text(BlccCtx *c, const char *text, const char *out_path); /* top level */
/* as_text.c — line scanner; one struct per logical line: */
typedef struct AsmLn { int kind;            /* LABEL|NUMERIC|MNEM|DIRECTIVE|COMMENT|EMPTY */
  const char *label; int num;               /* named / N: numeric label */
  const char *mnem; const char *opnd[3];    /* ≤3 operands, AT&T order, split at ',' depth-0 */
  const char *dname, *dargs; } AsmLn;       /* .name args verbatim (directive table BELOW) */
int as_parse_line(AsmState *s, const char *line, AsmLn *out);   /* never guesses: unknown
  directive or mnemonic → as_fail(§8-format asm: diagnostic) */
/* as_expr.c — constant/label arithmetic incl. numeric refs: */
typedef struct AsValue { long v; int section; /* -1 = needs reloc */ long sym_off;
  const char *sym; } AsValue;
int as_eval(AsmState *s, const char *expr, AsValue *out);   /* handles `.`, `label±N`,
  `1f`/`1b` (pending-ref fixup list per numeric label), `$expr`, arithmetic on resolved parts */
/* as_encode.c — the encode table + encoder: */
typedef struct AsEnc { const char *mnem; uint8_t pref, op0, op1, regext;
  uint16_t flags; uint8_t imm_bytes, size_sfx; } AsEnc;
  /* flags: ENC_REX_W | ENC_66 | ENC_F_EXT(/digit) | ENC_MOV_DIR(direction bit by
     operand order) | ENC_JMP_REL(cond opcode base) | ENC_SETCC | ENC_MOVZX_66(0F B6/B7 etc.) */
int as_encode(AsmState *s, const AsmLn *ln, unsigned char *bytes, int *n, AsValue *reloc);
extern const AsEnc BLCC_OPS[];              /* from c/data/opcode_table.inc — GENERATED, §5.1 */
/* as_obj.c — ELF64 writer, layout laws §5.2 (C2: API widened per F5 — v2's
   .text-only appender could not express the corpus grammar): */
typedef struct ElfObj ElfObj;
ElfObj *blcc_elfobj_new(BlccCtx *c);
int blcc_elfobj_sec(ElfObj*, int which /*DATA|BSS|RODATA*/);   /* current-section model */
int blcc_elfobj_sec_named(ElfObj*, const char *name, const char *flags);
        /* F4/F5: named-section entry point. First mention of a name CREATES it with
           the parsed flags string ("ax"/"aw"/"a"; optional @progbits/@nobits tail);
           later mentions (bare `.section NAME` form — codegen_core.py:828/:1027,
           asmgen.py:256 belt) RE-SELECT the existing section. Creation order = the
           §5.2 order law. Returns the handle the current-section model uses. */
int blcc_elfobj_append(ElfObj*, const unsigned char *b, size_t n);
        /* F5: append bytes to the CURRENT section (.text/.data/.rodata/named
           PROGBITS) — the data-append entry point for `.byte` streams
           (data.py:70/:1537, codegen_core.py:887). `blcc_elfobj_text` REMAINS as
           the .text fast path; it is blcc_elfobj_append on the .text section. */
int blcc_elfobj_text(ElfObj*, const unsigned char *b, size_t n);      /* append to .text */
int blcc_elfobj_zero(ElfObj*, size_t n);
        /* `.zero N` into the CURRENT section: advances .bss size (NOBITS costs no
           file bytes) and emits N zero bytes into PROGBITS sections — INCLUDING
           named ones (data.py:1502 law, measured on toy_init.o: zero-fill in a
           named writable section stays PROGBITS .zero, NOT NOBITS). The FIX-G1
           one-byte rule (data.py:1524-1531): N==0 from a zero-sized DEFINED global
           emits ONE byte. */
int blcc_elfobj_label(ElfObj*, const char *name, int bind, int type); /* symtab entry, st_size=0 */
int blcc_elfobj_reloc(ElfObj*, long off, int type, const char *sym, long addend);
int blcc_elfobj_write(ElfObj*, const char *path);                      /* via sh_* write */
```

**The directive table** (v2 promised it here and never carried it — F5; grammar = exactly the
emitter's measured output; anything else = LOUD `asm:` rc 3; each ACCEPT row cites the emission
site in base, each REJECT row its measurement or grep):

| Directive | Emitted form / site (VERIFIED) | Status |
|---|---|---|
| `.text` `.data` `.bss` | bare (asmgen.py:256 belt; codegen_core.py:1015/.1030 bucket heads) | ACCEPT |
| `.section NAME,"FLAGS"` / `…,"FLAGS",@progbits` | creation forms: fn `:830`, data `:1029` (writable `"aw"`, const `"a"`; data form carries NO @type arg) | ACCEPT (first mention) |
| `.section NAME` | bare re-select: `:828`/`:1027`, belt asmgen.py:256, `.section .rodata` `:884` | ACCEPT |
| `.globl` | codegen_core.py:869/.919 | ACCEPT |
| `.type N,@function` / `.type N,@object` | codegen_core.py:1434 / :908/:953 | ACCEPT |
| `.align N` | N a POWER OF TWO only — as 2.38 rejects the rest ("alignment not a power of 2", measured c2fix/pad3.s); FILL LAW §5.2 | ACCEPT |
| `.byte` | data.py:70/.1537, codegen_core.py:887 (object/literal byte streams) | ACCEPT |
| `.zero N` | data.py:1531 (FIX-G1 `N==0 → 1` rule via `blcc_elfobj_zero`) | ACCEPT |
| `.quad` | data.py `.quad` inits (max-align law §5.2) | ACCEPT |
| `.rodata` (bare pseudo-op) | NOT a directive: as 2.38 errors "unknown pseudo-op" (measured c2fix/rfill.s); the switch is `.section .rodata` | REJECT-LOUD |
| `.weak` `.set` | emitter CAN emit (alias/weak paths codegen_core.py:867/.870/.917/.1076/.1461) but 0 occurrences on the sealed 672-corpus face (DA-verified at base) | REJECT-LOUD initial; corpus presence = seal event via the T9 census loop |
| `.size` `.comm` `.file` `.ident` `.previous` `.string` `.ascii` `.long` `.word` `.p2align` | none emitted: source census this session (`.size` grep hits are Python attribute reads — DA §0; `.comm` grep zero; blob RUNTIME_ASM carries only `.text`+`.globl`) | REJECT-LOUD |

### 4.7 LINKER (`linker.h`) — G2

```c
typedef struct BlccObj BlccObj;             /* parsed .o (as_obj's own format only) */
BlccObj *blcc_obj_read(BlccCtx *c, const char *path);   /* link_input.c: rejects anything
        not written by as_obj's family: bad magic/CLASS/MACHINE → `ld:`-tier LOUD rc 3 */
int blcc_link(BlccCtx *c, BlccObj *const *objs, int n_objs,
              BlccObj *blob_obj, const char *out_path); /* PLAN-v2's interface kept */
/* link_layout.c:  merge .text/.data/.bss/.rodata by FLAGS (not by name), blob first;
   vaddr/offset law §5.3.
   SYMBOL-RESOLUTION LAW (F2.2 — no golden precedent exists: the era link always
   passed ONE .o, driver.py:321 VERIFIED; law measured THIS session on era ld 2.38
   planted cases, scratch c2fix/c1–c4, each re-planted as a RED test):
   1. symbol referenced, defined in NO input (blob included) → `ld:`-tier LOUD rc 3
      naming the symbol (era: rc 1 "undefined reference to `missing_fn'" — the
      fail-don't-zero law is ld's; the rc class is ours, §8). A builder resolving
      undefined→0 CANNOT stay green: RED-plant test `test_link_undefined_loud`.
   2. same global STRONG-defined in two inputs → LOUD rc 3 naming the symbol and
      the first definer (era: rc 1 "multiple definition of `dup'"). RED:
      `test_link_strong_dup_loud`.
   3. weak def + strong def (any order) → link; the STRONG definition wins the
      resolution (measured c3_exe: strong's address taken even with the weak .o
      first in order). RED: `test_link_weak_strong_resolves_strong`.
   4. weak def + weak def → link, NO diagnostic; the FIRST in input order wins
      (measured c4_exe: 0x401000 = first .o's def). Deterministic: input order =
      argv order, blob first (§7). RED: `test_link_weak_weak_first_wins`.
   Tests land in `tests/test_c_rewrite_linker.py` (T10 row, §3 — the ONE name under the
   lead's seams ruling C3/S4; PLAN's T10 Steps 1/3 price these four plants there; the §3
   row already carries [type:test]).
   MULTI-OBJECT MERGED-LAYOUT LAW (F2.3 — deterministic, single reading):
   inputs are processed blob-first, then ins[] in argv order; each input's sections
   MERGE BY FLAG CLASS into the four output classes (AX→text, A-not-W→rodata,
   WA PROGBITS→data, WA NOBITS→bss); within a class placement order =
   (input order, in-object section order); merged `sh_addralign` = max over inputs
   (blob .text aligns 1 → alignment pads are emitted between inputs exactly as §5.2's
   fill law inside one object — era ld does exactly this, measured c2fix/m_exe: the
   15-byte pad before 16-aligned `main` is the §5.2 ladder); content vaddings follow
   §5.3's per-class page law. NAMED input sections are MERGED INTO THEIR CLASS and
   the name is DROPPED — measured divergence note: era ld keeps `.init.text`/
   `.init.data` as separate output sections after `.text`/`.data` (m_exe, c2fix).
   This is INVISIBLE on every sealed face (BC-1 objects never reach the linker; the
   era golden exes are blob+single-.o with NO attributed sections — §5.3's face; no
   final-path input carries section attributes — files.lst is the compiler's own
   C). ld's bytes were never sealed, so the merge law binds BC-4 self-consistency,
   not BC-1; a future sealed face that wants named output sections is a SEAL EVENT
   (refuse-don't-guess), not a builder choice.
   BC-4 LIMITATION (F2, stated as law): self1==self2 proves SELF-CONSISTENCY, not
   correctness — the RED tests above + BC-4b (§7: run the linked exe, exit/stdout
   contract) are what close the gap. */
/* link_reloc.c:
   int blcc_apply_reloc(BlccCtx*, BlccObj*, long sec_off, int type, long target, long addend);
   subset = {PC32, PLT32, 64, 32, 32S} — anything else = LOUD rc 3 naming the type
   (refuse-don't-guess: every new class is a seal event, PLAN-v2 Option C law). */
```

### 4.8 SELFHOST (`c/selfhost/shim.h`) — the only I/O mechanism, both builds

```c
long sh_open (const char *path, long flags, long mode);  /* inline asm, syscall 2, real mode */
long sh_read (long fd, void *buf, long n);   long sh_write(long fd, const void *buf, long n);
long sh_close(long fd);                      long sh_lseek(long fd, long off, long w);
long sh_unlink(const char *path);            void sh_exit(long code);
```
Every byte the compiler reads/writes crosses these seven functions — under the gcc seed build
AND under blcc-self (inline asm compiles under both; S4 "one source set, two builds"). Memory:
one static `.bss` arena slab (`_Static_assert`-sized 64 MiB; NOBITS so it costs nothing on disk);
no brk/mmap, no allocator semantics. `files.lst`: explicit ordered list of every `c/**.c` (plus
`c/selfhost/shim.c`) — the argv manifest both recipes expand; no readdir anywhere.

### 4.9 C-SUBSET — the language surface every `c/` source may use (S3; delta #2; binding from T2)

DESIGN owns the checkable subset definition. **Authority ladder:** this section is the interim
authority FROM T2 (the first `c/` source lands in-subset) until `docs/C-SUBSET.md` lands in the
repo (§3 row C-SUBSET-DOC; the commit stays T12a per PLAN T12a Step 5 — the lead may move it
earlier, that is not this document's edit). The subset = what the C engine compiles at base
d66fbcd, narrowed by the c/-laws below. **Growing it is a compiler SEAL event** (fix the
compiler, never exempt a source — PLAN's standing constraint). **What "checkable" means:** the
authoritative mechanical instrument is T12a's sweep — every `c/` source compiles with the C
`blcc` itself, so anything blcc LOUD-rejects is out-of-subset by construction; the tables are
the authoring surface that keeps that sweep green from day one, and the per-file check is:
every construct a file uses appears in (a) or (b), and no construct in (c) appears anywhere.
Evidence rows cite the shipped frontend surface at base d66fbcd (bare §-numbers in this
section's tables cite the repo docs/ARCHITECTURE.md, whose §4/§5 CURRENT-LINE pointer names
the era milestone rows as the CURRENT line; §-numbers written §N.N/M4 T+x/W+x cite this
design or the LEDGER as marked).

**(a) Language surface (ACCEPT for `c/` unless the row says otherwise):**

| Construct | Status for `c/` | Base evidence (d66fbcd) |
|---|---|---|
| integer types char/short/int/long (+signed/unsigned), `_Bool`; widths 1/2/4/8 | ACCEPT | ARCHITECTURE §4 + M4 W2 COMMIT-0 (`_Bool`, commutative scalar-word loop) |
| `long long` (= 8) | ACCEPT | types/type_map.py:1251 ("`long long` stays 8") |
| `unsigned long long` — **literal-value carriage ONLY** (`Tok.imm`, the era masked-64 NON-NEGATIVE pattern) | EXCEPTION — the ONE named exception (T3g, MC 13792 phase 2) to the general unsigned/ULL-ban below: it binds everywhere else, incl. ALL arithmetic. §2.1 suffix typing UNCHANGED (`blcc_tok_itype`); the `BlccNode` literal slot carries the era value EXACT as `__int128_t` (row above) — so the host-minted objsize −1 stays distinct from a source literal's all-ones pattern (the T5f collision, resolved) | BC-1/era-conformance census (card 13844, `.tmp/T6a-census-streams.txt`): 7,680 literals ≥ 2**63 across 625 of 706 sealed streams; the era CARRIES values as non-negative masked-64 and prints them unsigned (`0xffffffffffffffffUL` → `movabsq $18446744073709551615`) — a signed-64 carrier cannot reproduce the era bytes (`.tmp/T6a-evidence.md`, `.tmp/T3g-evidence.md`) |
| 128-bit via the builtin typedefs `__int128_t`/`__uint128_t` (sizeof 16) | ACCEPT — typedef spellings ONLY; bare `__int128` keyword spelling: DO NOT USE | parser/parser_core.py:46–54 (builtin typedefs, measured decl rc 0, sizeof 16) |
| float / double | **REJECT-LOUD** — the compiler is FP-free | §5 GA row live at base (W18 kept the §5 sentence verbatim for FP classes) |
| pointers; arrays rank ≥ 1 (decay, row-stride law, scaled arithmetic incl. fn-element scale-1, pointer−pointer) | ACCEPT | §4 arrays + M4 W15e E3 (scale-1) + T+21 pointer matrix |
| struct/union/enum/typedef; anonymous nested members; FAM; bitfields (incl. packed+bf, `_Bool` bf) | ACCEPT | M2 T+7 / T+14 / T+10; M4 W16 F1; W18 D1 |
| struct/union passed BY VALUE (params, returns, call copies — word-wise SysV-64) | ACCEPT | M4 W18 D1 (align>8 KEEP-LOUD rides through — a >8-byte align is out) |
| struct ASSIGNMENT / comparison (`a = b;`, `a == b`) | **REJECT-LOUD** ("assign member by member") — `c/` copies member-by-member | blcc/expr_parser.py:199–202 VERIFIED live at base |
| designated initializers; compound literals | ACCEPT | M2 T+9a / T+9b |
| initializer laws: per-level brace lists; `char s[] = "lit"`; empty `{ }` all-zero; file-scope initializers must constant-FOLD | ACCEPT (constant inits only) | §4 Initializers + §5 fold posture |
| statements: if/else, while, **do-while**, for, switch+default, break, continue, goto + labels, computed-goto `goto *expr`, in-function `&&label` | ACCEPT | parser_core.py:29/4943 (`do` → parse_do_while, VERIFIED); §4; M4 W16 G1–G3 (computed-goto, owner ruling "A") |
| ternary `?:` + GNU elvis `a ?: b` | ACCEPT | M2 T+19 |
| comma OPERATOR (expression or for-step) | DO NOT USE (top-level comma wall stands) | M2 named residual "top-level comma wall unchanged" |
| functions: prototypes, `static`/`extern` (weak included), recursion, fn-pointers as values AND calls (all call shapes incl. cast targets), star-form fn-ptr return | ACCEPT | M4 W1/W2/W3 calls; W16 A1; W17b; weak: W-LINK-1 |
| variadic functions through the M2 stdarg builtins `__builtin_va_start`/`__builtin_va_arg`/`__builtin_va_end` | ACCEPT but AVOID — prefer explicit-arity helpers (the >6-arg variadic push-block is pinned LOUD-DIV territory) | expr_parser.py:377; types/type_map.py:1832–1834 |
| `sizeof` — `sizeof <type>`, `sizeof <id>`, `sizeof(<expr>)` | ACCEPT parenthesized ONLY; `c/` law: ALWAYS parenthesize the operand | §4 (unparenthesized postfix/unary = PINNED false-reject) |
| file-scope and function-scope `static` locals (persist, zero-init `.bss`/const `.data`) | ACCEPT | M2 T+19 |
| attributes: `aligned`, `packed` (pinned layout laws); `__section__`/`__initdata` (acts, W19) | `c/` needs NONE; if layout demands, `aligned`/`packed` only | M2 T+10; M4 W2.5; W19 |
| inline asm + asm-goto (constraint grammar pinned by the M3 inline-asm contract v3.1) | SUPPORTED; **`c/` law: inline asm appears ONLY in `c/selfhost/shim.c`** (the §4.8 seven functions; mechanism-monogamy for I/O) | M3 (asmstmt/asmsub/asmgen, contract v3.1); §4.8 |
| `__builtin_offsetof` on COMPLETE types | ACCEPT (incomplete-member layout stays LOUD — never feed it one) | M4 W3-close named wall class |

**(b) Library surface — there is no libc:**
- NO libc include, NO libc symbol: `printf`/`malloc`/`free`/`calloc`/`realloc`/`memcpy`/`memset`/
  `memcmp`/`qsort`/`bsearch`/`assert`/`exit`/`abort`/`setjmp` — none exists on either build.
- Blob-provided at link (RUNTIME_ASM + the UNMOVED seven-pin BUILTINS, ONE source — this
  design's §8 reuse ledger):
  `strlen`, `strcmp` (the ARCHITECTURE §6 raw-difference law — do NOT normalize), `_sys_write`/
  `_sys_read`/`_sys_open`/`_sys_exit`. **`c/`-narrowing:** ALL I/O crosses `sh_*` (§4.8) —
  `_sys_open` is the 2-arg mode-000 shape and never answers a build-path open (§1.1);
  `_sys_exit` only through `sh_exit` at the driver edge. So the usable library = {`strlen`,
  `strcmp`} + the `c/` tree's own functions.
- Helpers the port needs (byte copy/compare, number formatting, …) live INSIDE already-named §3
  module rows' files, under the row's concern — never a new file (that is the amendment law),
  never a second arena/diagnostic mechanism.
- Entry law: the blob's `_start` loads argc→rdi, argv→rsi and calls `main` (ARCHITECTURE §6) —
  the product entry is `c/src/main.c`'s `main` (T1 row); `c/src/test_main.c` is the test
  binary's entry.

**(c) REJECT-LOUD / DO-NOT-USE list for `c/` (the grep-able check — none of these may appear in
a `c/` file):** float/double types or literals · struct assignment or comparison (member-wise
copies only) · bare `__int128` keyword spelling (use `__int128_t`/`__uint128_t`) · comma
operator anywhere · unparenthesized non-trivial `sizeof` operands · statement expressions
`({ … })` (supported ONLY in value-discarded contexts at base, W11 VOID-VALUE class — rely on
nothing) · `__typeof__`/`__auto_type` (materializes only at the compound-literal cast door,
W15e E4 — avoid) · nested function definitions (parser_core.py:3507 LOUD) · file-scope
`&&label` (W16 g08/g09 LOUD) · any libc include or call · `malloc`/`free` (arena law §4.1) ·
inline asm outside `c/selfhost/shim.c` (§4.8) · `assert()` (fail loudly through `blcc_diag` +
the §4.1 ICE-diag+halt contract instead) · non-constant file-scope initializers · static
string-pointer initializers (write `const char p[] = "…"` — the §4 string posture, T+19
disclosed LOUD-DIV).

**Integer/pointer law for the port:** `long` (64-bit) is the workhorse integer — sizes, offsets,
counts; `int` where width carries no law. NO unsigned arithmetic unless the ported Python law IS
unsigned (blcc's signed/unsigned + promotion laws are §4/pp_eval-pinned; mixing signs in a
comparison changes them). **Named exception (T3g):** literal-value CARRIAGE — `Tok.imm` is `unsigned long long` — because the ported era law there IS unsigned (the masked-64 non-negative literal pattern, §4.9(a) exception row; BC-1 census, card 13844). The ban stands for every other face and for ALL arithmetic; display/serializer faces keep the era signed-64 wrap print (`_m64`). Fold arithmetic that exceeds 64 bits rides `__int128_t` and WRAPS at
the measured width law (the memfold.py i128-boundary family) — never rely on signed overflow.
Pointers are 8 bytes; pointer↔integer casts only through the pinned fn-value law (`(long)fn`
roundtrips, W2). All growth storage is the arena (§4.1) or the static `.bss` slab (§4.8); every
module's state lives in the caller's arena or in file-static.

## 5. The assembler and linker internals (measured laws, pinned instruments)

### 5.1 The encode table (as_encode.c + gen_opcode_table.py)

`scripts/gen_opcode_table.py` runs on the BC-2 corpus ONLY (never on model memory — reuse gate
law): census every mnemonic+operand-shape from the harvested texts; emit `opcode_table.inc` rows
(one `AsEnc` per (mnemonic, operand-shape class)); LOUD-FAIL on a mnemonic outside the AT&T
whitelist or a new operand shape — growing the table is the corpus closing loop (T9 step 3).
Emitter-side census measured from the Python source this session (`grep` pass over
blcc/asmgen.py, codegen/, expr_codegen/, runtime.py — INFERRED scale figure, NOT the sealed
census): ≈55 distinct mnemonics, all 64/32/16/8-suffix forms of the integer subset
(mov*/movsx*/movzx*, lea, add/sub/and/or/xor/cmp/test, imul/idiv/div/mul/neg/not, shl/shr,
bsf/bsr/bswap, setcc, jcc (incl. numeric-label branches), call/jmp, push/pop, cqto, syscall, ret,
leave, incl). The sealed census comes from the corpus; the table ships as data, the encoder as
one loop: operand class → ModRM/SIB/REX assembly → 3 opcode forms (imm/acc, reg-reg, reg-mem|mem-reg
with the MOV direction bit). No Intel syntax, no rep/string, no SSE/x87 — the corpus has none,
and refuse-don't-guess covers the boundary.

### 5.2 ELF64 relocatable writer — the golden-object laws (VERIFIED this session; C2 round re-derived on an attribution-bearing golden per F4)

Instruments: base oracle (scratch copy, d66fbcd) → GNU `as --64` 2.38 on samples; `readelf` dumps
kept in the cycle `.tmp/` scratch. The C2 round ADDS the `cycle2/.tmp/c2fix/` set on THIS
session's instruments: `toy_init.c` (attributed fn + `.init.data`/`.mydata` globals + const
string) driven through the kept oracle copy → `toy_init.o`; fill-ladder probes `padk*`; planted
links `c1`–`c4`, `m_exe`. Laws to pin in as_obj.c, each re-pinned per-file by the T9
gate (672/672 sha-equality IS the test — these bullets state WHY it can pass, not the seal):

- Header: ELFCLASS64, LSB, ET_REL, EM_X86_64, `e_ehsize` 64, entry 0, first section at file off 0x40.
- **Section order — the GENERAL law (F4; v2's fixed 9-name list was derived from no-attribution
  toys and cannot describe the corpus, which carries section-attributed functions and globals —
  belt asmgen.py:256, parser_core.py:3008, data.py:1499; all re-verified in base this round).**
  Built-ins `.text`, `.data`, `.bss` exist from as startup and land first; EVERY other section —
  `.rodata` included — is placed at ITS FIRST MENTION, in stream order (emitter creation sites:
  named fn codegen_core.py:830, named data `:1029`, `.section .rodata` `:884`); each `.rela.X`
  directly after its owner; `.symtab .strtab .shstrtab` last; empty `.data`/`.bss` still exist
  (bare bucket heads `:1015`/`:1030`). Measured on the attribution-bearing golden THIS session
  (`c2fix/toy_init.o`, kept oracle copy + era as 2.38):
  `NULL .text .rela.text .data .bss .init.text .rodata .init.data .mydata .symtab .strtab .shstrtab`
  — first-mention order across three named sections, exactly. The no-attribution case
  (`NULL .text .rela.text .data .bss .rodata .symtab .strtab .shstrtab`, `.rodata` after `.bss`)
  STAYS TRUE and is that law's special case (`.rodata` is a named section created at its first
  mention; DA re-measured this face on hello/globmix/struct/switch). The symtab ordering law is
  unchanged and survives attribution: named symbols in stream-appearance order SPANNING named
  sections (measured: `init_fn`@sec5 before `plain`@sec1 in toy_init.o); anonymous `.rodata`
  section symbol first when `.LC*` offsets are referenced (hello.o, DA-measured).
- **`.align` FILL law (F3 — load-bearing for BC-1, which v2 left unstated): the belt emits
  `.text`/`.section` + `.align 16` after EVERY inline-asm statement (asmgen.py:256–257; belt law
  item 7, asmgen.py:28), so EVERY golden object from an inline-asm-bearing TU contains these
  pads.** In CODE (AX) sections the pad is GNU as 2.38's canonical multi-byte NOP sequence — NOT
  zeros, NOT 0x90-runs — measured COMPLETE this session (`c2fix/padk2`–`padk16`, era `as` on this
  host; `.align` accepts POWERS OF TWO only, non-power-of-two is an as ERROR, measured pad3.s):

  | pad | bytes | pad | bytes |
  |---|---|---|---|
  | 1 | `90` | 9 | `66 0f 1f 84 00 00 00 00 00` |
  | 2 | `66 90` | 10 | `66 2e 0f 1f 84 00 00 00 00 00` |
  | 3 | `0f 1f 00` | 11 | `66 66 2e 0f 1f 84 00 00 00 00 00` |
  | 4 | `0f 1f 40 00` | 12 | pad-11 + `90` |
  | 5 | `0f 1f 44 00 00` | 13 | pad-11 + `66 90` |
  | 6 | `66 0f 1f 44 00 00` | 14 | pad-11 + `0f 1f 00` |
  | 7 | `0f 1f 80 00 00 00 00` | 15 | pad-11 + `0f 1f 40 00` |
  | 8 | `0f 1f 84 00 00 00 00 00` | | |

  Compose rule: largest single NOP ≤ pad + the remainder recursively (12–15 = the 11-byte NOP +
  ladder(1..4)); `as_encode` implements THIS table, nothing else fills code sections. OUTSIDE the
  code class (`.data`, `.rodata`, named PROGBITS data) the fill is ZEROS (measured: `c2fix/dfill.o`
  = `aa` + 15×`00` + `bb`). The internal linker's inter-input pads (a face era never had — single
  .o links, driver.py:321; era ld's own exe used a DIFFERENT decomposition, measured `m_exe`
  10+5-byte NOPs) follow THIS same table by law: deterministic and BC-4-self-consistent; ld's
  padding bytes were never sealed. RED row (fleet gate law — every gate proves it can go RED):
  forcing the pad rule to 0x90-runs flips the T9 672-row gate (hello.o-class shas diverge); the
  planted-red output ships beside the green in T9's evidence.
- `sh_addralign` per section = max alignment requested inside it (.text 1 unless an emitted
  `.align` raises it — measured again with attribution: `.init.text` 1, `.rodata`/`.init.data`/
  `.mydata` 8; .data/.bss 8 under `.quad`); `.bss` = NOBITS, zero FileSize in file.
- symtab: index 0 null; **section symbol for `.rodata` FIRST (st_name=0, anonymous — its name is
  in shstrtab only), before every named symbol**; named symbols strictly in source appearance
  order, undefined globals placed at their first reference; `st_size=0` for all corpus symbols
  (no `.size` directive emitted — verified: source `.size` grep hits were Python attribute reads,
  not emitted directives); local `.L*` labels are NOT in symtab at all; `sh_info` = first GLOBAL
  index; no visibility content; no `.file`/STT_FILE entry in the measured face.
- strtab: starts with NUL, names appended in symtab order of NAMED symbols, no dedup, no section
  symbol names; shstrtab last; symtab sh_link→strtab, rela sh_link→symtab & sh_info→owner.
- Relocation choice (the "call→PLT32 law"): **every** `call` (defined-in-file or undefined) →
  `R_X86_64_PLT32`, addend −4; `leaq S(%rip)` → `R_X86_64_PC32`, addend = target−4; branches/jumps
  to same-section labels resolve inline (no reloc); `.LC*` string targets resolve against the
  anonymous `.rodata` section symbol with the label offset in the addend; named global data
  targets resolve against the symbol; absolute 64-bit data inits → `R_X86_64_64` (data.py:104
  comment, verified against corpus at T1).

### 5.3 ET_EXEC personality — the golden-exe laws (VERIFIED this session; BC-5 text)

`ld -static` on the era shape produced: ET_EXEC; `e_phoff`=64; LOAD@0x400000 R covering exactly
ehdr+phdrs (`p_filesz`=64+56·phnum); LOAD R E `.text`@0x401000; LOAD R `.rodata`@0x402000; LOAD
RW `.data+.bss`@0x403000+align; entry = `_start` vaddr (0x401000 for the corpus shape); NO
PT_GNU_STACK, NO dynamic section; `p_offset ≡ p_vaddr (mod 0x1000)`; exe keeps
`.text .rodata .bss .symtab .strtab .shstrtab` with symtab locals-before-globals (sh_info=8
observed). link_layout.c reproduces this personality; BC-4 (self1==self2) is its byte seal —
ld's bytes were never sealed, so the internal linker is free of BC-1, not of self-consistency.
`docs/ELF-LAYOUT.md` (T10) is the human-readable version of §5.2+§5.3, written from the same
dumps. BC-4's LIMITATION is law, not footnote (F2): self-consistency is NOT correctness — the
§4.7 RED plants and **BC-4b (§7, run-the-linked-exe contract)** are the correctness legs.

## 6. T11 cutover seams (what exactly is deleted and flipped)

1. `c/src/driver.c`: the two call sites that PLAN-v2's G3 names (the `_run_tool`-equivalent
   `as --64 -o` for -c; `as+ld` for link) become `blcc_assemble_to_object` / `blcc_link_one`;
   scratch `.s`/`.o` files vanish (the string lives in the arena; the object lands directly at
   the `-o` operand verbatim — the §3.5 law "object answers to the exact -o string" survives).
   `cannot run 'as'` becomes an unreachable shape; the PATH-stub test leg proves the PATH is
   never consulted.
2. `bin/blcc`, `bin/blcc-cc`: from `#!/bin/sh … python3 -m blcc` to direct exec of
   `c/build/blcc` / `c/build/blcc-cc`. NO fallback branch (replace-do-not-add-beside, 2026-09-20).
   The C `blcc-cc` KEEPS the wrapper's gcc delegation execs (cc_wrapper.py:138/:165 ported):
   it is VM350 kbuild FURNITURE under owner ruling (2), scope-excluded from the §7
   no-external-tools proof (F1; owner veto row §1.6). `bin/blcc` is the FINAL-path surface;
   `bin/blcc-cc` is not.
3. `docs/ARCHITECTURE.md` §10: the `/usr/bin/as` + `/usr/bin/ld` runtime-dep row RETIRED — grep
   the retired claim to zero in the same commit (fleet verify law); §2 gains `--link-static`.
   SWEEP SCOPE (P2, F7-derived): the grep-to-zero binds the PRODUCT dep-line — `c/` + `bin/`
   (the final path) — NOT the VM350 instruments. Therefore: the C wrapper's gcc execs are
   SCOPE-EXCLUDED here per F1/§1.6 (they are the furniture's function, not a retired claim);
   `tools/dc_check_v4.py:67`'s BINUTILS classifier (the table the wrapper's L4 ladder runs
   verbatim) is scoped OUT of the sweep — it classifies delegation inputs on VM350, and stays;
   `blcc/runtime.py:5`'s docstring ("the default for `as --64`") STAYS — it is a TRUE fact about
   the retained Python oracle path, and the retired claim it might read as is rewritten to name
   its scope (oracle-path, not product path) in the same commit.
4. Parity instrument = UNCHANGED `tools/accept_guard.py` (the row schema [stream,rc,first_wall,
   obj,obj_sha256,syms] and exit classes 3–7 are untouched — the BC-1 checker never learns about
   C) driven by `tests/test_c_rewrite_parity.py`. The C-side harvester is the S1-pinned
   `scripts/harvest_c_objs.py` (named in the §3 CUTOVER row; the PLAN T11 named-instrument block
   is home truth): the `wb1_objs.py` lineage fork (named at `tests/test_core_m4waz2.py:9`)
   RE-POINTED from `python3 -m blcc` at the C engine. Interface — INPUTS: the sealed corpus `.i`
   stream list (the 706-stream external state of the PLAN Precondition; the accepted face is the
   672-row manifest) + the C binary (`c/bin/blcc`; post-cutover reached through `bin/blcc`).
   OUTPUTS: the 6-field accept_guard rows [stream, rc, first_wall, obj, obj_sha256, syms] against
   the UNCHANGED `tests/fixtures/m4waz2/accepted-672-shas-m6o.json` manifest. THIS is the BC-1
   proof through the shipped engine: object-byte drift = an `obj_sha256` row mismatch = guard
   exit-6 UNCLAIMED (fail direction right). The unchanged era suites stay labelled PYTHON-SIDE
   no-regression legs (their shared helper execs `python3 -m blcc`; PLAN T11 labels them).

## 7. T12 self-host fixed point (the no-external-tools proof, harness shape)

**PROOF SCOPE (F1/§1.6, pinned):** the no-external-tools proof binds **blcc-proper only** —
compile + assemble + link + self-rebuild (the `blcc` binary, `blcc -c`, `blcc --link-static`,
and the stage0→self1→self2 loop). `blcc-cc`/`blcc_cc_wrapper_main` is NOT invoked by this
recipe and is EXCLUDED: it is VM350 kbuild furniture that delegates to gcc by design
(ruling (2)). The recipe below never touches the wrapper.

`c/scripts/seed.sh` (VM350, a SEEDING act outside the PATH): `gcc -static -O2` over `files.lst`
→ `blcc-stage0`. `c/scripts/selfhost.sh` (noa) takes `BLCC=` and runs the final path — for each
file in `files.lst` a `blcc -c` line, then ONE `blcc --link-static -o <out> <the .o list>` line.
The DELTA mode's contract is now §4.1 (argv: ordered `ins[]`, every entry `.o`, a .c/.o mix LOUD
rc 2) + §4.5 (`blcc_link_static`: blob assembled ONCE and prepended, so `_start` leads .text at
vaddr 0x401000 per §5.3) + §4.7 (symbol-resolution law + merged-layout law, with their RED
plants in `tests/test_c_rewrite_linker.py`). Fixed point: stage0→self1→self2; the pytest harness
(VM350 side driving noa over ssh, the era instrument pattern) compares shas and asserts
self1==self2 (BC-4), then runs the parity smoke through self2.

**BC-4b — behavioural link assertion (F2; closes BC-4's self-consistency ≠ correctness gap):
after the sha compare, the harness RUNS the linked executables.** Contract: `self1` and `self2`
(each the product of a `--link-static` of ~60 real compiler objects) must each complete a real
compile — `self2 -c <fixture .i> -o out.o` exits 0 and `out.o`'s sha equals the stage0-built sha
for the same fixture; a silently-broken link (a builder's undefined→0, a wrong relocation base)
crashes or diverges at THIS leg, not on first run on noa. Exit codes and stdout are asserted,
not sampled.

The stub dir shadows **cc, gcc, clang, as, ld, python3, and sh** for the WHOLE recipe except the
named seed act; any stub hit = FAIL, no exceptions. The set is every exec the final blcc could
historically reach: python3 and sh because `bin/blcc` reached the compiler through
`#!/bin/sh … python3 -m blcc` until T11 (VERIFIED in base) — the C binary must never regress to
that path; stubbing them makes the "no interpreter, no shell" claim mechanical, not argued. The
seven builtins stay UNMOVED; every extra syscall the compiler needs (open-with-mode — via the
shim's `sh_open` real mode, §1.1/§4.8; close; lseek; unlink for failed-rebuild cleanup) rides
`sh_*` inline asm.

## 8. Existing code extended, not replaced (the reuse ledger)

- `blcc/runtime.py` RUNTIME_ASM + BUILTINS: ONE truth, stays; `scripts/gen_c_runtime.py` (T7,
  stdlib-only, same rule as gen_has_attribute_table) emits `c/data/runtime_asm.inc` +
  `c/data/builtins_table.inc`; a pytest leg asserts byte-equality of both generated faces vs the
  Python objects on every run (the generators cannot drift silently).
- `scripts/gen_predefines_table.py`: extended (T4) to emit `c/data/predefines.inc` beside
  `blcc/pp_predefines_data.py` — one harvest, two renderings, no second macro table; the
  `__LINE__/__FILE__/__COUNTER__/__DATE__/__TIME__` hooks stay use-site code in BOTH languages.
- `tools/accept_guard.py`: UNCHANGED, used as-is at T11 (its row schema already abstracts the
  producer — that is what makes the C path pluggable without touching the seal mechanism).
- `blcc/depfile.py`: the WRITER LAWS (write point, wrap, target, event order) port verbatim;
  C impl tested against the same `.d` fixtures. No second depfile mechanism.
- `blcc/cc_wrapper.py`: §3.2 L1–L6 + §3.4 ledger laws ported; the ISA tuple stays in lockstep
  with the existing pin-leg pattern. Wording fixed at F1: the v2 line "ported as-is" must not be
  read as a FINAL-path promise — the C wrapper keeps the gcc delegation execs (`:138`/`:165`)
  because it is VM350 furniture under ruling (2) and never joins the §7 proof (§1.6 veto row).
  What transfers as-is is the LEDGER + ladder behaviour, delegation included.
- `tests/test_core_m4waz2.py` harvest lineage = the pattern for `harvest_asm_golden.py` (T1):
  iterate the sealed manifest streams through the oracle, emit (asm text, object sha) pairs,
  gzip under `tests/fixtures/m8_asm_golden/` + manifest rows shaped for accept_guard-style
  checking (text_sha, object_sha).
- `scripts/harvest_c_objs.py` (T11; S1): the SAME `wb1_objs.py` lineage (named at
  `tests/test_core_m4waz2.py:9`) RE-POINTED at the C engine — the post-cutover BC-1 harvester,
  interface and rows at §6 row 4. One lineage, two instruments: T1 harvests asm text through the
  oracle, T11 harvests object rows through the shipped C binary; the accept_guard 6-field row
  shape is the shared interface — no second checker (the §9 rejection stands).

## 9. Trade-offs REJECTED (with reasons)

- **Option B (direct ELF emission from codegen)** — rejected in PLAN-v2, re-affirmed: it destroys
  the asm-text differential face that T3–T8 verification rides on; BC-1 drift would span
  frontend+codegen+writer as one unanalysable class.
- **`--emit-asm` kept "for now" behind a flag with as/ld fallback** — rejected: mechanism-monogamy
  (2026-09-20); a fallback kept beside the internal path is the second mechanism nobody watches.
- **Vendoring gas/libbfd or any assembler library** — rejected: owner ruling (no external tools);
  GPL surface; and it is the cross-bootstrap fallacy re-imported in source form.
- **brk/mmap dynamic arena** — rejected: a fixed 64 MiB `.bss` slab removes the whole allocator
  concern; the compiler is one-shot per invocation by the argv law, so a reset-on-init arena
  suffices; exhaustion is a loud §8 ICE, honest and testable.
- **Extending the seven-pin builtin table** (OQ-1 alt) — rejected per §1.1 (sealed leg moves for
  zero gain; open-with-mode rides the shim's `sh_open` real-mode inline asm (§4.8), needing no
  table change — the C2-corrected §1.1 evidence keeps this rejection on its sealed-leg leg).
- **`--build-self` compiler mode / directory enumeration** (OQ-4 alt) — rejected per §1.3; shell
  + explicit manifest is one mechanism (argv), no readdir inside the compiler's own trust circle.
- **Full ELF generality** (program headers in .o, STT_FILE, SHF_MERGE string dedup, PT_GNU_STACK,
  weak-ordering edge machinery) — rejected: none present in the measured golden face; every one
  is a corpus-triggered seal event via T9's census loop, not speculative code.
- **Intel-syntax parsing "for safety"** — rejected: emitter census is AT&T-only; refuse-don't-guess.
- **A second accept checker for C objects** — rejected: accept_guard's row shape names the
  producer nowhere; it is the one checker.

## 10. What the architect could NOT verify (honesty rows)

- The `.i` corpus of 672 kernel inputs is NOT in the repo (fixtures carry only the sha manifests);
  T1's harvest therefore REQUIRES the era-harvest inputs on the dev host — named dependency,
  UNVERIFIED that those inputs are reachable this session (they are the same inputs T11's named
  harvest commands use).
- Encoder effort (~55 mnemonics, scale figure from a source-side grep census this session) is
  INFERRED, not from the sealed corpus — PLAN-v2's "priced as the T9 growth loop" stands; no
  fixed estimate claimed.
- noa-side legs (S3/S5) and blcc-compile-blcc subset gaps (S4) stay UNVERIFIED by design (T12
  probes); this design's shim/arena/manifest shape is what makes S4 the only hard risk, and it is
  bounded to the compiler's own C subset conformance — the T12 wave's named work.
- The `.rodata`-section-symbol addend arithmetic was verified shape-level (anonymous symbol +
  addend) on three samples, not corpus-wide; T9's 672-row gate is the corpus-wide instrument.
- (C2) The §4.7 symbol-resolution and merged-layout laws were measured on era **ld 2.38** planted
  cases (`c2fix/c1`–`c4`, `c2fix/m_exe`) — the internal linker does not exist yet; the RED plants
  named there are what transfer the law to `link_reloc`/`link_layout` at T10. The named-section
  merge-vs-keep divergence from era ld is recorded IN the law (§4.7), not hidden.
- (C2) Evidence correction against the DA's F5 wording: the shipped blob RUNTIME_ASM carries
  only `.text`+`.globl` (directive census of `blcc/runtime.py` this round: ZERO `.byte` lines);
  the DA's "7 `.byte` lines in the shipped blob (hello_link.s)" is not reproducible (hello_link.s
  = 3 `.byte` lines, and it is a TOY input, not the blob). The F5 API need STANDS unchanged — the
  `.byte` streams are real and come from `data.py:70/:1537` + `codegen_core.py:887` object/literal
  emission — but pinned at the true sites.

## 11. C2 revision log (finding → section map; DA-design.md, gate card 13812)

| Finding | Pinned where | What changed |
|---|---|---|
| F1 cc_wrapper contradiction | §1.6 (new OPEN-CONFIRM veto row), §2 datum line, §4.5 `blcc_cc_wrapper_main`, §6 row 2, §7 PROOF SCOPE, §8 wrapper row | blcc-cc = VM350 kbuild FURNITURE under ruling (2); C port keeps gcc delegation execs (`:138`/`:165`); EXCLUDED from the T12 proof, which is blcc-proper only; §4.8 stays seven functions (no sh_execve); "as-is for the FINAL path" wording retired |
| F2 `--link-static` under-specified | §4.1 (BlccArgv: ordered `ins[]/n_ins`, dead `link_ins` removed, mode arity law), §4.5 (`blcc_link_static` signature), §4.7 (symbol-resolution law 1–4 + merged-layout law, each measured this session on era ld 2.38; four named RED plants in `tests/test_c_rewrite_linker.py` (name flipped at C3/S4) — file named in the §3 T10 row), §5.3 + §7 (BC-4 limitation = law; BC-4b run-the-exe contract) | all three missing laws now stated at pinning level with measurements (`c2fix/c1`–`c4`, `m_exe`) |
| F3 `.align` FILL | §5.2 fill-law bullet + full measured NOP-ladder table (pads 1–15, `c2fix/padk*`), §4.6 `.align` row (power-of-two law) + RED planted-bad-fill row | zeros/0x90-runs explicitly rejected as fills; belt sites asmgen.py:28/:256–257 cited (every golden object carries the pads); linker inter-input pads inherit the table by law |
| F4 §5.2 order laws from toys | §5.2 section-order bullet REWRITTEN as the GENERAL first-mention law + re-derived on an attribution-bearing golden measured THIS session (`c2fix/toy_init.c/.o` — kept oracle copy + era as/ld; symtab spanning law re-measured `init_fn` before `plain`); instrument pointers kept in §5.2 preamble and the header marker | fixed 9-list kept only as the no-attribution special case |
| P2 ElfObj API + directive table | §4.6 API block (append/zero/sec_named entry points; FIX-G1 one-byte rule; named-section PROGBITS `.zero` measured on `toy_init.o`) + the directive table now CONTAINED in §4.6 | `.weak`/`.set` pinned REJECT-LOUD-initial with emitter sites cited (`codegen_core.py:867/870/917/1076/1461`) and corpus-absence note |
| P2 §1.1 mis-attribution | §1 row 1 | conclusion UNMOVED, evidence rewritten per F6 (build writes cross `sh_open`, not `_sys_open`) |
| P2 T11 deletion/grep scope | §6 row 3 SWEEP SCOPE + row 2 | sweep binds `c/`+`bin/` final path; wrapper execs scope-excluded (F1); `dc_check_v4.py:67` BINUTILS classifier scoped out; `runtime.py:5` docstring stays as a true oracle fact |
| P2 §7 stub set | §7 stub-dir paragraph | set = cc/gcc/clang/as/ld **+ python3 + sh** (the full historically-reachable surface of `bin/blcc`) |
| P3 rows not mandated this round (F8 notes) | untouched | no scope growth per dispatch; §5.2/§5.3 text as re-derived above already states `.init.*` alignments affirmatively |

## 12. C3 revision log (finding → section map; DA-verdict-v2.md seams findings, gate card 13812)

| Finding | Pinned where | What changed |
|---|---|---|
| seams-S1 (P1) — the C-path BC-1 instrument had ZERO DESIGN mentions while §3's law forbade it | §3 CUTOVER row (names `scripts/harvest_c_objs.py`); §6 row 4 (full interface: inputs = the sealed `.i` stream list + the C engine `c/bin/blcc`, post-cutover via `bin/blcc`; outputs = the 6-field accept_guard rows → UNCHANGED guard + m6o manifest; lineage = `wb1_objs` fork re-pointed); §8 new lineage bullet | DESIGN caught up to PLAN's F1 pin. Home truth check: PLAN names the instrument ONLY at T11 (Files/named-block/Step 5) — no T1 harvest/T11 re-point split exists in PLAN-as-read, so the row lands under T11 alone. §3's never-named-never-exist law no longer forbids the instrument PLAN's parity leg rests on. |
| seams-S2 (P1) — delta #3 unhonoured; five PLAN-created files unnamed | §3 table: Task cells now carry the waves (T5 WAVE T5a–T5e, T6 WAVE T6a–T6c, T7 WAVE T7a–T7c, T12 WAVE T12a–T12c); Path cells name `parser_decl.c`/`parser_stmt.c`/`codegen_stmt.c`/`codegen_tail.c`/`expr_emit_tail.c`; the post-table delta-#3 note gives each its single concern + the header mapping | delta #3 honoured; the T5c/T5d/T6a/T6b/T7a builders' files are lawful under §3's law. Seam was file-level: `parser.h`/`codegen.h` already cover the splits (the note says where cross-file emitter decls live); no new header named. |
| seams-S3 (P1) — the C subset bound every `c/` source with NO pinned definition anywhere | new §4.9 (the checkable feature tables (a)/(b)/(c) + integer/pointer law; interim authority from T2); §3 new row C-SUBSET-DOC (`docs/C-SUBSET.md`, repo commit T12a, content §4.9) | delta #2 honoured — DESIGN owns the subset as asked. AMBIGUOUS-DOD READING (brief wording "T2a-era authoring"): PLAN-v2 has no task T2a; the reading used is — content authored NOW (§4.9) and binding from T2 (the standing constraint's own start), repo commit stays T12a per PLAN T12a Step 5 (earlier commit = lead's option, a PLAN-side move, not this file's edit). |
| seams-S4 (P2) — the T10 test artifact had two names; lead ruled ONE name | §3 LINKER row + §4.7 test line flipped to `tests/test_c_rewrite_linker.py`; the §7 and §11-C2log citations of the same path flipped too (DoD: zero remaining mentions; the brief's "two pointers" is read as the two NAMING pointers, the citations follow the rename) | PLAN's name won (it is the git-add law in the executable doc). The four §4.7 RED plants now live in the file PLAN T10 Step 5 stages. PLAN-side half (naming the plants in T10 Steps 1/3) belongs to the plan fixer. |
| seams-S5, seams-S6 | untouched — no DESIGN change | PLAN-side pickups only (T8/T10 mode pricing; T12c stub set). DESIGN is already pinned per the seams verdict itself (§4.1/§4.5 arity+signature; §7 full stub set cc/gcc/clang/as/ld + python3 + sh). |
| ledger recording (brief instruction) | §13 | the seams-DA's 13 fix-at-touch rows are now recorded in at least one document; design-side rows name their sections. |

## 13. Fix-at-touch ledger (the seams-DA's L-rows — recording vehicle per the lead; NOT gating, NOT re-litigated)

Recorded verbatim-in-substance from DA-verdict-v2.md §"Ledger — fix-at-touch rows". Disposition:
`DESIGN fix-at-touch` = lands when the next wave legitimately touches the named section (NOT
applied in C3 — the seams routing kept L-1..L-4 ledger, and C3 is a bounded S1–S3+S4 round);
`PLAN` = routed to the plan fixer (T1b c3) — PLAN-v2.md untouched by this document.

| Row | Sev | Item (per the seams-DA) | Section named | Disposition |
|---|---|---|---|---|
| L-1 (design N1) | P2 | §4.7 "era ld does exactly this … is the §5.2 ladder" vs §5.2's measured 10+5 decomposition — rewrite the one phrase | §4.7 merged-layout bullet | DESIGN fix-at-touch |
| L-2 (design N2) | P2 | the law-2 cited fixture pair c2a/c2b has ONE definition (links rc 0) — add the second def or re-point the citation | §4.7 law 2 + `c2fix/c2a`-`c2b` instruments | DESIGN fix-at-touch |
| L-3 (design N3) | P3 | §5.2 cites `:1030` for the empty `.bss` bucket head; actual emission `codegen_core.py:1032` | §5.2 section-order bullet | DESIGN fix-at-touch |
| L-4 (design N4) | P3 | §4.4 `runtime.h:` externs live in a header no §3 row names — add `c/include/blcc/runtime.h` to EXPRASM-RUNTIME or say where the externs live | §4.4 + §3 EXPRASM-RUNTIME row | DESIGN fix-at-touch |
| L-5 | P3 | PLAN S4 row wording "priced as the T12 conformance wave" → "T12a conformance sweep" | PLAN SEEDING S4 row | PLAN |
| L-6 | P3 | wave headers' flat "≤400 LOC each" vs T9's reason-line allowance — read "≤400 or reason line, split scheduled" | PLAN T5/T6/T7 wave headers | PLAN |
| L-7 | P3 | the shared-exec citation calls the helper `_run` (m4w1.py:41); the function is `blcc` (:39) | PLAN T11 instrument block | PLAN |
| L-8 | P3 | DESIGN §7 "no interpreter, no shell" overstates vs the T12c `/proc` row — tighten: none reachable via the recipe's PATH; the harness-launched `/bin/sh` is the named shell | §7 stub-dir paragraph | DESIGN fix-at-touch |
| L-9 | P3 | PLAN T7a: `expr_emit_tail.c` conditional in prose, unconditional in the Step-5 git add — make the add conditional or the file certain | PLAN T7a (DESIGN §3 already names the file with the slice-law condition noted) | PLAN |
| L-10 | P3 | PLAN delta #2 cites a DESIGN module-table "compiles with blcc" column; §3 has no such column — reword or add | PLAN delta #2 (DESIGN-side home of the surface is now §4.9) | PLAN |
| L-11 | P3 | `files.lst` ownership is named only in DESIGN (§1.3/§4.8/§7/§3 SELFHOST) — name it at PLAN T12a (or require list-identity) so no second list-source is born | PLAN T12a | PLAN |
| L-12 | P3 | post-T11 regression runs of `tests/test_c_rewrite_parity.py` should carry the 706-row/zero-skip non-vacuity assertion — one row at PLAN T11 Step 3 | PLAN T11 Step 3 | PLAN |
| L-13 | P3 | §3: add the one-line PY-ORACLE status row (retired from the product path; frozen differential oracle; removal a later named decision) — delta #1's literal form | §3 table (CUTOVER neighbourhood) | DESIGN fix-at-touch |

END-OF-DESIGN. Pointer for the lead: this file. Every wave in PLAN-v2 now has a named module,
interface, boundary data, and measured law; the CLOSING ARCH-verdict-vs-tree check is DEFERRED
to the phase-2 build wave per the dispatch note (no c/ tree exists yet at planning time).

VERIFY_EXIT=0
