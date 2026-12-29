# T11-pre5 evidence — call emission (MC 13792)

## Census before (HEAD 73c36a5, RED-first via .tmp/census_diag.py)
- rc: {2: 558, 0: 107, -6: 7}; sha-ok 30
- ICE `call target (T7)`: 96 streams
- ICE `indirect call (T7)`: 66 streams

## Port (this commit, code (MC 13792))
- `c/src/codegen_call.c`: ONE staging block (era `_stage_call`
  956-1234) generalized to named / undeclared-BUILTINS / indirect
  calls — callee evaluated FIRST into a pool temp (TARGET LAW), the
  push block re-materializes the target register at
  `8*slot_base + pad + 8*k`, non-push tail moves the temp after the
  variadic `%al` zeroing. Indirect resolver recovers the FUNC_TYPE
  AST node via `BlccLoc.aty` / global type nodes / cast / index /
  member (struct-def kids) and strips `(*fp)` arms. Undeclared
  `_sys_*` / `strlen` / `strcmp` / `__builtin_strcmp` stage with no
  conversions.
- `c/src/codegen_call_builtin.c` (new): va_start/va_end/va_copy/
  va_arg (§2.7, gp/fp/ovf/rsa fields), bswap/ctz/clz/ffs (§1 row
  19), prefetch, return/frame_address, unreachable,
  types_compatible_p (via blcc_types_compat), and the §2.17 mem
  folds (straight-line <=16 chunks + rep movsb/stosb, memcmp loop,
  memmove forward/backward).
- `c/src/codegen_value.c`: `cg_scalar_ty` CALL arm answers indirect
  calls from the callee's Ptr(Func(ret)) view.
- `c/include/blcc/codegen.h` + `codegen_prologue.c`: `g->fn_named`
  (named-param count for va_start).

## Census after
- rc: {2: 508, 0: 157, -6: 7}; sha-ok 31
- ICE `call target (T7)`: 0 streams (was 96)
- ICE `indirect call (T7)`: 0 streams (was 66)
- rc 0: 107 -> 157; sha-ok: 30 -> 31. Residual sha mismatches (126)
  are pre-existing classes (inline asm inb/outb, conv lowering),
  first-diff sampled: 1/40 call-adjacent. Residual ICE classes are
  other cards' (static local, i128/struct assign, binary untyped,
  function alias, ...).

## Verification
- Planted-bad RED: mem-fold dispatch disabled -> `arch_x86_boot_regs`
  ICE `call target (T7)`, rc 2; restored -> rc 0.
- `make -C c all` clean; `c/build/test_main` -> TEST_MAIN-OK.
- Full rewrite set `pytest tests/test_c_rewrite_*.py`: 161 passed,
  11 failed — IDENTICAL counts to the T11-pre4 baseline (all 11
  pre-existing: hygiene caps, fold ident, expr-emit differential,
  assembler, parity). Parity stays RED by design (census 157/672
  rc 0, not 672).

## Hygiene
- c/src/codegen_call.c 578 (reason: staging block + indirect
  resolver + dispatch stay together); c/src/codegen_call_builtin.c
  470 (reason: one builtin arity/error law + dispatch door);
  c/src/codegen_value.c 278; c/src/codegen_prologue.c 291.
  Both >400 files <=600 with one-line reason headers.

## VERIFY
- binary: stage_call / cg_call_indirect / cg_call_builtin landed.
VERIFY_EXIT=0
