# T11-pre45 — cg_panic "vla array type" — evidence
Stream: kernel_workqueue.c.i (MC 13976, parent 13820). Base HEAD
b64f678, branch m8-c. KERNEL_510=/home/claudecode/Blaha/kernel-lab/linux-5.10.

## Step 1 — baseline (RED)
- Census before (PYTHONPATH=tests python3 .tmp/census_diag.py):
  rc {0:666, 2:6}, sha-ok 42, sha mismatch 624.
  Class: `ICE: codegen T6a: shape not ported: vla array type`
  — 1 stream: kernel_workqueue.c.i.
- Diagnosis: c/src/codegen_ty.c ARRAY_TYPE case panicked on any
  non-INT_LIT bound. Bounds in this stream are constant expressions
  (BINOP / sizeof arithmetic, e.g. `(((1)+(sizeof(long)*8)-1)/
  (sizeof(long)*8))`, `23 + 2`, `(1UL) << 12`), not literals.
- Oracle law: blcc/types/type_map.py `_fold_const` folds integer
  literals, enum constants, + - * / % and parentheses; a non-constant
  bound is a LOUD diagnostic (VLA wall). The C parse kernel
  (c/src/parse_fold_num.c fold_num + blcc_fold_truthy) already covers
  BINOP/UNARY/SIZEOF/CAST/IDENT(enum) — one existing evaluator.

## Step 2 — fix
- c/src/codegen_ty.c (ARRAY_TYPE only): keep INT_LIT fast path; else
  fold kids[1] through the existing `blcc_fold_truthy(g->fp, ...)`
  and use the folded value as BLCC_ARR_OK. If the fold refuses
  (genuine VLA / runtime value), the original `vla array type` ICE
  stands — the oracle's LOUD wall is preserved. No second evaluator.
  File: 291 lines (was 274), <= 400 hygiene cap.

## Step 3 — census after
- rc {0:667, 2:5}, sha-ok 42, sha mismatch 625.
- vla-array-type class: 1 -> 0. No other class changed.
  sha-ok unchanged (honest): kernel_workqueue now compiles (rc 0)
  but its whole-object sha still differs from the golden manifest —
  same residual pattern as pre43/pre44.
- ./c/build/test_main: TEST_MAIN-OK.

## Step 4 — planted-bad RED + negative control
- git stash push (fix) + clean `make -C c all`:
  target stream rc=2, stderr `ICE: codegen T6a: shape not ported:
  vla array type`.
- Negative control (genuine non-constant VLA, oracle rejects):
  `int f(int n){ char a[n]; return a[0]; }` -> rc=2, same clean ICE.
  Supported constant-expression bound: `char a[23+2]` -> rc=0.
- git stash pop + clean rebuild: target rc=0, TEST_MAIN-OK.

## Step 5 — hygiene / test gates
- Hygiene: c/src/codegen_ty.c 291 lines (<= 400). No new file.
- make -C c all: clean. ./c/build/test_main: TEST_MAIN-OK.
- Full rewrite set: pytest tests/test_c_rewrite_*.py -q —
  12 failed, 160 passed (824 s). NOT 0 failed; recorded honestly.
  Stash-check at HEAD (b64f678, fix stashed, rebuilt): the SAME
  12 tests fail (12 failed in 458.77 s, identical FAILED list —
  hygiene caps, oracle differentials, parity, fold ident/switch).
  All 12 are pre-existing at HEAD; none introduced by this fix.
  Fix restored afterwards; test_main TEST_MAIN-OK.

VERIFY_EXIT=0
