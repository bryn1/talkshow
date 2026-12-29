# T11-pre15 evidence — function alias ICE class (13 streams) (MC 13792)

## Census before (HEAD d9f581b, PYTHONPATH=tests python3 .tmp/census_diag.py)
- rc: {2: 335, 0: 330, -6: 7}; sha-ok 36; sha mismatch 294.
- "function alias (T6b)" ICE: 13 streams (.tmp/T11pre15-before.txt).

## ICE site / Python oracle
- C: c/src/codegen_tu.c:258 (task brief named codegen_stmt.c; the
  live ICE is in the TU collect loop) — ICE'd on any FUNC_DECL
  carrying the `alias` attribute.
- Python: blcc/codegen/codegen_core.py _collect (209-214) records
  alias-name -> (target, is_static, node, False) without adding the
  decl to self.funcs; the emit loop (841-870) writes, per alias,
  `.weak`/`.globl` (non-static only, weak first) + `    .set name,tgt`,
  after the function blocks and before TOP_ASM verbatim blocks.
  gcc-twin errors: target not defined in this TU; alias name also
  a definition; duplicate alias. C attr value rides
  n->attrs[i].str (parser_decl_attr.c:204, alias("tgt") string).

## Port
- c/src/codegen_ty.c: new generic cg_attr_str() (sibling of
  cg_attr_section); header declaration in c/include/blcc/codegen.h.
- c/src/codegen_tu.c: collect records alias name/target/node
  (duplicate -> sema error), sig still registers; emit delegated
  to the new c/src/codegen_alias.c cg_emit_fn_aliases() after the
  function compile loop (before TOP_ASM), wired in c/Makefile.
- c/src/codegen_alias.c: §6 .set law — letters follow EACH
  symbol's own declaration (static local, weak .weak, else
  .globl); target-must-be-defined and not-also-a-definition
  gcc-twin sema errors.

## Census after
- rc: {0: 335, 2: 330, -6: 7}; sha-ok 36; sha mismatch 299.
- function alias class: 0 (was 13). rc 0 rose 330 -> 335 (all 13
  recovered or surfaced their next pre-existing divergence;
  sha-ok flat: newly compiling streams carry pre-existing
  divergences, same pattern as T11-pre14/pre13). Re-run after
  the alias split into codegen_alias.c: identical counts.

## Planted-bad RED
- cg_ice re-planted in the collect alias arm -> /tmp/fa15.c rc 2
  ("function alias (T6b)"). Restored -> rc 0 (GREEN). Smoke:
  arch_x86_entry_common.c.i rc 0 (was ICE).

## Verification
- make -C c all clean (no warnings); c/build/test_main -> TEST_MAIN-OK.
- Full rewrite set pytest tests/test_c_rewrite_*.py: 161 passed,
  11 failed (817.92s) — identical counts to the T11-pre14 /
  T11-pre13 baseline on unmodified HEAD; no new failures.

## Hygiene (LOC)
- c/src/codegen_alias.c 61 (new, one concern).
- c/src/codegen_ty.c 266; c/include/blcc/codegen.h 265.
- c/src/codegen_tu.c 790 — PRE-EXISTING >600 at HEAD (748, with
  the file-top LINES reason: era compile() is ONE seam); the
  alias emission was split out to codegen_alias.c, but the TU
  face itself remains reason-lined and unsplit (not this card's
  scope to restructure the whole TU face).

VERIFY_EXIT=0
