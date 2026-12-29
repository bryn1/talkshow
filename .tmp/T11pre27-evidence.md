# T11-pre27 — sema label "used but not defined" class (24 streams), MC 13945

Branch m8-c, HEAD b4c9357 verified before work (clean). Single writer, no pushes.

## Baseline (census_diag.py at b4c9357, clean build)

rc {0:551, 2:108, -6:8, 3:5}; sha-ok 38; sha mismatch 513; label streams 24.
All 24: `label '__out'` (23) / `'__here'` (1, kernel_sched_idle.c.i),
e.g. block_blk-core.c.i, kernel_rcu_sync.c.i, mm_vmscan.c.i.

## Root cause

The definitions live inside `({ __label__ __out; ... __out: ... })`
statement expressions. `cg_collect_labels`/`lbl_walk` correctly
collects them into the `ldef` vector with the group node as scope,
but `lbl_define` only entered the root lookup map (`lm`) when
`scope == 0`. `cg_label_ref` consulted only the root map, so any
goto/&&label inside a group never saw the group's own definition.
Python's oracle (`_se_run`) overlays `_se_defs` for the active group
into `fn_labels` on entry — the C engine had no equivalent overlay.
Not a splicing-order bug: collection ran before emission and saw
the definitions; they were collected but not resolvable.

## Fix (6 files)

- c/include/blcc/codegen.h: `ldef_asm` (minted name per ldef row),
  `se_stack[16]` + `n_se`/`se_skip` (era `_se_chain`).
- c/src/codegen_tail.c: `cg_se_enter`/`cg_se_leave`; `cg_label_ref`
  resolves innermost active group first via the ldef vector, then
  root; §2.4d depth check now `lm_depth_of > g->n_se` (was `> 0`).
- c/src/expr_codegen.c, c/src/expr_emit_tail.c: push/pop the group
  around statement-expression emission (the only two stmt-expr
  emission sites).
- c/src/codegen_prologue.c, c/src/codegen_tu.c: allocate `ldef_asm`,
  reset `n_se`/`se_skip` per function/TU.
- No new mechanism: the existing ldef vector is the lookup source.

## Census after (clean rebuild)

rc {0:573, 2:86, -6:8, 3:5}; sha-ok 38; sha mismatch 535; label streams 0.
Class: 24 -> 0. rc 0 +22, rc 2 -22 (the 24 label streams: 22 now rc 0,
2 land in other pre-existing classes, e.g. kernel_sched_idle.c.i
ICE incdec struct). sha-ok unchanged (38) — new rc-0 streams are
sha mismatches from other classes, as with pre-26.

## Planted-bad RED

Stashed fix, clean rebuild: kernel_rcu_sync.c.i fails
`sema: label '__out' used but not defined (§2.5)`, rc 2.
Restored, clean rebuild: rc 0. (Clean rebuilds throughout: a stale
object against the changed BlccCodegen struct initially caused
spurious segfaults; make clean eliminated them.)

## Negative control (both engines agree)

`goto nowhere;` + main: C rc 2, Python oracle rc 2.
Statement-expression `({ __label__ __out; ... goto __out; __out: r; })`:
C rc 0, Python rc 0.

## Tests

- make -C c all: clean.
- ./c/build/test_main: TEST_MAIN-OK.
- pytest tests/test_c_rewrite_*.py -q: 12 failed, 160 passed —
  identical count and failure set to the pre-26 baseline
  (T11pre26-evidence.md). Stash-checked at HEAD: 
  test_cg_differential_vs_python_oracle (codegen_tail) and
  test_fold_ident_and_switch_controls fail identically at b4c9357
  (pre-existing). Not 0 failed; recorded honestly.

## Hygiene

Touched files all carry pre-existing `reason:`/`LINES reason:`
headers and were already >600 at HEAD (codegen_tail.c 644->681,
expr_codegen.c 663->665, expr_emit_tail.c 645->647,
codegen_tu.c 819->822). No new file exceeds 600; no reason line
added or removed.

VERIFY_EXIT=0
