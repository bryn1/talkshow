# T11-pre63 evidence

## Baseline (VERIFIED)
Branch m8-c, HEAD 2f0bd43 verified before work. Census
`PYTHONPATH=tests python3 .tmp/census_diag.py`:
rc Counter({0: 672}), sha-ok 112, sha mismatch 560.

## Step 1 survey
`.tmp/survey63.py` — 40 stratified mismatched streams (prefix groups +
size extremes), golden regenerated via `python3 -m blcc -c`, C via
`c/build/blcc -c`; first differing *function* by objdump, then section
sub-bucket for funcs-equal rows. Histogram (n=40):
9 funcs-equal (data/symtab/reloc), 7 FUNCSET (extra/missing function),
4 `mov $IMM,%rax != lea (%rip),%rax`, 2 `mov ...,%rax != mov ...,%eax`,
rest scattered branch/frame first-diffs. Full rows in `.tmp/survey63.json`.

Dominant cluster (root-caused): the funcs-equal rows share one cause —
`.rodata` string-pool / label numbering follows C *compile order*,
not source order. Sub-bucket proof (`drivers_base_swnode`): disasm
identical, but `.rodata` strings appeared in hash/compile order
(`%s`, `node%d`, `software_node`, `software_nodes`, `(null)`, `/`)
vs golden first-use order (`(null)`, `/`, `%s`, `node%d`, ...), and
`.rela.*` offsets shifted accordingly. A second order bug compounded
it: C emitted rodata globals and anon compound-literal blocks before
the string pool; the oracle emits the string pool first, then rodata
globals, `.data`, data globals, anons.

## Root cause / fix (one file, shared TU-tail mechanism)
`c/src/codegen_tu.c` (923 lines):
1. Compile every definition in declaration order — TU-static and
   non-splicable static-inline candidates are compiled immediately
   (keep=0) instead of being deferred as placeholders to the
   `_live_blocks` fixpoint. The existing fixpoint still decides
   liveness by whole-word text scan, exactly as the oracle
   (`codegen_core.py`: all fnblocks compile in funcs order, then
   `_live_blocks` drops). Label/`.LC` mint order is now source order.
2. Tail reorder: string pool first (era `_str_order`), then rodata
   keeps, `.data`, data keeps, anon literals, custom sections, `.bss`.

## After (VERIFIED)
- Census: rc Counter({0: 672}) (unchanged), sha-ok 112 -> 123
  (+11, no stream lost). `drivers_base_swnode` disasm identical;
  residual 1-byte diff is a `"(null)"` double-NUL quirk in the
  oracle's string raw (recorded, out of scope this wave).
- `make -C c all` clean; `./c/build/test_main` -> TEST_MAIN-OK.

## Planted-bad RED (VERIFIED)
- `git stash push --keep-index`, rebuild, census: sha-ok 112,
  rc {0:672}. `git stash pop`, rebuild, census: sha-ok 123,
  rc {0:672}. Negative control: rc unchanged in both runs.

## Hygiene / tests
- Changed file: `c/src/codegen_tu.c` 923 lines (>600, no reason
  line) — PRE-EXISTING size (928 at HEAD); this change net -5
  lines. The `test_c_file_hygiene_400_cap` failure is pre-existing
  at HEAD (same failure set as T11-pre62 baseline).
- `pytest tests/test_c_rewrite_*.py -q`: 160 passed, 12 failed —
  identical counts to the T11-pre62 baseline at HEAD (160/12);
  no new failure introduced.

VERIFY_EXIT=0
