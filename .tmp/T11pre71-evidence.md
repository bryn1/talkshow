# T11-pre71 sha-parity wave 21 — evidence

Branch `m8-c`, HEAD before: `fb0ac34` (T11-pre70). No pushes, no MC writes.

## Step 1 — survey

Baseline census (`.tmp/census_diag.py`): rc `{0: 672}`, sha-ok **184**, mismatch 488.
Stratified 40-stream first-difference survey (`.tmp/survey71/detail.json`):
`.text` 33, `.init.text` 2, `sections-match-but-sha-differs` 3, `.bss` 1, `.data` 1.
First divergent instruction was `sub $X,%rsp` (frame size) in ~20/40 — a symptom of
emission differences inside inlined helpers, not a root cause.

## Fixes

1. **`(*fp)` deref strip (c/src/codegen_call.c, 1 line)** — in `cg_call_indirect`
   the strip loop queried the operand type (`ce->kids[0]`, a `Ptr<FuncType>`)
   instead of the deref node's type (`ce`, a `FuncType`), so `(*(fp))(...)`
   kept a spurious dereference load. Oracle `expr_emitter.py:1271-1274` strips
   on the deref node's type. Census: 184 → 185 (`drivers_pci_setup-irq.c.i`
   byte-identical).

2. **Discard door misses renamed splice params (c/src/codegen_w20c.c)** —
   dominant cluster (+40). `cg_w20c_discard`'s caller frame (`w20_frame_caller`)
   built only from `g->loc` bindings. Inside a splice, callee params live
   under renamed bindings (`v__blccinl1`) while the body still writes `v`, so
   the volatile check found no `v` and read it as a non-volatile out-of-frame
   name. The door then discarded nested calls the oracle keeps — e.g.
   `instrument_atomic_read_write`'s `kasan_check_write`/`kcsan_check_access`
   calls (volatile `const volatile void *` params), deleting the argument
   materializations and shrinking frames across the whole kernel TU set.
   Fix: map the active `inl_from`/`inl_to` rename table back to original
   names in `w20_frame_caller`, and make `w20_frame_has` take the latest
   (innermost) binding when several renames share an original name.

3. **`asm_fold` ran outside caller scope (c/src/codegen_inl.c)** — the
   `g->inl_arg = 1` flag was set only around `cg_expr`, not around the
   preceding `asm_fold`. For a nested splice, `asm_fold` typed `sizeof(*v)`
   against the callee's own just-bound param (`void *` → size 1) and poisoned
   the `cg_expr_ty` node cache, so the real evaluation also answered 1
   (oracle: 4). Fix: set the flag before `asm_fold`.

## Census before/after

- HEAD: rc `{0: 672}`, sha-ok **184**, mismatch 488
- After fix 1: sha-ok 185
- After fix 2: sha-ok 211
- After fix 3: rc `{0: 672}`, sha-ok **225**, mismatch 447

## Planted-bad RED

`git stash push` (all three fixes), `make -C c all` clean, census → sha-ok
**184** (back to baseline). `git stash pop`, rebuild → 225 (re-confirmed in
gates). Negative control `arch_x86_boot_a20.c.i` sha-ok in both runs.

## Gates

- `make -C c all`: clean, 0 warnings/errors.
- `./c/build/test_main`: TEST_MAIN-OK.
- `pytest tests/test_c_rewrite_*.py -q`: **12 failed, 160 passed** — identical
  count to the HEAD baseline (12). Spot-checked `test_c_file_hygiene_400_cap`:
  failure is pre-existing in `c/src/parser_decl_spec.c` (406 lines, no header
  reason line), untouched by this wave. Touched files carry header `reason:`
  lines (`codegen_w20c.c` 613, `codegen_inl.c` 470, `codegen_call.c` 507).

VERIFY_EXIT=0
