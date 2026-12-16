# blcc — Code layout (1 function per file)

This document records the **owner doctrine** that governs the layout of the
`blcc/` engine tree, how that doctrine is **applied**, the **current package
map**, and what the per-wave proof means to a reader. It describes the tree at
the tip the clean-code program had reached when this was written
(`531a541`, branch `kernel`, 2026-12-16); see the status line below.

## The owner doctrine (verbatim source of the rule)

The rule is the owner's, not the audit's and not the implementer's. From the
W23 clean-code audit, `.tmp/evidence/m4-w23-audit.md` line 3:

> DOCTRINE: 1 function per file

Attribution (same file, the owner ruling that opened the program), verbatim:

> Clean code audit with 1 function per file doctrine, tech writer for
> documentation and readme/about and then defconfig.
> — owner ruling 2026-12-15

This doctrine **supersedes** the former file-hygiene default (the ~400-warn /
600-fail line) for this repo's engine tree: the audit lists the old rule as
"context only, no rows filed" precisely because the owner doctrine replaced it
for blcc. Where the two disagree, the owner doctrine wins.

## The rule AS APPLIED

The audit graded every engine source file by counting **top-level** `def` /
`async def` nodes via the AST (`.tmp/evidence/m4-w23-audit.md` §Method). The
rule as applied, wave by wave, is:

- **One top-level function per module.** A module may carry at most one
  top-level function definition. A file with one function plus imports,
  constants, a class, or data tables is compliant; a file with **two or more**
  top-level functions is a finding row that becomes a split.
- **Classes stay whole, in a module of their own.** A class is not a function,
  so it is not a violation; splitting one class's methods across modules is
  *not* a doctrine finding. Method-level decomposition rides the engine's
  existing mixin seam (`ParseFoldMixin` / `AsmParseMixin` / `CompatLawMixin` /
  `MemFoldMixin` / `I128Mixin` / `InlinerMixin`) and is a separate concern
  concern-split, not this doctrine's job. A large class therefore lives intact
  in a single module (e.g. `blcc/types/type_map.py` holds the whole `TypeMap`;
  `blcc/parser/parser_core.py` holds the whole `Parser`).
- **Nested definitions are not violations.** A mutually-recursive pair is kept
  in one module by nesting one inside the other (the audit names
  `_static_body_pure` nested inside `_fold_pure` — `blcc/types/_fold_pure.py`)
  rather than introducing an import cycle.
- **Data tables have one home each.** A table group lives in a single module
  that every reader **imports — never copies** (`sizes.py`, `inl_tables.py`,
  `item.py`, `cg_tables.py`, `parser_data.py`, `expr_tables.py`). This is the
  one-table law the milestones already enforced (e.g. the parser's `BUILTINS`
  derives from the runtime table, not a second copy).
- **`__init__.py` does a full re-export.** The package's `__init__.py`
  re-exports every public name the old flat module exposed. That is what makes
  each split **behavior-neutral at the import site**: every existing
  `from blcc.types import X`, `blcc.types.X`, `from blcc.parser import …`
  (etc.) keeps working verbatim, including the lazy method-body imports that
  carry the existing `codegen ↔ types` cycle. `docs/ARCHITECTURE.md` §3 still
  names the modules by their old `blcc/parser.py` / `blcc/types.py` paths — and
  those references keep resolving, because the package face re-exposes the same
  names. (A handful of *test* files that opened the old paths as text had their
  scan-domain retargeted to the package, by name, with their assertions
  unchanged — the per-wave LEDGER rows list each.)

**Behavior-neutrality is mechanical, and it is proved, not asserted.** The text
was sliced **verbatim by line range** (a parity checker confirmed every moved
module body is a contiguous original-file block; nested region == original +
4 spaces indent), with no signature, logic, rename or format change. The proof
at each wave is the **kernel-object harvest**: every corpus stream is recompiled
and each emitted object compared against the sealed accepted face.

## Package map (current, at tip `531a541`)

Seven engine files have been split into packages so far. The module inventory
below is measured at this tip by an AST walk (the same instrument that proves
zero modules carry a second top-level function); the original `LOC` /
`top-level-function` figures are the audit + LEDGER receipts for each split.

