# T9 Evidence — internal assembler (MC 13792 phase 2, card 13869)

Date: 2026-12-27. Worktree: /home/claudecode/Blaha/.tmp/m8-build (branch m8-c).
Baseline (previous checkpoint): 254/672 sha-equal. This session: **424/672**,
0 rc failures (all 672 assemble).

## What landed this session
- Fixed all 9 rc=3 failures: `lsl` (0F 03), `tpause` (66 0F AE /7), `push $imm`
  (0x68/0x6A, same-section numeric refs), index-register mem with space after
  comma (`(%esi, %ecx)`), `fsubp` 2-operand (%st(n) parsing), `verw` mem form
  (0F 00 /5), `ljmpl`/`lcall *mem` (FF /5,/3), `iretq`/`vmxoff`/`vmxon`.
- Symtab/strtab metadata: rela sections sorted by offset; `call` cross-section
  → PC32 not PLT32; shstrtab pass 2 shortest-entry rule (was 312 → 382).
- Encoding families: `%dbN` debug registers; CR/DR 0F 20/21/22/23 direction;
  segment↔reg moves (8C/8E); `fldl` mem form DD /0; `out` imm-port E6/E7;
  `wbinvd` without lock prefix; `fxsaveq`/`fxrstorq` REX.W via mnem; shift
  66-prefix for defw==2; ALU 0x83 imm 66-prefix; `lar` 0F 02; `str`/`sldt`
  0F 00; `stgi` 0F 01 DC, `clgi` 0F 01 CC; `xsetbv` D1 / `xgetbv` D0.
- `.byte ,0` empty field emits 0 (amd_uncore .rodata).
- Restored the pre-existing T7b inline-asm face (AsmCI/AsmOp) into
  c/include/blcc/asm_int.h so `make -C c all` builds from clean.

## Test gate
- tests/test_c_rewrite_assembler.py: builds via `make -C c all`, assembles
  every status-0 manifest row (672) with c/build/blcc-as under a PATH stub
  asserting no `as`/`ld`/`gcc`/`cc` invocation, requires sha == manifest col 4.
- Result: **FAILS at 424/672 sha-equal** (248 remaining). The remaining
  failures are branch-relaxation layout offsets (HDR/CONTENT, ~42 files) and
  symtab/strtab suffix-dedup choice (~191 META files; shortest-entry heuristic
  scores best of tested rules: first/last/longest/creation-order/hash-bucket).
- `make -C c test`: TEST_MAIN-OK (from clean rebuild).

## Remaining work (not done)
- 672/672 sha-faithful: branch relaxation Phase A/B fixpoint and GNU as's
  strtab suffix-resolution rule are the two open families.
- VERIFY_EXIT=0 is NOT claimed: the gate is red at 424/672.
