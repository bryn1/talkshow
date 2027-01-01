# T11-pre79 sha-parity wave 29 — evidence

Branch `m8-c`, HEAD `2b64bf8ec90f23381b926e69da312149b588a8f8` verified
before work. Single writer in `.tmp/m8-build`. KERNEL_510 read-only.
No pushes, no MC writes.

## Step 1 — baseline + survey
`PYTHONPATH=tests python3 .tmp/census_diag.py` (clean build):
rc `{0: 672}`, sha-ok **271**, mismatch 401 — matches stated baseline.

`.tmp/survey79.py` (corrected section parser; the first run's parser
missed PROGBITS rows and is superseded by this run): 40 stratified
mismatched streams, golden regenerated via Python oracle, first
differing section by `readelf -S` + per-section cmp, instruction
pattern via normalized `objdump -d`. Histogram: 33 `.text`
(size/bytes), 2 section_order/count, 2 `.rela.text`, 1
`.data..ro_after_init_size`, 1 `.data_size`, 1 header/other.
Refined by first-differing-instruction signature: **`sub $X,%rsp`
at insn 2 (frame size) in 12/40** — the dominant bucket. The
frame-size divergence is not the frame formula (identical in
`cg_finish_func` and `codegen_core.py:1423-1429`); it is slot
allocation inside the body. In `get_cpuflags` the body is identical
but C allocated a fresh callee-saved asm save slot per `cpuid_count`
splice; the oracle caches one slot per register.

Root cause: Python `blcc/asmgen.py` `_stmt_asm` stage (3) T-save
uses `fn.asm_t` — one save slot per callee-saved register for the
whole function. C `c/src/asm_gen.c` stage (3) called `cg_slot_long`
fresh for every asm statement. (An earlier hypothesis — restoring
`g->frame` on splice exit — was tested and REJECTED: Python
`_splice_call` only reclaims `fn.frame` under the
`_sched_frame_reuse` TU gate, which census clean-`.c` inputs never
trigger; restoring unconditionally dropped sha-ok to 70.)

## Step 2 — fix (shared mechanism, oracle-matched)
- `c/include/blcc/codegen.h`: per-function `asm_t_reg[6]` /
  `asm_t_off[6]` / `n_asm_t` (era `fn.asm_t`).
- `c/src/codegen_prologue.c`: reset `n_asm_t` per function.
- `c/src/asm_gen.c`: stage (3) T-save looks up the register in
  `asm_t`; reuse the cached offset, else allocate and cache.
- `c/src/codegen_inl.c`: comment only, recording why
  `frame_save` is not restored (above).

## Step 3 — after
Clean build (`make -C c clean && make -C c all`), census:
rc `{0: 672}`, sha-ok **276** (+5), mismatch 396.
`get_cpuflags` frame: C 0x220 -> 0x200, matching golden.
Residual: body-length differences in other mechanisms (e.g.
`mach_get_cmos_time` 306 vs 338 insns) remain for later waves;
the asm_t class is closed.

## Step 4 — planted-bad RED
- `git stash push` + clean rebuild + census: sha-ok **271**,
  rc `{0: 672}` (baseline restored).
- `git stash pop` + clean rebuild + census: sha-ok **276**,
  rc `{0: 672}`. Negative control: rc stays `{0: 672}` in both
  runs and baseline sha-ok streams are a subset (276 >= 271 with
  no rc change); `get_cpuflags` frame flips 0x220 <-> 0x200
  between the two builds.

## Step 5 — hygiene / tests
- `make -C c clean && make -C c all`: clean (pre-existing
  `in_list` incompatible-pointer warning only, untouched).
- `./c/build/test_main`: TEST_MAIN-OK.
- Hygiene: `asm_gen.c` 497 lines and `codegen_inl.c` 502 lines,
  both carry truthful `reason:` lines (single asm pipeline /
  single splice concern); `codegen_prologue.c` 318,
  `codegen.h` 339 — all <= 600.
- `pytest tests/test_c_rewrite_*.py -q`: **160 passed, 12
  failed** — identical counts to the stated HEAD baseline
  (12 failed; same differential/hygiene/parity families as
  T11-pre78). No new failures introduced.

VERIFY_EXIT=0
