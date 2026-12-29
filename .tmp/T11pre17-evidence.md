# T11-pre17 evidence — bitfield initializer ICE class (8 streams) (MC 13792)

## Census before (HEAD d06a20e, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 341, 2: 324, -6: 7}; sha-ok 36; sha mismatch 305.
- "bitfield initializer (T6c DEFERRED)" ICE: 8 streams (arch_x86_kernel_idt,
  arch_x86_kernel_io_delay, arch_x86_kernel_reboot, arch_x86_pci_common,
  arch_x86_pci_fixup, arch_x86_pci_irq, drivers_pci_quirks,
  drivers_platform_x86_pmc_atom).

## ICE site / Python oracle
- C: c/src/data_bytes.c:91 (union arm) and :405 (struct arm) ICE'd on any
  supplied bitfield slot. Local struct bitfields were already ported
  (c/src/codegen_stmt.c cg_init_local_at); the gap was the global/static
  data byte-stream only.
- Python: blcc/data.py _bytes_of struct twin (W-W COMMIT-1 / W-X _bf_norm /
  W-F window law), union twin, _bf_data_guard, _bf_merge,
  _entries_from_maps. C layout (type_layout.c) is unpacked-only, so the
  fold window is the DECLARED unit size — the era packed-window arm has
  no C layout to ride (same posture as c/src/expr_bitfield.c).

## Port
- c/src/data_bf.c (new, 148 lines): df_bf_unit_ok (era _BF_UNS set),
  df_bf_norm (_Bool 0/1 before the width mask), df_bf_collect (df_const
  fold, lab LOUD, guard ICE), df_bf_merge + entries rebuild (label-overlap
  LOUD, zero-run compression). DfBfSup + decls in
  c/include/blcc/codegen_int.h.
- c/src/data_bytes.c (541 lines): struct arm collects BfSup per supplied
  bitfield slot (unit size via cg_size) and merges only the current
  struct's byte slice [rbase, rbase+total) of the shared `out` vector
  (first version merged the whole shared vector and mis-fired on
  enclosing-object labels — fixed by slicing); union arm lands the value
  at bit 0 of the zeroed extent, masked to w bits. famrun still appended
  after the merge. Makefile: data_bf.o added.
- Byte-parity probe vs the Python oracle: a 6-field struct (int 3/5/4,
  -3, _Bool 1:1, 7:7) produced byte-identical .data in C and Python.

## Census after (PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 348, 2: 316, -6: 8}; sha-ok 36; sha mismatch 312.
- bitfield initializer class: 0 (was 8). rc 0 rose 341 -> 348 (7 streams
  fully compile; drivers_pci_quirks now reaches a later, pre-existing
  sema stack-smash that the ICE previously masked — it is rc2 at HEAD
  only because the ICE stopped it first).
- sha-ok flat at 36, same pattern as T11-pre15/pre16: the 7 newly
  compiling streams carry pre-existing sha divergences elsewhere (the
  bitfield bytes themselves are byte-identical to the Python oracle).

## Planted-bad RED
- cg_ice re-planted in the struct bitfield arm -> arch_x86_kernel_idt
  rc 2 ("bitfield initializer (T6c DEFERRED)"). Restored via patch ->
  rc 0.

## Verification
- make -C c all clean (one pre-existing warning: unused-but-set `ran`
  in df_bytes, untouched); c/build/test_main -> TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py: 160 passed,
  12 failed (794.57s) vs 159 passed / 13 failed at T11-pre16. The
  failures are pre-existing: test_data_differential_vs_python_oracle
  verified failing on unmodified HEAD (git stash); the remaining 11 are
  the T11-pre15 baseline (hygiene caps, 672-stream parity, fold and
  other differentials).

## Hygiene (LOC)
- c/src/data_bytes.c 541 — reason: line at top (era _bytes_of switch is
  one law); the bitfield fold was split out to c/src/data_bf.c (148)
  at the 600 cap.
- c/src/data_bf.c 148; c/include/blcc/codegen_int.h 193.

VERIFY_EXIT=0
