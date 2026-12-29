# T11-pre12 evidence — bitfield member ICE class (50 streams) (MC 13792)

## Census before (HEAD 9bda4a9, clean stash, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {2: 376, 0: 289, -6: 7}; sha-ok 36; sha mismatch 253.
- bitfield member ICE ("bitfield member (T7a deferred)", c/src/expr_emit_tail.c
  member_off): 50 streams — arch_x86_boot_compressed_idt_64.c.i,
  arch_x86_events_amd_ibs.c.i, arch_x86_events_intel_bts.c.i,
  arch_x86_events_intel_ds.c.i, arch_x86_events_intel_pt.c.i, ... (full
  list in .tmp/T11pre12-bitfield-before.txt).

## ICE site / Python oracle
- C: member_off() ICE on is_bit slots; ex_assign/ex_assignop/ex_incdec had
  no bitfield arms; ex_access fell through to cg_ex_addr.
- Python: blcc/expr_codegen/expr_emitter.py _ex_bitfield (unpacked shift
  law), _bf_store (unit RMW, _bf_mem offset in the memory operand),
  _bf_assignop, _bf_incdec, _bf_field_at_base; descriptor
  (unit_byte, bit, width, unit_name) from type_map._bitfield.
  C layout (type_layout.c) is unpacked-only (packed=False), so the
  port is the unpacked arms; int128-unit stays LOUD via cg_ice.

## Port
- c/src/expr_bitfield.c (246 lines, new): cg_bf_find/cg_bf_probe from
  layout slots, cg_bf_read, cg_bf_assign, cg_bf_assignop, cg_bf_incdec
  — shift/RMW laws byte-mirrored from the Python oracle.
- c/src/expr_emit_tail.c: bitfield dispatch in ex_assign / ex_assignop /
  ex_incdec; ex_access split to c/src/expr_tail_access.c (30 lines)
  to keep expr_emit_tail.c <=600 (595).
- c/Makefile, c/include/blcc/codegen_int.h: wiring.
- Probe: /tmp/bf4.c (dot/arrow, signed/unsigned/_Bool/long long,
  assign/assignop/incdec, read) — asm byte-identical to the Python
  oracle except pre-existing non-bitfield diffs (binary-add addressing,
  .rodata); runtime exit 25 == gcc.

## Census after
- rc: {2: 363, 0: 302, -6: 7}; sha-ok 36; sha mismatch 266.
- bitfield member ICE: 0 (was 50). rc 0 rose 289 -> 302.
- sha-ok flat: the 13 newly rc-0 streams carry pre-existing non-bitfield
  divergences (e.g. arch_x86_kernel_apic_vector: rep stosb zero-fill
  vs call memset, convert idioms) — verified by asm diff vs the Python
  oracle; not bitfield emission.

## Planted-bad RED (.tmp/T11pre12-planted-red.log)
- cg_ice planted in cg_bf_assign -> compile fails rc 2 (RED).
  Restored -> bf2 compiles rc 0 (GREEN).

## Verification
- make -C c all clean; c/build/test_main -> TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py:
  162 passed, 10 failed — identical to the T11-pre11 baseline
  (pre-existing hygiene/parity failures on untouched files).

## Hygiene (LOC)
- c/src/expr_bitfield.c 246; c/src/expr_tail_access.c 30;
  c/src/expr_emit_tail.c 595 (reason line, single lvalue-tail face);
  c/src/expr_codegen.c 600 (existing reason line).

VERIFY_EXIT=0
