# T11-pre38 evidence — internal assembler "asm: cannot encode <mnem>" class 5 -> 0

Base: HEAD e4856ce (branch m8-c). Single writer in /home/claudecode/Blaha/.tmp/m8-build.

## Census (PYTHONPATH=tests python3 .tmp/census_diag.py)
- Baseline (HEAD, .tmp/census-pre38-before.log): rc {0: 653, 2: 14, 3: 5},
  sha-ok 42, sha mismatch 611. rc-3 streams: arch_x86_kernel_cpu_bugs,
  mm_vmalloc (call), arch_x86_kernel_fpu_signal, arch_x86_mm_extable
  (frstor), arch_x86_kernel_fpu_core (fnsave).
- After fix (.tmp/census-pre38-after.log, clean rebuild): rc {0: 658,
  2: 14, 3: 0}, sha-ok 42, sha mismatch 616. The 5 streams are rc 0;
  they remain sha-mismatch (pre-existing encoding drift elsewhere in
  those huge TUs, not this class). No rc-3 stream remains.

## Root causes (instrumented first-failure capture)
- call: not a missing opcode. as_lookup_sym() capped at
  AS_MAX_SYMBOLS 8192; parse pre-creates a sym per identifier token
  in every insn/data line, so big TUs exhaust the table and eval of
  a new name (dump_stack, __compiletime_assert_283) fails -> rc 3.
  Raising the cap to 32768 also exposed AS_MAX_SYMBOLS-sized stack
  arrays in as_write_elf (4 x 32768 ints); converted to heap.
- frstor / fnsave: absent from every encode table. Added to
  as_encode_special: DD /4 (frstor) and DD /6 (fnsave), verified
  byte-identical to GNU as (`frstor (%rcx)` = dd 21, `fnsave (%rax)`
  = dd 30). First draft used DB /5 for frstor (that is FLDT) —
  caught by GAS comparison and corrected.

## Planted-bad RED (git stash -> clean rebuild -> unstash -> clean rebuild)
- Stashed at HEAD: arch_x86_kernel_fpu_core rc 3 `asm: cannot encode
  fnsave` (mm_vmalloc likewise rc 3 `cannot encode call`).
- Restored: both rc 0. (Incremental builds after stash toggles were
  stale and segfaulted; all RED/GREEN evidence above used clean
  rebuilds.)

## Negative control (fix in place)
- `frstor %rax` -> rc 3 `asm: cannot encode frstor`;
  `fnsave %rax` -> rc 3 `asm: cannot encode fnsave`;
  `frstor (%rax)` -> rc 0. Nonsense operand forms still fail cleanly.

## Verification
- `make -C c all` clean (-Wall -Wextra, build=0, clean rebuild).
- `./c/build/test_main` = TEST_MAIN-OK.
- `pytest tests/test_c_rewrite_*.py -q`: 12 failed / 160 passed.
  Stash-check at HEAD (clean rebuild): also 12 failed / 160 passed,
  `diff` of the sorted FAILED lists = FAILED_SET_IDENTICAL — all 12
  pre-existing at HEAD (differential oracle, hygiene caps, parity).
- Hygiene: c/include/blcc/asm_int.h 246 lines, c/src/asm/as_encode_rare.c
  340, c/src/asm/as_obj.c 303 — all <= 400, no reason lines needed.

VERIFY_EXIT=0
