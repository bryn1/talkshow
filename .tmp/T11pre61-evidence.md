# T11-pre61 — sha-parity wave 11: first-difference survey + const-stub condition fold. MC card 13995 (display 12404.43.91), parent 13820. Fastpath verdict_id 050dd208bdf7 (plan=full)

Branch m8-c, HEAD e173460 verified before work (clean tree). Single writer in /home/claudecode/Blaha/.tmp/m8-build; no pushes; no subagent/workflow spawns; no MC writes. KERNEL_510=/home/claudecode/Blaha/kernel-lab/linux-5.10.

## Step 1 — baseline + survey
- Baseline census (PYTHONPATH=tests python3 .tmp/census_diag.py): rc Counter({0: 672}), sha-ok 104, mismatch 568 (matches stated baseline).
- `.tmp/survey61.py` (adapted from survey59.py, 40 stratified mismatched streams, golden regenerated via python -m blcc, first-differing section by readelf/cmp, first divergent instruction via objdump -d). Histogram (n=40): 31 first-diff in `.text` (29 with C frame larger, first diff `sub IMM,%rsp` in 21), 5 section_order/count, 1 .data..ro_after_init, 1 .init.text, 1 .rela.text, 1 .data. Full log: .tmp/pre61-survey.log, .tmp/survey61.json.
- Dominant bucket: `.text` — C emits runtime code for guards the Python oracle folds away (extra frame slots + dead-arm code). Pinned on fs_anon_inodes.c.i:anon_inode_getfile — `if (fops->owner && !try_module_get(fops->owner))` where `try_module_get` is a TU-static `return true;` stub. Python folds the whole guard to 0 (W19 CL-5 const-stub call fold + W20b D3b `X && 0` identity); C emitted the full runtime test. Frame 0x70 vs 0x80, 31 extra instructions.

## Step 2 — fix (c/src/codegen_fold.c only, the shared fold_expr evaluator)
- Const-stub CALL fold (era TypeMap._fold_const CL-5): static fn, has body, no weak/asm_bind, depth cap 6, whole body a single `return <closed const>;` with no param name in the returned expression. Scans the sig table for the body-bearing definition (cg_sig_get returns the prototype first).
- `&&`/`||` short-circuit constant-side identity (era W20b D3b): folded left side answers without folding the right; folded right side answers only when the left is effect-free (new fold_impure walk: CALL/ASSIGN/ASSIGN_OP/INCDEC/ASM_STMT/STMT_EXPR/LABEL_ADDR/COMPOUND_LIT). Each side folded ONCE (first version re-folded subtrees per level — exponential on nested `&&` chains, 26 census timeouts; fixed before final census).
- `__builtin_constant_p` arm (era W20d D-E2b): 1 iff the operand folds here, else 0. Conservative: narrower than the oracle's full _fold_const, never answers a wrong value.
- Effect: anon_inode_getfile now byte-identical to golden (all 5 functions match; residual in that stream is an unrelated .rodata string-order diff).

## Step 3 — census after
- rc Counter({0: 672}) (unchanged), sha-ok 110, mismatch 562 (baseline 104 → 110, +6, no stream lost; first run with the exponential-fold bug showed 109 with 26 timeouts — hang fixed, re-ran clean). Negative control: baseline sha-ok streams stay sha-ok (counts only improve 104→110 with rc unchanged).
- Honest scope: the dominant .text bucket is heterogeneous; the const-stub family is one sub-cluster (+6). The next-largest sub-cluster (drivers_pci_rom / min() assert guards) still does not fold — its `sizeof(stmt-expr local)` arm does not answer in fold_sizeof. Not claimed.

## Step 4 — planted-bad RED
- `git stash push -- c/src/codegen_fold.c`, rebuild, census: rc {0:672}, sha-ok 104 (drops back to baseline, .tmp/pre61-census-stash.log). `git stash pop`, rebuild: sha-ok 110 (census-after2, same code as final; final build re-verified after reason-line addition).

## Step 5 — hygiene / gates
- make -C c all: clean (exit 0). ./c/build/test_main: TEST_MAIN-OK.
- c/src/codegen_fold.c: 411 lines — >400, under the 600 hard limit, carries a truthful one-law `reason:` in its header (single fold_expr_d evaluator; splitting would duplicate the fold law). No new files.
- Full rewrite set `pytest tests/test_c_rewrite_*.py -q`: 12 failed, 160 passed (930s). Identical counts to the HEAD baseline recorded in T11pre60-evidence.md (12 failed, 160 passed at e173460's parent 33ce2e5) — no new failure introduced; the 12 are the same differential/hygiene-cap family. Recorded honestly: not 0 failed.

## Step 6 — commit
- ONE commit by code (MC 13792), identity via -c flags only.

VERIFY_EXIT=0
