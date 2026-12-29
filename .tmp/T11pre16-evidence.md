# T11-pre16 evidence — asm-bound local ICE class (13 streams) (MC 13792)

## Census before (HEAD bf9812e, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 335, 2: 330, -6: 7}; sha-ok 36; sha mismatch 299.
- "asm-bound local (T7b)" ICE: 13 streams (arch_x86_kernel_process,
  arch_x86_mm_fault, block_bsg, block_ioctl, block_scsi_ioctl,
  drivers_tty_pty, drivers_tty_tty_jobctrl, drivers_tty_vt_consolemap,
  fs_binfmt_elf, fs_ioctl, fs_nsfs, fs_readdir, kernel_time_time).

## ICE site / Python oracle
- C: c/src/codegen_stmt.c:181 cg_stmt_vardecl ICE'd on any vardecl
  with asm_bind/asm attr.
- Python: blcc/asmgen.py _asm_local_bind (737-754) — shadow slot +
  fn.regasms (off, reg, stable, ty); init: rsp/rbp LOUD, store shadow,
  stable -> movq %rax,%reg. _asm_c_read (765-771): stable reads the
  register, scratch loads the shadow. _asm_c_write (772-789): rsp/rbp
  LOUD, store shadow, stable -> movq %rax,%reg. _asm_c_rmw_blocked
  and _emit_addr Ident arm: LOUD (0-site). _asm_file_bind (724-735):
  file-scope binds are STABLE-only, never .bss/.data. _asm_opnd
  (269-282): a bind operand (local or global) rides its register
  (form "bind"); placement bind-last for scratch (151-180), write-back
  stores C-width into the shadow for non-stable local binds (210-218).
  STABLE_BIND = {rbx, r12-r15, rsp, rbp} (blcc/asmstmt).
- Also surfaced: asm_fold had no sizeof arm (oracle _asm_fold falls
  back to _fold_const), and cg_loc_find / w20_frame_has crashed on
  null names (latent, masked by the early ICE).

## Port
- c/include/blcc/codegen.h: BlccLoc.reg (phys reg or 0); TU-level
  gb_name/gb_reg file-scope bind registry + cg_global_bind /
  cg_global_bind_reg declarations.
- c/src/codegen.c: cg_loc_bind clears reg; cg_bind_stable;
  cg_global_bind lookup; cg_global_bind_reg (norm via
  asm_norm_clobber, scratch -> §3.10 file-scope error).
- c/src/codegen_tu.c: file-scope asm_bind decls now register the REG
  fact instead of being dropped silently.
- c/src/codegen_stmt.c: vardecl bind arm — shadow slot + reg on the
  loc binding; rsp/rbp init LOUD; stable init -> movq %rax,%reg.
- c/src/expr_codegen.c: IDENT read — STABLE binds read the register.
- c/src/expr_emit_tail.c: plain assign — shadow store + stable movq;
  rsp/rbp LOUD; compound RMW and &bind LOUD (§3.10/S17).
- c/src/asm_gen.c: AsmOp form 4 (bind) in build_op (local loc reg or
  global bind; m/p/i/I/N/n/g constraints LOUD); bind-last placement
  for scratch binds; shadow write-back for non-stable local binds.
- c/src/asm_alloc.c: bind regs excluded from the pool.
- c/src/asm_subst.c: asm_fold SIZEOF arm (oracle _fold_const fallback).
- c/src/codegen_value.c, c/src/codegen_w20c.c: null-name guards in
  cg_loc_find / w20_frame_has.
- c/src/asm_tables.c: asm_reg_name null-reg guard (loud, not crash).

## Census after
- rc: {0: 341, 2: 324, -6: 7}; sha-ok 36; sha mismatch 305.
- asm-bound local class: 0 (was 13). rc 0 rose 335 -> 341 (6 streams
  fully compile; the other 7 now fail at the next stacked gaps:
  'i'-operand fold `1 << (bit & 7)` and a sema arithmetic shape —
  pre-existing, not asm-bound). sha-ok flat, same pattern as
  T11-pre15/pre14: newly compiling streams carry pre-existing
  sha divergences.

## Planted-bad RED
- cg_ice re-planted in the vardecl asm_bind arm -> block_bsg.c.i
  rc 2 ("asm-bound local (T7b)"). Restored -> rc 0.

## Verification
- make -C c all clean (no new warnings); c/build/test_main ->
  TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py: 159 passed,
  13 failed (786.84s). The 11-failure baseline of T11-pre15 is
  pre-existing: test_fold_ident_and_switch_controls and
  test_c_file_hygiene_400_cap (parser_decl_spec.c 406 lines, no
  reason line — untouched file) both verified failing on unmodified
  HEAD; test_c_engine_compiles_all_672_sealed_streams requires all
  672 rc0+sha and fails at HEAD too (335 rc0 then, 341 now).

## Hygiene (LOC)
- c/src/asm_gen.c 458 — reason: line added (ONE inline-asm emission
  pipeline, stages 1-8; bind form rides the same stages).
- c/src/codegen_stmt.c 649 / expr_codegen.c 612 / expr_emit_tail.c 645
  / codegen_tu.c 792 — PRE-EXISTING >600 with header reason lines
  (single-dispatch faces), unchanged in kind by this card.
- c/src/codegen.c 452 — reason: line added (ONE TU driver + prologue
  + bind-registry seam; bind helpers ride beside cg_loc_bind).
- c/src/asm_subst.c 251; c/src/asm_alloc.c 170; c/src/codegen_value.c
  348; c/include/blcc/codegen.h 282; c/include/blcc/asm_int.h 244.

VERIFY_EXIT=0
