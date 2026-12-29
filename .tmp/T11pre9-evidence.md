# T11-pre9 evidence — assign i128/struct (64 streams) (MC 13792)

## Census before (HEAD 3c29fd4, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {2: 483, 0: 182, -6: 7}; sha-ok 34; sha mismatch 148.
- assign i128/struct (T7a deferred) ICE: 64 streams
  (arch_x86_boot_memory.c.i, arch_x86_kernel_apic_io_apic.c.i, ...).

## Port (Python oracle semantics)
- blcc/expr_codegen/expr_emitter.py _ex_assign: aggregate gate FIRST
  (RHS struct / LHS array / decayed LHS struct -> _assign_copy),
  then is_i128 pair copy via _i128_value; blcc/i128.py _i128_value/
  _i128_widen; blcc/memfold.py _copy_block/_copy_pairs (chunks
  8/4/2/1 <=16, rep movsb beyond).
- c/include/blcc/codegen_int.h + c/src/expr_i128.c: cg_i128_value
  exported (was static i128_value).
- c/src/expr_emit_tail.c: assign_copy (same-tag/is_union struct block
  copy, value = target address; array LHS / mismatch LOUD via
  cg_err) + i128 pair-copy arm in ex_assign; copy_block helper.

## Census after
- rc: {2: 471, 0: 194, -6: 7}; sha-ok 35; sha mismatch 159.
- assign i128/struct class: 0. rc 0 +12, sha-ok +1, rc 2 -12
  (streams cascade into next deferred classes, e.g. address shape).
- Smoke: C --emit-asm vs Python oracle on struct/i128 assign TU:
  identical except one trailing empty `.section .rodata` line.

## Planted-bad RED (.tmp/pre9/red.err)
- Restoring cg_ice("assign i128/struct (T7a deferred)") -> ICE,
  exit 2. Restored port -> exit 0.

## Verification
- `make -C c all` clean; `c/build/test_main` -> TEST_MAIN-OK.
- Full rewrite set `pytest tests/test_c_rewrite_*.py`:
  162 passed, 10 failed (baseline T11-pre8: 161 passed, 11 failed).

## Hygiene (LOC)
- c/src/expr_emit_tail.c 534 (reason line in first 5 lines, <=600).
- c/src/expr_i128.c 388. c/include/blcc/codegen_int.h <=400.

## Commit
- (see git log; ONE commit by code (MC 13792))

VERIFY_EXIT=0
