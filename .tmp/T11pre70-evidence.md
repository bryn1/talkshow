# T11-pre70 — sha-parity wave 20: first-difference survey + address-taken fix

Card 14004 (display 12404.43.100), parent 13820. Branch m8-c, HEAD verified
6420343, clean tree. KERNEL_510=/home/claudecode/Blaha/kernel-lab/linux-5.10.
Baseline census (verified this session, `PYTHONPATH=tests python3
.tmp/census_diag.py`): rc {0: 672}, sha-ok 180, sha mismatch 492.

## Step 1 — Survey (RED-first)

Method: `.tmp/survey19.py` (pre69 method) over a stratified sample of 40
sha-mismatch streams from `.tmp/census_diag.json`, golden regenerated with
the Python oracle (`python -m blcc`) and C `c/build/blcc`; first differing
section by `readelf -S` (type,size), then first divergent `objdump -d` line.
Detail: `.tmp/survey19/detail.json`.

Histogram (40): .text 36, sections-match-but-sha-differs 1, .bss 1,
.data 1, .rodata 1. First divergent line is `sub $X,%rsp` (frame size) in
25/40 — but per-function inspection showed the frame diff is a symptom:
function inventories differ (e.g. drivers_clk_clk-gpio: oracle emits
`of_clk_hw_simple_get`, C does not; fs_xattr: C emits uid_valid/gid_valid/
__kuid_val/__kgid_val, oracle does not). Dominant bucket: static-inline
emission/splice law for ADDRESS-TAKEN definitions.

## Step 2 — Root cause + fix

Oracle `blcc/inliner/inliner_mixin.py`: a def whose name is address-taken
(`_inl_addr_names`) is excluded from `_inl_map` — never spliced, emitted
standalone. C's `defs_live` computed `taken[]` but used it only for
liveness; the ik==2 defer-skip in `codegen_tu.c` and `cg_inl_splice`
ignored it, so taken defs were spliced everywhere and their standalone
copy dropped (or vice versa via `_live_blocks` word-match revival).

Fix (shared mechanism, 3 files, +25/-3):
- `c/src/codegen_tu.c`: `defs_live` marks taken defs with imm bit 21;
  ik==2 defer-skip excludes taken defs; `defs_scan` no longer treats
  type/declarator subtrees as value uses (VAR_DECL scans init only;
  STRUCT_DECL/ENUM_DECL/TYPEDEF_DECL skipped) — struct field names
  (`u16 gs, fs`) were falsely marking same-named functions taken.
- `c/src/codegen_inl.c`: `cg_inl_splice` refuses taken defs.
- `c/src/codegen_call.c`: the splicable-but-not-spliced ICE gate
  excludes taken defs (they now become real calls).

First attempt (taken mark only) regressed 180→174 (fs/gs revival via
asm-text word match); the defs_scan type fix restored and exceeded it.

## Step 3 — Census after

rc {0: 672} (unchanged), sha-ok 184 (baseline 180 → +4), mismatch 488.
Gained: arch_x86_events_intel_p6, arch_x86_kernel_pci-swiotlb,
drivers_clk_clk-devres, drivers_rtc_lib. Lost: none.

## Step 4 — Planted-bad RED

`git stash push --keep-index`, rebuild, census: rc {0: 672}, sha-ok 180,
mismatch 492 (drops back to baseline). `git stash pop`, rebuild, census:
rc {0: 672}, sha-ok 184. Negative control: arch_x86_boot_a20.c.i sha-ok
in both runs.

## Step 5 — Hygiene / gates

`make -C c all`: clean (one pre-existing warning at codegen_tu.c:344
`generic_only_scan` bare return — present at HEAD too, verified by
stash rebuild). `./c/build/test_main`: TEST_MAIN-OK.
Touched files carry pre-existing `LINES reason` / header reasons:
codegen_tu.c 1125 (T6b reason, pre-dates this wave), codegen_inl.c 467,
codegen_call.c 507 — all <=600 with truthful pre-existing reasons.
Full rewrite set `pytest tests/test_c_rewrite_*.py -q`: 12 failed,
160 passed — all 12 re-run at HEAD (clean stash): 12 failed —
PRE-EXISTING, none introduced by this change. (Pre69 baseline was
11 failed on its second run, 12 on its first; the 12 here match HEAD.)

VERIFY_EXIT=0