| Package (was flat file) | Top-level-function modules | Class / data modules | Public re-export |
|---|---|---|---|
| `blcc/types/` (was `types.py`, 2,461 LOC, 14 funcs) | 13 | `type_map.py` (TypeMap), `compat_law.py` (CompatLawMixin), `sizes.py` (5 tables) | `__init__.py` re-exports the full surface: all 13 functions + the 5 tables + `TypeMap` + `CompatLawMixin` (one function module folds the mutually-recursive `_static_body_pure` by nesting → 14 funcs, 13 modules) |
| `blcc/inliner/` (was `inliner.py`, 701 LOC, 10 funcs) | 10 | `inliner_mixin.py` (InlinerMixin), `inl_tables.py` (tables) | `__init__.py` re-exports `InlinerMixin` + the 10 helpers + the tables |
| `blcc/pp_tok/` (was `pp_tok.py`, 22 LOC, 2 funcs) | 2 | `item.py` (the `Item` alias) | `__init__.py` re-exports `is_ws`, `plain` (the engine-wide `plain` fan-out rides this face), `Item` |
| `blcc/codegen/` (was `codegen.py`, 3,299 LOC, 5 funcs) | 4 + `codegen_core.py` (its single `compile_tu` rides the `Codegen` class as the audit's named "module pair") | `codegen_core.py` (Codegen), `fnstate.py` (_FnState), `switch_fallback.py` (_SwitchFallback), `cg_tables.py` (tables) | `__init__.py` re-exports `compile_tu`, `Codegen`, `_FnState`, `_SwitchFallback`, the 4 helpers + the table names |
| `blcc/parser/` (was `parser.py`, 4,514 LOC, 3 funcs) | 3 | `parser_core.py` (Parser), `parser_data.py` (BUILTINS + keyword tables) | `__init__.py` re-exports `Parser`, `parse_tokens`, `parse_text`, `BUILTINS` + the keyword tables + `_uses_funcname` |
| `blcc/expr_codegen/` (was `expr_codegen.py`, 2,839 LOC, 2 funcs) | 2 | `expr_emitter.py` (ExprEmitter), `expr_tables.py` (tables) | `__init__.py` re-exports `ExprEmitter`, `_fp` (cross-imported by codegen + inliner), `_rsp_slot` + the table names |
| `blcc/pp_expand/` (was `pp_expand.py`, 481 LOC, 8 funcs) | 8 | `expander.py` (Expander), `macro.py` (Macro) | `__init__.py` re-exports the 8 functions + `Expander` + `Macro` (single-consumer tables ride their consumers; the `pp_tok` pass-through rides the package face) |

The remaining engine files in the audit's universe (`asmstmt.py`,
`pp_text.py`, `pp_eval.py`, `depfile.py`, `driver.py`, `asmsub.py`, `preproc.py`,
`lexer.py`, `cc_wrapper.py`, `inlclone.py`, `pp_predefines.py`, `predef.py`, plus
`tools/` and `scripts/` drivers) are still single files; their splits are the
later waves. Files that were **already** compliant (a single top-level function,
or a class / data-only module — e.g. `ast.py`, `asmgen.py`, `data.py`,
`expr_parser.py`, `i128.py`, `memfold.py`, `parse_fold.py`, `pp_args.py`,
`pp_include.py`, `runtime.py`, the generated `pp_predefines_data.py`) were not
touched by the doctrine waves; the audit records 15 such files / 5,308 LOC.

## What "MOVED=EMPTY" means to a reader

Each split wave re-runs the corpus harvest (the **corpus-706**: every kernel C
stream the program pins, recompiled through the tree under test). The harvest
reports four things, and a wave passes only when all four hold against the
sealed face `tests/fixtures/m4waz2/accepted-672-shas-w21h.json`:

- **names SET-EQUAL** — the set of accepted compile units is unchanged;
- **rc-hist EXACT `{0:672, 3:5, 2:29}`** — the per-stream exit-code histogram is
  bit-for-bit the same (672 accepted, 5 `as`-stage (`as`-reject) `rc=3`, 29 loud `rc=2`
  rejects);
- **MOVED=EMPTY** — of all the accepted kernel objects, the set whose bytes
  *differed* from the accepted face is **empty**. In plain terms: after the
  split, **every kernel object the compiler emits is byte-identical** to the
  object it emitted before. This is the reader's proof that a layout refactor
  changed nothing observable — not "the tests still pass", but "the machine
  code is the same bytes".
- plus the wave's corroborating faces: the `timer.o` pin sha, the DC-v4 host
  census, the teeth battery, and a full `tinyconfig` march at `rc=0`.

The waves run on a byte-anchor logic: a package-re-export split changes no call
graph at runtime, so the emitted asm cannot move; if it ever did, MOVED would be
non-empty and the wave would not land.

## Program status at this tip

The W23 clean-code audit filed **31 findings** (20,097 LOC in finding files) over
a **46-file / 25,405-LOC** universe (of which `blcc/*.py` = **32 files /
23,439 LOC**), and ranked them into a **12-wave** fix list (leaf-most first).

**Status at `531a541`: 6 of the 12 waves shipped — WAVE-1 … WAVE-6** (`LEDGER.md`
rows M4 W23b … M4 W23g, MC 12404.7 … 12404.12, audit cards F-01/F-02+F-19/F-03/
F-04/F-05/F-06). Those six waves produced the **seven** packages in the map above
(WAVE-2 bundled the `inliner.py` + `pp_tok.py` split into one wave). **WAVE-6 —
`blcc/pp_expand.py` → `blcc/pp_expand/` (W23g, audit F-06) shipped at `531a541`.**
Each
shipped wave landed as its own commit with the harvest + suites green at final
bytes and its LEDGER row appended in the same commit.

> Cite note (where a figure came from): the per-file `LOC` and `top-level-function`
> counts are the audit rows (`/home/claudecode/Blaha/.tmp/evidence/m4-w23-audit.md`)
> reproduced in the LEDGER W23b–W23f rows (`/home/claudecode/Blaha/c-compiler/LEDGER.md`);
> the module inventory and the zero-violations fact are an AST walk over the tree
> at `531a541`; the `{0:672,3:5,2:29}` face and `MOVED=EMPTY` definition are the
> harvest faces named in each W23 wave's verdict file. The "6 of 12 waves /
> seven packages" line is derived from the LEDGER W23 rows against the audit's
> numbered WAVE-1 … WAVE-12 fix list — it is deliberately **6 waves** because
> WAVE-2 shipped two files in one wave, not seven waves.
