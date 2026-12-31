# T11-pre64 — sha-parity wave 14 evidence

Branch m8-c, HEAD 86a50bc verified before work (clean tree).

## Baseline (VERIFIED)
`PYTHONPATH=tests python3 .tmp/census_diag.py`:
rc Counter({0: 672}), sha-ok 123, sha mismatch 549.

## Step 1 survey
`.tmp/survey64.py` (adapted from survey63.py) — 40 stratified
mismatched streams, golden via `python3 -m blcc -c`, C via
`c/build/blcc -c`; first differing function by objdump. Histogram
(n=40): FUNCSET 8, funcs-equal (data/symtab) 7,
`mov $IMM,%rax != lea (%rip),%rax` 7 (5 negative-displacement,
2 positive), fn-count-diff 2, other first-diffs 16 (branch-label
numbering artifacts of the survey normaliser, downstream of
instruction diffs). Full rows in `.tmp/survey64.json`.

Dominant clear bucket: bare function designator — C emitted
`lea fn(%rip),%rax`, golden emits `movq $fn,%rax`
(R_X86_64_32S, disassembles as `mov $0x0,%rax` pre-link).
Proof: arch_x86_kernel_cpu_aperfmperf `smp_call_function_single(...,
aperfmperf_snapshot_khz, ...)`, drivers_base_attribute_container
`klist_init(..., internal_container_klist_get, ...)`.

## Root cause / fix (one file, shared ident mechanism)
`c/src/expr_codegen.c` (786 lines at HEAD; +1 net): the bare-ident
`cg_sig_get` arm now emits `movq $%s, %%rax`, matching the oracle
`blcc/expr_codegen/expr_emitter.py` `_ex_ident` sigs arm. The
`&fn` path (`expr_emit_tail.c`) already used `movq $fn`; only the
bare-identifier designator diverged.

## After (VERIFIED)
- Census: rc Counter({0: 672}) (unchanged), sha-ok 123 -> 140
  (+17, no stream lost), sha mismatch 549 -> 532.
- `make -C c all` clean; `./c/build/test_main` -> TEST_MAIN-OK.

## Planted-bad RED (VERIFIED)
- `git stash push --keep-index`, rebuild, census: sha-ok 123,
  rc {0:672}. `git stash pop`, rebuild, census: sha-ok 140,
  rc {0:672}. Negative control: rc {0:672} and the 123 baseline
  sha-ok streams are a subset in both runs (counts recorded).

## Hygiene / tests
- Changed file: `c/src/expr_codegen.c` 787 lines (>600) —
  PRE-EXISTING size (786 at HEAD); this change net +1 line.
  Same pre-existing hygiene-cap failures as baseline.
- `pytest tests/test_c_rewrite_*.py -q`: 160 passed, 12 failed —
  identical counts to the T11-pre63 baseline at HEAD (160/12),
  so no new failure introduced; the 12 pre-existing failures are
  unchanged in count.

VERIFY_EXIT=0
