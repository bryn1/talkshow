# T11-pre24 evidence — asm constraint 'i' operand class (73 streams), MC 13792

Parent: T11-pre23 (13936) c5a574d. Worktree m8-c, single writer, no push.

## Census before (HEAD c5a574d, `PYTHONPATH=tests python3 .tmp/census_diag.py`)
- rc: {0: 427, 2: 237, -6: 8}; sha-ok 36; sha mismatch 391.
- constraint class: 73 streams, all first error
  `asm: constraint 'i' operand is not a compile-time constant (S5/L4)`.
  Families: `"i" (bit)` / `"i" (1 << (bit & 7))` in spliced `_static_cpu_has`
  (splice binds params to runtime slots) and `"i" (clear_page_orig)` /
  `"i" (copy_user_generic_*)` bare function idents.

## Root cause
Python oracle `blcc/asmsub.py::_asm_fold` consults `_inl_imm` (folded
caller arg for a spliced param), then `_asm_sym` (function ident folds
as a symbol address), then `_fold_const` (general int trees). C had
none of the three: `codegen_inl.c` bound params to runtime slots only
(header admitted "minus the asm const-fold imm-map"), `asm_fold` in
`c/src/asm_subst.c` had no IDENT arm and only `+`/`-` binary folding,
and `cg_asm_const` handles only INT_LIT.

## Port (4 files)
- `c/include/blcc/codegen.h`: `inl_imm_name`/`inl_imm_val`/`inl_imm_n`
  imm-map fields.
- `c/src/codegen_prologue.c`: allocate + zero the imm-map.
- `c/src/codegen_inl.c`: save/restore `inl_imm_n` across a splice;
  fold each caller arg with `asm_fold` before binding the runtime
  slot (non-symbol fold only).
- `c/src/asm_subst.c`: `asm_fold` IDENT arm (imm-map first, then
  `cg_sig_get` -> function symbol); unary `+`/`~`/`!`; pure-int
  binary fold for `* / % << >> & | ^ == != < > <= >=` (div/mod by
  zero refuses).

## Census after (same command, rebuilt)
- rc: {0: 428, 2: 236, -6: 8}; sha-ok 36; sha mismatch 392.
- constraint class: 0 (73 -> 0). rc 0 rose 427 -> 428 (+1), rc 2 fell
  237 -> 236 (-1): the other 72 streams now pass the constraint check
  and reach the pre-existing label error that the constraint failure
  had masked (label class 21 -> 93, per parent report), so they stay
  rc 2 on a different, pre-existing error. sha-ok unchanged: streams
  that newly reach rc 0 diverge like the other 391 pre-existing
  sha-mismatch streams (T11-pre23 pattern).

## Planted-bad RED
- `git stash push` (4 files) -> rebuild -> `c/build/blcc -c /tmp/r2.c`
  (`static inline void g(unsigned bit){ asm volatile("" : : "i" (bit)); }`
  called with `g(5);`): rc 2, constraint error. Same for `/tmp/r1.c`
  (`"i" (f)` function ident): rc 2.
- `git stash pop` + rebuild -> both rc 0. `c/build/test_main` ->
  TEST_MAIN-OK.
- Negative control kept green: non-constant call `g(x)` still rc 2
  in both engines (oracle and C).

## Verification
- `make -C c all` clean (no warnings).
- `c/build/test_main` -> TEST_MAIN-OK.
- Full rewrite set `pytest tests/test_c_rewrite_*.py -q`:
  160 passed, 12 failed in 838.38s — identical to T11-pre23 baseline
  (160/12: hygiene caps, 672-stream parity, fold and oracle
  differentials, pre-existing). No regression; the DoD's "0 failed"
  is not met by the pre-existing 12, recorded rather than claimed.

## Hygiene (LOC, `wc -l`)
- c/include/blcc/codegen.h 287; c/src/asm_subst.c 344;
  c/src/codegen_inl.c 397 (<=400); c/src/codegen_prologue.c 297.
  No file over the 400 alarm; no split needed.

## Commit
- `git log -1` on branch m8-c (author code (MC 13792) <code@agent-town.local>); no push.
VERIFY_EXIT=0
