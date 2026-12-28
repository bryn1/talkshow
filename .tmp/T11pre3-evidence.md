# T11-pre3 W-R asm-goto %l[] per-site label mint — evidence (MC 13792)

Worktree: /home/claudecode/Blaha/.tmp/m8-build, branch m8-c, base 940d565 (T11-pre2). Single writer, no pushes.

## Census (PYTHONPATH=tests python3 .tmp/census_diag.py)
Before: rc Counter({2: 581, 0: 84, -6: 7}), sha-ok 29, inline-splice ICE 45.
After:  rc Counter({2: 574, 0: 91, -6: 7}), sha-ok 29, inline-splice ICE 0.
inline-splice class drops to 0; rc 0 rises 84 -> 91. sha-ok flat at 29:
the newly rc-0 streams are sha-mismatches on other (pre-existing)
codegen faces; the census is not green and this card does not claim it.

## What landed
- c/src/codegen_inl.c: W-R flat-label law (inl_goto_ok / inl_collect_gnames):
  all Label defs direct top-level kids, def set == asm-goto target set,
  asm-goto with outputs / label-section-without-goto refuse. Per-site
  mint: sorted goto names, fresh cg_label("inl_"+nm) each, registered
  in the inl_lab rename table for the body emission only (restored in
  done:). cg_inl_splicable extracted as the fd-alone eligibility
  predicate; active_in_splice exported.
- c/src/codegen_tail.c: cg_label_ref consults the inl_lab rename table
  FIRST — one hook for the Label definition, the asm-goto label list
  and every %l[] escape (clone law: never rename one face alone),
  flat depth 0.
- c/src/codegen.h / codegen_prologue.c: inl_lab_from/to/n state, init.
- c/src/codegen_call.c: only ik==2 splices; ik 1 (inline) / 3
  (extern-inline, gnu89) take the normal call path; a splicable
  static-inline whose splice fails stays LOUD (inline splice (T7)),
  except a recursion-guard hit or a non-splicable body, which take
  the normal call path (the TU defer-set law, era _inl_map miss).

## Verification
- make -C c all: OK. c/build/test_main: TEST_MAIN-OK.
- Synthetic mint proof (/tmp/mint.c, static-inline asm-goto with
  no/yes labels, 3 call sites): rc 0; objdump shows three sites with
  distinct label targets (f+0x2e/0x3b, f+0x6e/0x7b, g+0x3b/0x48) —
  no shared-label merge.
- Planted-bad RED: with the cg_label_ref rename loop disabled
  (i < 0), the same synthetic ICEs: "label 'no' used but not defined
  (§2.5)" / "label 'yes' used but not defined (§2.5)"; restored -> rc 0.
- Full rewrite set: parity test still RED (594-9/672 rc/sha mismatch
  class) — gate not green; this card's target class is 0, achieved.

## Hygiene
codegen_inl.c 379 lines (<=400). codegen_tail.c 644 (pre-existing 634,
carries the LINES reason line). codegen_call.c 383. No other file
grew past 400.

COMMIT_SHA: (see commit below)
VERIFY_EXIT=0
