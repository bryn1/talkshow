# T11-pre52 — sha-parity wave 3 evidence

Branch m8-c, HEAD 05394be6e0fd88911e47449a46f56723bee48899 verified before work (clean tree).

## Baseline (RED)
`PYTHONPATH=tests python3 .tmp/census_diag.py` (c/build/blcc built):
- rc: Counter({0: 672})
- sha-ok: 63 / 672, sha mismatch 609

## Step 1 survey (mandatory)
`.tmp/survey52.py` — 40 stratified mismatched streams (prefix groups boot/kernel/
drivers/fs/init/block/... + size extremes), golden regenerated via
`python3 -m blcc -c` (Python oracle), C via `c/build/blcc -c`; first
differing section by `readelf -S` sizes/offsets then per-section cmp.
Histogram (n=40): 39 first-diff in `.symtab` (size or bytes — e.g.
`drivers_pci_rom.c.i .symtab_size:336 vs 360`, extra UND
`__compiletime_assert_219`), 1 header/other. Pre-symtab sections
matched on the sampled set by construction of the first-diff walk
except where a second cluster (frame layout, e.g. arch_x86_boot_a20)
also diverges. Dominant bucket: `.symtab`, root-caused below.
Full histogram in `.tmp/survey52.json`.

## Root cause
Python `_asm_const` delegates to `TypeMap._fold_const` (arithmetic,
comparisons, sizeof/alignof, enums, casts, `__builtin_*` folds) and
`cg_if`/`cg_while`/`cg_do`/`cg_for` fold constant conditions, dropping
the dead arm with its symbol reference (WHG-B dead-branch fold).
C `cg_asm_const` answered INT_LIT only, so `if (!(sizeof-chain))`
assert guards emitted a runtime test + `__compiletime_assert_N` call
the oracle folds away — extra .symtab entry + .text bytes.

## Fix (shared mechanism, control folds only)
- `c/src/codegen_fold.c`: new `cg_asm_const_fold(g, n, k)` — rides the
  already-ported parse fold kernel `blcc_fold_truthy(g->fp, ...)`
  (parse_fold_num.c), plus a codegen-side `fold_expr` arm for
  sizeof/alignof of deref/Select expressions via `cg_expr_ty`/
  `cg_size`/`blcc_ty_align` (parse kernel cannot answer those), then
  INT_LIT fallback. `cg_asm_const` unchanged (INT_LIT only).
- `c/src/codegen_tail.c` (cg_if/cg_while/cg_do/cg_for) and
  `c/src/codegen_stmt.c` (ends_unconditional): use `cg_asm_const_fold`.
  Switch/builtin/asm callers deliberately keep `cg_asm_const`:
  extending the switch door first produced 106 ICEs (case-marker
  `imm` ported against the INT_LIT law).

## After
- rc: Counter({0: 672}) (unchanged)
- sha-ok: 70 / 672 (baseline 63 -> 70; +7, no stream lost)

## Planted-bad RED
- `git stash push --keep-index`, rebuild, census: sha-ok 63, rc {0:672}
  (drops back to baseline). `git stash pop`, rebuild, census: sha-ok 70,
  rc {0:672}. Negative control: baseline sha-ok streams stay sha-ok in
  both runs (census rc/sha counts recorded above).

## Hygiene / tests
- `make -C c all`: clean, no new warnings.
- `./c/build/test_main`: TEST_MAIN-OK.
- Changed files: c/src/codegen_fold.c 274 lines, codegen_tail.c,
  codegen_stmt.c, codegen_int.h — all <=400 lines.
- `pytest tests/test_c_rewrite_*.py -q`: 160 passed, 12 failed —
  identical counts to the T11-pre51 baseline at HEAD (160 passed,
  12 failed), so no new failure introduced; the 12 pre-existing
  failures (differential legs, hygiene caps, fold, 672-sealed parity)
  are unchanged in count. Log: .tmp/pre52-pytest-after.log.

## Honest limitation
The `drivers_pci_rom` assert-219 guard still does not fold: its
condition uses `__builtin_constant_p` over `_const_loc`-style
just-assigned constants inside a stmt-expr — the Python W20
const-prop map C does not have. That, plus the arch_x86_boot_a20
frame-layout cluster, remains for a follow-up wave; this wave fixes
the sizeof/arithmetic constant-condition class (+7).

VERIFY_EXIT=0
