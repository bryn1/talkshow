# T11-pre14 evidence — store struct ICE class (15 streams) (MC 13792)

## Census before (HEAD 76e62f6, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {2: 339, 0: 326, -6: 7}; sha-ok 36; sha mismatch 290.
- "store struct (T7a deferred)" ICE: 15 streams (.tmp/T11pre14-before.txt).

## ICE site / Python oracle
- C: c/src/expr_codegen.c cg_expr_store (line 362-365) — ICE'd on any
  BLCC_TY_STRUCT before the size dispatch, although callers only reach
  it with a <=8-byte value (cg_load's §4 table) or via the >8-byte
  copy_block gate in codegen_stmt.c cg_init_local_at.
- Python: blcc/codegen/codegen_core.py _store (line 726): struct/union
  rides the plain size dispatch — _STORE_OP {1:movb, 2:movw, 4:movl,
  8:movq}; sz==0 writes nothing; sz>8 LOUDs (§5). The C size guard
  already implements the sz==0 / non-1/2/4/8 return.

## Port
- c/src/expr_codegen.c cg_expr_store: removed the struct ICE; the
  existing size dispatch now answers struct stores exactly as the
  oracle. One concern, no new mechanism.

## Census after
- rc: {2: 335, 0: 330, -6: 7}; sha-ok 36; sha mismatch 294.
- store struct class: 0 (was 15). rc 0 rose 326 -> 330 (all 15
  recovered or surfaced their next pre-existing ICE class; sha-ok
  flat: newly compiling streams carry pre-existing divergences,
  same pattern as T11-pre13).

## Planted-bad RED
- cg_ice re-planted in cg_expr_store -> /tmp/ss14.c rc 2
  ("store struct (T7a deferred)"). Restored -> rc 0 (GREEN).

## Verification
- make -C c all clean; c/build/test_main -> TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py: 161 passed,
  11 failed (760.83s) — identical to the T11-pre13 baseline on
  unmodified HEAD; no new failures introduced.

## Hygiene (LOC)
- c/src/expr_codegen.c 599 (reason line, single dispatch, unchanged
  size).

VERIFY_EXIT=0
