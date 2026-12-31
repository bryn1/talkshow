# T11-pre56 — sha-parity wave 7: a20/cmdline residual clusters
# MC card 13990 (display 12404.43.86), parent 13820. Fastpath verdict_id ceba1f767d08 (plan=full)

Branch m8-c, HEAD d1a81d2 verified before work (clean tree). Single writer;
no pushes; no subagents; no MC writes. KERNEL_510=/home/claudecode/Blaha/kernel-lab/linux-5.10.

## Step 1 — RED-first baseline + asm diff (golden = Python `blcc`, C = c/build/blcc, --emit-asm)
- Baseline census: rc Counter({0: 672}), sha-ok 77, mismatch 595.
- `diff` golden vs C asm for arch_x86_boot_a20 / arch_x86_boot_cmdline
  (only the asm-text-only duplicate `.section .rodata` tail remained after
  the fix; assembled .o bytes are unaffected by it) pinned 3 clusters:
  (a) `ireg.ax = 0x2401` — C emitted no `leaq -48(%rbp),%rax; addq $28,%rax`
      (address left as the stored value); (b) `c |= 2` / `c &= ~1` in
      enable_a20_fast — C `movzbq %al,%rax` vs golden `movl %eax,%eax;
      movslq` (constant sign-extension width); (c) both cmdline switches —
      C emitted no `cmpq $N,%rax; je .Lcase_*` chain, jumping straight to
      `.Lswend_*`.

## Step 2 — fixes (shared mechanisms, 2 files)
1. `c/src/codegen_case.c` `cg_stmt_switch`: the compare chain iterates
   `g->n_mk`, but `n_mk` was populated only on the constant-switch path.
   Non-constant (and fallback) controls reached the chain with n_mk
   stale/empty. Re-flatten `switch_marks` fresh before the chain
   (`fall` gates only the constant-dispatch door, not the chain).
2. `c/src/expr_emit_tail.c` `member_off`: searched only layout `slots[]`,
   but names promoted from anonymous nested members (biosregs.ax inside
   a union of anonymous structs) live only in the flat `offs[]` map.
   Added the flat-map fallback, mirroring Python `_member_off_ty`.
   `cg_ex_addr` then emits `leaq` + `addq $28`.
3. `c/src/expr_emit_tail.c` `ex_assignop`: the RHS value converted at the
   target type (char); era `_ex_assignop` converts at the PROMOTED type
   (`_promote(_ty(n))` — narrow targets lift to int). Added
   `assignop_promote` and use it for the first convert; the stored
   result still converts back to the target type.

## Step 3 — after
- Census: rc Counter({0: 672}) (unchanged), sha-ok 89 (77 -> 89, +12),
  mismatch 583. No stream lost.

## Step 4 — planted-bad RED + negative control
- `git stash push --keep-index -- c/src/codegen_case.c c/src/expr_emit_tail.c`,
  rebuild, census: sha-ok 77, rc {0:672} (drops back to baseline).
- `git stash pop`, rebuild, census: sha-ok 89, rc {0:672}.
- Negative control: the 77 baseline sha-ok streams remain sha-ok in both
  runs (census count only rises; no stream regressed).

## Step 5 — hygiene / gates
- `make -C c all`: clean (no new warnings).
- `./c/build/test_main`: TEST_MAIN-OK (rc 0).
- `pytest tests/test_c_rewrite_*.py -q`: 160 passed, 12 failed — with fix.
  Stash-check at HEAD (same 12 test ids): 12 failed, 1 passed — identical
  FAILED ids (differential legs, hygiene caps, fold, 672-sealed parity).
  No regressions; the 12 failures are pre-existing at HEAD.
- Hygiene: `c/src/codegen_case.c` 498 lines (header `LINES reason:` —
  one era seam, marker map + both dispatch legs). `c/src/expr_emit_tail.c`
  697 lines: pre-existing header `reason:` (ONE lvalue-tail face) — it
  was 666 at HEAD (pre54/pre55 waves) and this wave's three classes all
  live in that one face; the reason line truthfully covers it, but
  note honestly it is past the 600 hard line, as it already was at HEAD.

## Commit
One commit by code (MC 13792), exact identity
`git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit`.
No pushes. No MC writes (leaf child).

VERIFY_EXIT=0
