# T11-pre19 evidence — local initializer (T7) ICE class (3 streams) (MC 13792)

## Census before (HEAD c9b7dd9, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 349, 2: 315, -6: 8}; sha-ok 36; sha mismatch 313.
- "local initializer (T7)" ICE: 3 streams (drivers_clk_clk-gpio,
  fs_namei, lib_string).

## ICE site / Python oracle
- C: c/src/codegen_stmt.c cg_init_local_at INIT_LIST branch ICE'd on
  any non-array type (QUAL-wrapped scalar). The 3 streams carry
  scalar brace-initializers (`T x = { v }`, first-kid ZERO_FILL /
  BINARY).
- Python: blcc/codegen/codegen_core.py _init_local else-branch ->
  DataEmitter._scalar_brace (blcc/data.py:811): collapse repeatedly
  to the first item while the list is non-empty and non-designated;
  what is still an InitList (empty, designated) stays LOUD; the
  value then rides the scalar _init_item path. ZeroFill collapse is
  a no-op.

## Port
- c/src/codegen_stmt.c cg_init_local_at: unwrap QUAL; non-array
  INIT_LIST now runs the _scalar_brace collapse (first-item, stop
  on any DESIG kid), keeps ICE for empty/designated remainders,
  returns on ZERO_FILL collapse, otherwise falls through to the
  shipped scalar cg_expr/cg_expr_store path. Array path unchanged.
  No other files changed.

## Census after (PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 350, 2: 314, -6: 8}; sha-ok 36; sha mismatch 313.
- local initializer (T7) class: 0 (was 3). rc 0 rose 349 -> 350
  (drivers_clk_clk-gpio now compiles; fs_namei and lib_string reach
  pre-existing sema errors the ICE previously masked — arithmetic
  on a non-numeric type at fs_namei:63234 / lib_string:16621, same
  pattern as T11-pre18). sha-ok flat at 36: the newly compiling
  stream carries a pre-existing sha divergence in inlined helpers
  (uniform across 9 functions), same pattern as
  T11-pre15/pre16/pre17/pre18.

## Planted-bad RED
- git stash of the port -> drivers_clk_clk-gpio rc 2
  ("ICE: codegen T6a: shape not ported: local initializer (T7)").
  Stash pop + rebuild -> rc 0.

## Verification
- make -C c all clean; c/build/test_main -> TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py: 160 passed,
  12 failed (764.49s) — identical to the T11-pre17/pre18 baseline
  (160/12): hygiene caps, 672-stream parity, fold and oracle
  differentials, pre-existing.

## Hygiene (LOC)
- c/src/codegen_stmt.c 683 (was 649 at HEAD; +34 for the brace-scalar
  collapse; pre-existing reason line at top, same law the
  T11-pre17/pre18 evidence records — the file was already >600 at
  HEAD, the hygiene test for it is in the pre-existing 12).
- No new files; evidence file in .tmp/ (untracked scratch home).

VERIFY_EXIT=0
