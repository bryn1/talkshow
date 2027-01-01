# T11-pre74 sha-parity wave 24 — evidence

Branch `m8-c`, HEAD before: `d5994b7` (T11-pre73). No pushes, no MC writes.
Single writer in `.tmp/m8-build`. KERNEL_510 read-only.

## Step 1 — RED-first + SURVEY

Baseline census (`.tmp/census_diag.py`, PYTHONPATH=tests): rc `{0: 672}`,
sha-ok **235**, mismatch 437 — matches stated baseline.

40-stream stratified first-difference survey (`.tmp/survey74.py` + fn
analysis `.tmp/survey74_fn.py`, golden via `python3 -m blcc -c`, C via
`c/build/blcc -c`): 31 fn-diff, 3 fn-len, 1 missing-in-C, 5 all-named-fns-match.
First-divergence histogram (normalized, immediates masked) was dominated by
deep-in-function `mov $#, %rax` vs `mov -#(%rbp), %rax` and frame-size
`sub $IMM, %rsp` drift — both emergent from earlier per-function deltas
(padding/alignment drift masks the true first cause). Tractable root cause
isolated via minimal repros: **designated bitfield initializer inside a
union** (`union entry_union eu = { .entry.mask = 1 }`, arch_x86_kernel_apic_io_apic).

## Root cause (shared mechanism, `c/src/codegen_stmt.c` `cg_init_local_at`)

Three defects in the struct-init bitfield arm:
1. `andq $-mask` — arithmetic negation instead of bitwise `~mask`
   (mask=1 gave `andq $-1` = no-op; oracle uses signed/`movabsq` keep-mask).
2. The bitfield unit word was never zero-filled before the read-modify-write
   (gap/ZERO_FILL zeroing stops at the slot's byte offset, not the unit word).
3. Shifted value rode a `cg_t` stack temp instead of `%rcx` (oracle law).

Fix: zero the unit word once on first use (`placed` tracks unit end);
`~mask` with oracle's int32/`movabsq` keep encoding; `%rcx` hold.
Minimal repro (`/tmp/t2.c`, union designated bitfield init): byte-differed
before, **byte-identical** after.

## Census before/after

- HEAD: rc `{0: 672}`, sha-ok **235**, mismatch 437
- After fix: rc `{0: 672}`, sha-ok **235**, mismatch 437
- Flip diff: fixed [], regressed []. **Census-neutral**: bitfield-union
  designated inits are rare in the 672 and most such streams carry other
  (inlining/padding) divergences, so this wave's fix does not move the
  headline count. Reported honestly — no material rise claimed.

## Planted-bad RED

`git stash push --keep-index`, rebuild: repro differs (byte 41) — RED.
`git stash pop`, rebuild: repro byte-identical, TEST_MAIN-OK.
Negative control: full census rc `{0: 672}` and sha-ok 235 in both runs.

## Gates

- `make -C c all`: clean (no new warnings).
- `./c/build/test_main TEST_MAIN-OK`: PASS.
- `python3 -m pytest tests/test_c_rewrite_*.py -q`: **12 failed, 160 passed**
  — identical count to the stated HEAD baseline (12). Failures are the
  pre-existing set (hygiene caps on pre-existing >600-line files incl.
  `codegen_stmt.c` 713->731 lines with its pre-existing reason line, plus
  differential/parity tests failing at HEAD); not claimed as 0.

## Hygiene

`c/src/codegen_stmt.c` 731 lines: pre-existing single-dispatch face with a
truthful `reason:` header (713 at HEAD). No new file created; fix confined
to the existing init walk.

VERIFY_EXIT=0
