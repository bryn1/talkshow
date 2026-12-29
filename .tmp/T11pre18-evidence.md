# T11-pre18 evidence — cg_fmt spec ICE class (5 streams) (MC 13792)

## Census before (HEAD e6ccd3e, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 348, 2: 316, -6: 8}; sha-ok 36; sha mismatch 312.
- "cg_fmt spec" ICE: 5 streams (arch_x86_kernel_apic_io_apic,
  drivers_base_devtmpfs, fs_fs_context + 2 more in the class bucket).

## ICE site / Python oracle
- C: c/src/codegen.c cg_fmt (arena printf) accepted only %s/%ld/%% and
  ICE'd on any other spec. Call sites in c/src/codegen_stmt.c used
  %d (shlq/shrq $%d, movq $%d) and %lld (andq $%lld, %%rax).
- Python: blcc/codegen/codegen_core.py and blcc/expr_codegen/
  expr_emitter.py emit the same decimal immediates via .format(...)
  — no width/hex forms ride cg_fmt. Port = decimal of the promoted
  argument, nothing more.

## Port
- c/src/codegen.c: cg_dec() decimal helper (sign + reversed digits);
  cg_fmt %d (int), %ld (long), %lld (long long) all route through it;
  second-pass advance handles %d=1, %ld=2, %lld=3. No call-site
  changes — the 4 %d and 1 %lld sites already passed the right types.

## Census after (PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 349, 2: 315, -6: 8}; sha-ok 36; sha mismatch 313.
- cg_fmt spec class: 0 (was 5). rc 0 rose 348 -> 349 (drivers_base_devtmpfs
  now compiles; the other 4 streams reach pre-existing sema errors the
  ICE previously masked — e.g. fs_fs_context __va_list_tag, apic_io_apic
  arithmetic on a non-numeric type). sha-ok flat at 36, same pattern as
  T11-pre15/pre16/pre17: the newly compiling stream carries a
  pre-existing sha divergence elsewhere.

## Planted-bad RED
- git stash of the cg_fmt port -> drivers_base_devtmpfs rc 2
  ("ICE: codegen T6a: shape not ported: cg_fmt spec"). Stash pop +
  rebuild -> rc 0.

## Verification
- make -C c all clean; c/build/test_main -> TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py: 160 passed,
  12 failed (797.77s) — identical to the T11-pre17 baseline (160/12):
  hygiene caps, 672-stream parity, fold and oracle differentials,
  pre-existing.

## Hygiene (LOC)
- c/src/codegen.c 465 — reason: line at top (ONE TU driver + prologue +
  bind-registry seam; the §4.9 arena printf rides beside its caller).
- c/src/codegen_stmt.c 649 (unchanged; pre-existing reason-lined law).

VERIFY_EXIT=0
