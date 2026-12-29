# T11-pre23 evidence — arithmetic on non-numeric type class (105 streams), MC 13792

Parent: T11-pre22 (13934) 5568bb8. Worktree m8-c, single writer, no push.
Note: census-before was rerun from the pre-existing .tmp/census_diag.json
(T11-pre22 after-state: rc {0:357, 2:307, -6:8}, sha-ok 36, arithmetic 105
— the pre-fix census run in this session was killed when the binary was
rebuilt under it, so the recorded before-state is the T11-pre22 census,
identical build inputs). Census after was run clean with the fix.

## Census before (T11-pre22 census_diag.json, pre-fix build)
- rc: {0: 357, 2: 307, -6: 8}; sha-ok 36.
- arithmetic class: 105 streams, e.g.
  arch_x86_boot_compressed_string.c.i:666 `return c | 0x20;`
  in `_tolower(const char c)`.

## Root cause
`const char c` (QUAL-wrapped builtin) reached `uac`/`common_ty` in
c/src/expr_codegen.c: `promote`/`uac` checked `kind != BLCC_TY_BUILTIN`
before any qualifier strip, so a QUAL-wrapped scalar read as
non-numeric and returned 0 -> the sema error. Plain `char` passes;
`const char` fails (minimal repro, rc 2 pre-fix, rc 0 post-fix).
Python oracle: `_untype` strips top-level `Qualified` on every
materialization (blcc/types/type_map.py:101-102), so `_uac` only
ever sees bare builtins. C `cg_conv_ty` preserves QUAL, and
`blcc_ty_decay` does not strip it.

## Port (1 file: c/src/expr_codegen.c, +11 lines)
- `promote`: strip top-level BLCC_TY_QUAL chain first.
- `common_ty`: strip top-level QUAL from both operands before the
  pointer check (QUAL-wrapped pointer would likewise 0-out).

## Census after (PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {0: 427, 2: 237, -6: 8}; sha-ok 36 (unchanged — pre-existing
  sha-mismatch pattern, as in T11-pre22: streams now rc 0 diverge
  like the other 391 sha-mismatch streams).
- arithmetic class: 0 (`grep -c arithmetic .tmp/census_diag.json` -> 0).
- rc 0 rose 357 -> 427 (+70); rc 2 fell 307 -> 237 (-70).

## Planted-bad RED
- `git stash push -- c/src/expr_codegen.c` -> rebuild ->
  `c/build/blcc -c /tmp/t2.c` (`char f(const char c){ return c|0x20; }`):
  rc 2, `sema: arithmetic on a non-numeric type... found '|'`.
  `git stash pop` + rebuild -> rc 0; `c/build/test_main` -> TEST_MAIN-OK.

## Verification
- `make -C c all` clean (no warnings); `c/build/test_main` -> TEST_MAIN-OK.
- Full rewrite set `pytest tests/test_c_rewrite_*.py -q`:
  160 passed, 12 failed in 814.04s — identical to T11-pre22 baseline
  (160/12: hygiene caps, 672-stream parity, fold and oracle
  differentials, pre-existing). No regression from this change;
  the DoD's "0 failed" is not met by the pre-existing 12, recorded
  here rather than claimed.

## Hygiene (LOC)
- c/src/expr_codegen.c 663 (pre-existing >600, reason law on lines
  1-7; this change +11 lines, no new file, no split needed for
  +11 lines inside the existing emitter).

VERIFY_EXIT=0
