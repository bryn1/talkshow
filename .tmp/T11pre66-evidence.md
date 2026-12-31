# T11-pre66 — sha-parity wave 16 evidence

Branch m8-c, HEAD c072fb6 verified before work (clean tree).

## Baseline (VERIFIED)
`PYTHONPATH=tests python3 .tmp/census_diag.py`:
rc Counter({0: 672}), sha-ok 153, sha mismatch 519.

## Step 1 survey
`.tmp/survey66.py` (adapted from survey65.py) — 40 stratified
mismatched streams, golden via `python3 -m blcc -c`, C via
`c/build/blcc -c`; first differing instruction by objdump. Raw
histogram (n=40) is dominated by jump-target artifacts from the
normaliser (hex letters surviving digit-stripping) and by
`funcs-equal (data/symtab diff)` (6) / FUNCSET (5). Concrete
first-diff inspection (section sizes, nm symbol sets, side-by-side
disasm) isolated the dominant *shared-mechanism* bucket:
INT_LIT-only constant doors where the Python oracle folds
`sizeof(...)` controls:
- C emits the full compare chain + `__bad_size_call_parameter` /
  `__xadd_wrong_size` / `__compiletime_assert_N` calls for
  `switch (sizeof(*p))` width families that the oracle folds to
  the matching arm only (e.g. drivers_tty_tty_port, block_ioprio).
- C loads the mem* size from a stack slot (`mov 0x18(%rsp),%rcx`)
  where the oracle materialises the folded `sizeof` immediate
  (`mov $0x130,%ecx`, tty_port_init).

## Root cause / fix (shared fold door, 3 files, +5/-4 lines)
`cg_asm_const` answered INT_LIT only; `cg_asm_const_fold`
(pre52) rides the parse fold kernel + sizeof-aware fold_expr.
Pointed the two remaining INT_LIT-only doors at it, matching
the oracle's `_asm_const`:
- `c/src/codegen_case.c:379` — switch constant dispatch.
- `c/src/codegen_call_builtin.c:341,350` — mem* size / fill
  constant doors (chunk path + `mem_count` immediate path).
Comment in `c/src/codegen_fold.c` updated to record the switch
door rides the fold.

## After (VERIFIED)
- Census: rc Counter({0: 672}) (unchanged), sha-ok 153 -> 168
  (+15, no stream lost), sha mismatch 519 -> 504.
- Spot check: drivers_tty_tty_port / block_ioprio C output now
  has 0 `__bad_size_call_parameter` / `__xadd_wrong_size` symbols
  (was 2-3 per stream); tty_port_init now materialises
  `mov $0x130,%ecx`. (These streams still mismatch on residual
  frame-layout diffs — honest residual, see below.)
- `make -C c all` clean (no warnings); `./c/build/test_main` ->
  TEST_MAIN-OK.

## Planted-bad RED (VERIFIED)
- `git stash push --keep-index`, rebuild, census: sha-ok 153,
  rc {0:672} (drops back to baseline). `git stash pop`, rebuild,
  census: sha-ok 168, rc {0:672}. Negative control: ok-set
  diff stash vs fix = 0 streams lost (153 ⊆ 168).

## Hygiene / tests
- Changed files: codegen_case.c 498, codegen_fold.c 412,
  codegen_call_builtin.c 469 lines — ALL already >400 at HEAD
  (498/411/469); fold carries a truthful `reason:` line
  (single condition-fold evaluator). All <=600. This wave adds
  5 lines total, no new file.
- `pytest tests/test_c_rewrite_*.py -q`: 160 passed, 12 failed
  — identical counts to the T11-pre65 baseline (160/12), so no
  new failure introduced. The 12 pre-existing failures
  (differential legs, hygiene caps on already-oversized HEAD
  files, fold, 672-sealed parity) are unchanged in count.
  Hygiene pre-existing verified by HEAD line counts above.

## Honest residual
Residual first-diffs after the fix include frame-size/local
allocation differences (e.g. tty_port_init `sub $0xb0` vs
`$0xa0`) and funcs-equal data/symtab diffs — next wave's bucket.

VERIFY_EXIT=0
