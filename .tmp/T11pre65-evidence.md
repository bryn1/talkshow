# T11-pre65 — sha-parity wave 15 evidence

Branch m8-c, HEAD b436b7a verified before work (clean tree).

## Baseline (VERIFIED)
`PYTHONPATH=tests python3 .tmp/census_diag.py`:
rc Counter({0: 672}), sha-ok 140, sha mismatch 532.

## Step 1 survey
`.tmp/survey65.py` (adapted from survey64.py) — 40 stratified
mismatched streams, golden via `python3 -m blcc -c`, C via
`c/build/blcc -c`; first differing function by objdump. Histogram
(n=40): funcs-equal (data/symtab diff) 9 — dominant clean bucket —
FUNCSET 9, branch-label artifacts ~10 (normaliser noise, downstream
of instruction diffs), other first-diffs ~12. Full rows in
`.tmp/survey65.json`.

Dominant bucket root cause (VERIFIED by symtab diff on
drivers_base_bus, arch_x86_boot_compressed_cmdline, fs_anon_inodes):
identical disassembly and section sizes, only LOCAL static-local
symbol suffixes differ — golden `__func__.1`/`__key.2` vs C
`__func__.3`/`__key.4`. The oracle discards dead static definitions
BEFORE emission (inliner _inl_discard K1a/K1b live-closure), so
their static-local `name.N` numbers (minted at _stmt_vardecl) never
consume the counter. C compiled every static def and dropped dead
ones only in the post-emission _live_blocks fixpoint, shifting
survivors' suffixes. Python trace on drivers_base_bus: __func__->0
(dead), __func__->1, __key->2.

## Root cause / fix (one file, shared live-closure mechanism)
`c/src/codegen_tu.c` (+143 lines): `defs_live()` builds the
live-closure bitmap once (roots: non-static, used/alias,
address-taken = Ident VALUE mention per _g_addr, file-scope asm
mentions; edges from a single per-body walk), and dead static defs
are dead-marked and skipped in the emit loop — the C port of
Python's pre-emission _inl_discard. No second mechanism: the
existing _live_blocks fixpoint still runs unchanged. Edge matrix
is built in one pass per body (pairwise rescans measured too slow).

## After (VERIFIED)
- Census: rc Counter({0: 672}) (unchanged), sha-ok 140 -> 153
  (+13, no stream lost), sha mismatch 532 -> 519.
- Spot check: drivers_base_bus symtab now `__func__.1` / `__key.2`,
  matching golden.
- `make -C c all` clean (no warnings); `./c/build/test_main` ->
  TEST_MAIN-OK.

## Planted-bad RED (VERIFIED)
- `git stash push --keep-index`, rebuild, census: sha-ok 140,
  rc {0:672} (drops back to baseline). `git stash pop`, rebuild:
  sha-ok 153, rc {0:672}. Negative control: rc {0:672} and sha-ok
  streams are a superset in both runs (counts recorded).

## Hygiene / tests
- Changed file: `c/src/codegen_tu.c` 923 lines at HEAD -> 1066.
  PRE-EXISTING >600 size with a truthful `reason:` line at the head
  (T6b: one era compile() seam; splitting duplicates the mechanism).
  This change rides the same seam (+143 lines, no new file).
- `pytest tests/test_c_rewrite_*.py -q`: 160 passed, 12 failed —
  identical counts to the T11-pre64 baseline (160/12), so no new
  failure introduced; the 12 pre-existing failures (differential
  legs, hygiene caps, fold, 672-sealed parity) are unchanged.

VERIFY_EXIT=0
