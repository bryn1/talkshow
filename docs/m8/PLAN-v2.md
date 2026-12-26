# blcc Python→C Rewrite Implementation Plan

REVISED-C3 — seams-FIX bounded propagation round pinned (MC 13792 / T1b fix round c3;
record card 13810, DA gate card 13812; DA-verdict-v2.md S4/S5/S6 + S3 interim authority;
lead decision: single T10 test name `tests/test_c_rewrite_linker.py`). Finding→section
map: §Revision log C3. Plan-side P3 rows: §Fix-at-touch ledger (plan side).

REVISED-C2 — DA-plan.md FIX round pinned (MC 13792 / T1b fix round c2; record card 13810,
DA gate card 13812; owner rulings 2026-12-25 applied as written). Finding→section map:
§Revision log C2.

VERSION: v2 (cycle 2, MC 13792 / T1b record card 13810). SUPERSEDES the external-tool
contract of v1 (/home/claudecode/Blaha/.tmp/m8-plan/PLAN.md) — v1 remains valid as the
structure/reuse reference only. v1's assumption "GNU as/ld remain allowed" is INVALID:
owner ruling 2026-12-25 (MC 13792), asked whether "no external compiler" allows GNU as/ld,
answered verbatim: **"No external tools at all"**.

LINES reason (file hygiene, owner 2026-09-23): one document, one subject (the rewrite
plan); splitting the task list from the contract sections would let the two drift, which
is exactly the mechanism the fleet's versioned-truth law forbids. C2 growth reason: the
fix round adds Revision log C2 + the lettered subtask decomposition (F3) — ~+180 lines
(the file now sits ~580, past the 400 ceiling; truthful reason: the finding→section map
and the pinned sections must live in one document or the map goes stale — same
versioned-truth mechanism; this line is the reason). C3 growth reason: Revision log C3 +
the Fix-at-touch ledger — ~+40 lines (~630 total; same mechanism and same reason — the
C3 finding→section map lives with the plan or it goes stale).

## Revision log C3 (DA-verdict-v2.md seams FIX → pinned; MC 13792 T1b fix c3, record card 13810, DA gate 13812)

Scope: the seams gate returned FIX and routed S4/S5/S6 here (S1/S2/S3 to the design fixer,
running in parallel — DESIGN-v2.md is NOT edited by this round; the S3 interim-authority
line below is the ONE plan-side support row the brief allows).

| Finding | Pin (what now closes it) | Sections edited |
|---|---|---|
| S4 (P2) | **Test-name fork closed by LEAD DECISION: one name — `tests/test_c_rewrite_linker.py`** (already the PLAN name in T10 Files + the Step-5 git add; the other document's alternate name gets zero mentions here — the DESIGN side flips its two pointers in its own round). Independently, the FOUR DESIGN §4.7 symbol-resolution RED plants are now PLANNED TEST ROWS in T10 Step 1/2, not a pointer: `test_link_undefined_loud` (undefined symbol → LOUD rc 3 naming it), `test_link_strong_dup_loud` (strong dup → LOUD rc 3 naming symbol + first definer), `test_link_weak_strong_resolves_strong` (strong wins any order), `test_link_weak_weak_first_wins` (no diagnostic, first in input order). These are the RED legs BC-4b's gap-closure rests on — per PLAN-as-written they are now staged by T10's git add, so the dirty-tree law cannot break. | T10 (Files, Steps 1–2). |
| S5 (P2) | **`--link-static` — the final path's link mode — priced.** T8: driver Files + Step 1 name the mode and the DESIGN §4.1 arity REDs (−E/−c/link-one n_ins == 1; `--link-static` n_ins ≥ 1, EVERY entry `.o`, a .c/.o mix or non-.o input LOUD rc 2 naming the operand; out_path required by −c/`--link-static`). T10: the multi-object link legs run through the `--link-static` engine path (`blcc_link_static`, DESIGN §4.5: blob assembled ONCE and prepended, then ins[] in argv order) and the fixture-scale BC-4b run-the-linked-exe leg (exit code/stdout asserted per DESIGN §7; the full ~60-object BC-4b run stays in T12c). | T8 (Files, Step 1); T10 (Files, Steps 1/3). |
| S6 (P2) | **T12c PATH-stub set pinned to the DESIGN §7 FULL set: cc, gcc, clang, as, ld + python3 + sh.** Rationale (VERIFIED in base): `bin/blcc` is `#!/bin/sh … exec python3 -m blcc`, so the final path must survive the interpreter AND shell stubs — dropping either would drop a leg design-DA verified necessary. Full set now in the T12c precondition wording + a planted-bad row (recipe line execing `python3` or `sh` via PATH → stub hit = FAIL). | T12c (PATH-stub precondition wording + planted-bad row). |
| S3 interim (P1 support) | **One interim-authority line** where the C-subset standing constraint is stated: until DESIGN's `docs/C-SUBSET.md` row lands (design fixer adding it in this same round), T2/T3 builders treat the constraint as: no libc beyond the `sh_*` shim, arena-only allocation, blcc-portable constructs per PLAN's own supported-subset notes; the T2 builder card (filed as T2a on the board — PLAN has no lettered T2; reading stated) must FAIL review if it uses anything outside that reading. The authoritative census table is DESIGN's, not PLAN's. | Standing constraints (C-subset paragraph). |

Constraint compliance for this round: header phrase count stays 1; the No External Tools
section stands untouched; Step 5 commit rows stay 23 (no new executable unit — all C3 rows
land inside existing T8/T10/T12c rows); `VERIFY_EXIT=0` stays the last line. No new scope
beyond the pins above.

## Fix-at-touch ledger (plan side)

Plan-side P3 rows from the seams gate, applied or deferred per the file-hygiene
fix-at-touch rule (one-line corrections applied where trivial; restated-in-full is not):

| Row | Sev | Item | Status |
|---|---|---|---|
| L-5 | P3 | SEEDING S4 row's stale word "the T12 conformance wave" (pre-split vocabulary) → "the T12a conformance sweep". | APPLIED this round (one-line). |
| L-6 | P3 | Wave headers' flat "≤400 LOC" wording → "≤400 LOC or a reason line, split scheduled" (T9's reason-line allowance is the plan's own reading; a reason line SCHEDULES the split, never absolves it). | APPLIED this round (T5/T6/T7 headers, one line each). |
| L-7 | P3 | Shared-exec helper-name nit: the era-suite helper cited as `_run` at `tests/test_core_m4w1.py:41` is actually `def blcc` at `m4w1.py:39` (`_run` is a different helper in m4waz1.py). Re-verified this session: `m4w1.py:39 def blcc(args)`, the subprocess call at :41 inside it. Driver `_run_tool` (G3/T11) is a DIFFERENT name — untouched, correct as-is. | APPLIED this round (two citation sites). |
| L-9 | P3 | T7a `expr_emit_tail.c` is conditional in prose ("if the slice law needs") but unconditional in the Step-5 git add. | DEFERRED — a one-line add-condition fix, but T7a's file-certain status interacts with the DESIGN §3 row the design fixer is adding in this same round (S2 names `expr_emit_tail.c` among the five split files); fix at the next touch with the design row visible, so doc sides stay in lockstep. |

## Revision log C2 (DA-plan.md FIX → pinned; MC 13792 T1b fix c2, record card 13810, DA gate 13812)

| Finding | Pin (what now closes it) | Sections edited |
|---|---|---|
| F1 (P1) | C-path harvest instrument NAMED: `scripts/harvest_c_objs.py` — the `wb1_objs.py` lineage (named at `tests/test_core_m4waz2.py:9`, "harvest law wau_objs.py (own fork wb1_objs.py, ONE delta abs-tree)") RE-POINTED from `python3 -m blcc` at the C binary (`c/bin/blcc`, post-cutover via `bin/blcc`), driving the sealed streams at VM350, emitting the 6-field harvest rows, feeding the UNCHANGED `tools/accept_guard.py` + UNCHANGED `tests/fixtures/m4waz2/accepted-672-shas-m6o.json` manifest — this IS the T11 parity instrument. The unchanged era suites exec `python3 -m blcc` (`tests/test_core_m4w1.py:39` shared `blcc` helper — name/site fixed C3/L-7, was "`_run` :41"; `bin/blcc` is a 5-line sh wrapper; `grep bin/blcc tests/` = zero), so they are EXPLICITLY LABELLED Python-side no-regression legs, never "parity through the C path". LEDGER row added: post-T11 the Python engine is RETIRED FROM THE PRODUCT PATH and survives as a FROZEN differential oracle for harnesses only (package removal = later named decision). | T11 (Files/Preconditions/Steps 1–5); BC-1 comparability line (instrument now enforced). |
| F2 (P1) | T12c adds the **static symbol law** leg (`nm`/`objdump -T` over stage0/self1/self2: zero `execve/execvp/posix_spawn/fork/vfork/system/popen` refs — mechanically closed for the static binary, killing the absolute-path bypass) + the **grep row** (`c/scripts/selfhost.sh` + argv manifest name no `blcc-cc`/tool name except stub paths) + T11's `/proc` child-audit wording ported to the noa run. PATH stubs KEPT (they catch PATH-lookup regressions loudly). | T12c (Steps 1/4); G3 wording unchanged. |
| F3 (P1) | blcc's own supported C subset is a **standing constraint from T2/T3** (every `c/` source written in-subset day one; growth = compiler seal event) — the T12 conformance leg collapses to a verification sweep, the double-port disappears. T5 split T5a–T5e, T6 split T6a–T6c, T7 split T7a–T7c, each sized to the measured per-module port surface and RED-first with its own Step 5 commit; T12 split T12a conformance / T12b seed+noa legs / T12c fixed point. Measured this session (DA agreement, identical to audit B1–B8): `blcc/` total 25,881; `parser/parser_core.py` 5,130; `codegen/codegen_core.py` 3,489; `expr_codegen/expr_emitter.py` 2,883; `types/type_map.py` 2,173; `data.py` 1,555; `expr_parser.py` 934; `asmsub.py` 811; `asmgen.py` 799; `parse_fold.py` 378. Top-level ids T0–T12 PRESERVED (DESIGN module-table keys). | Standing constraints; Task breakdown intro; T5/T6/T7/T12 sections; Dependency order. |
| F4 (P2) | T1 + T11 preconditions name the external state EXACTLY: corpus `/home/claudecode/Blaha/.tmp/m4-plan/streams` (706 `.i` streams, 1,014 MB VERIFIED, OUTSIDE the repo — never copied in); repo-relative resolution `REPO/../.tmp/m4-plan/streams` (`tests/test_core_m4w1.py:35`) works from this worktree ONLY via the symlink `/home/claudecode/Blaha/.tmp/m6q23-build/.tmp/m4-plan -> /home/claudecode/Blaha/.tmp/m4-plan` (VERIFIED present; a fresh worktree must CREATE it — setup row, not a skip); gcc lab `/home/claudecode/Blaha/.tmp/m4-w4-gate/build-gcc` (absolute test constant, `tests/test_core_m4waz2.py:143`; VERIFIED present). Any leg missing → task BLOCKED, never the silent `_HAVE` skip (`m4waz2:288`; skip sites :779,:805,:843,:871,:905). NON-VACUOUS mechanical rows added: harvest row count == 706 AND zero kernel-tier skips in the `pytest -rs` summary. | T1 (Precondition, Step 4), T11 (Precondition, Steps 1/4). |
| F5 (P3) | OQ-5 gains a recommendation: **defer** — separate owner ruling after M8 GA; NOT scoped into M8. | Open questions §5. |
| F6 (P3) | `--version` pinned as a **NAMED NEW C-engine product face** in T1: `tests/test_c_rewrite_baseline.py` gets an explicit assertion (exit 0 + pinned version-string shape), the addition is recorded in the T11 docs/ARCHITECTURE face row. Python-era face UNCHANGED (VERIFIED this session: no `--version` in `blcc/driver.py` / `blcc/__main__.py`; era face only at `blcc/cc_wrapper.py:100`, off the compile path). | T1 (named-new-face row, Step 1, Step 4), T11 Step 3 face row. |

### DESIGN delta requests (seams reviewer: verify DESIGN-v2 caught up)

1. **F1 → oracle-status seam.** DESIGN-v2's module table must carry the post-T11 Python-engine
   status (retired from the product path; frozen differential oracle for harnesses; removal a
   later named decision) so the T11 LEDGER row priced here and the design doc cannot drift.
2. **F3 → C-subset definition.** DESIGN-v2 must DEFINE blcc's supported C subset (language-feature
   table; `docs/C-SUBSET.md` seam; growth = compiler seal event) as the binding constraint on ALL
   `c/` sources from T2 — the module table's "compiles with blcc" column rests on it.
3. **F3 → execution granularity.** DESIGN module-table keys remain T0–T12; DESIGN-v2 should
   acknowledge the lettered subtasks (T5a–e, T6a–c, T7a–c, T12a–c) as the executable units.

Constraint compliance for this round: header phrase count stays 1; the No External Tools
section stands; every executable unit carries a Step 5 commit row (the 9 non-split top-level
tasks + all 14 lettered subtasks = 23; the 4 wave parents close through their subtasks'
commits, as their wave-close notes state); `VERIFY_EXIT=0` stays the last line.
No new scope beyond the pins above.

## Goal

A C implementation of blcc that (a) preserves the sealed era-suite behaviour at the sealed
ship bytes, and (b) self-hosts on noa (192.168.5.20, bare Ubuntu) on a FINAL path that
invokes NO EXTERNAL TOOLS AT ALL — no external C compiler (cc/gcc/clang) AND no GNU as/ld.
Cross-bootstrap is a named, priced SEEDING path only (§SEEDING), never the final path.

BASE: /home/claudecode/Blaha/.tmp/m6q23-build/wt at remote kernel
d66fbcd80c379282baede9e4d1966fb6def734f9 (VERIFIED this session: HEAD matches,
`status --porcelain` empty). Unpushed m6q-r4 commits 2dee2d1/7334129 are NOT base.

## No External Tools — inventory, growth, byte-contracts

### What the pipeline delegates externally TODAY (VERIFIED by reading base d66fbcd)

1. **AT&T assembly text → GNU `as`** — blcc/driver.py: codegen produces `asm_text`
   (`compile_tu(tu)`), written to a scratch `.s`, then `as --64 -o <out.o> <scratch.s>`
   (compile-only, driver.py ~L310). This is the kernel-tier `-c` path — the one that
   produces the sealed 672-object era face.
2. **Linking/relocation/ELF → GNU `ld`** — blcc/driver.py link mode: `as --64` to a
   scratch object, then `ld -static -o <out> <scratch.o>` (~L320-321). No crt is ever
   passed: startup/crt is ALREADY internal (below).
3. **Startup/crt — already internal**: blcc/runtime.py RUNTIME_ASM blob defines `_start`
   (§6, pure AT&T, leaf syscalls write/open/read/exit + strlen/strcmp). No crt1.o, no
   libc anywhere on the blcc path (VERIFIED: no crt argument; driver link cmd is one
   object + `-static`).
4. **gcc delegation in blcc-cc (kbuild wrapper)** — blcc/cc_wrapper.py execs `gcc` for
   four classes (`asm` .s/.S inputs, `sprod`, host-tier, ISA flags) and all probe/try-run
   legs. These ride the WRAPPER ledger; they are kernel-build-harness furniture, NOT the
   blcc compile path and NOT the self-host path (§OPEN-2 rules their final-path scope).
5. **Test-harness use of GNU binutils** — e.g. tests/test_asm_m1.py execs `as --64`
   directly. Test instruments run on the dev host (VM350); the ruling binds the FINAL
   SELF-HOST PATH on noa, not the differential oracle instruments.

### What blcc itself must grow on the final path

- **G1 Internal assembler** (replaces 1): `c/src/asm/` — parses the existing AT&T subset
  that blcc's own emitter writes (directive census from the emitter: .text/.data/.bss/
  .section/.globl/.weak/.set/.size/.align/.quad/.long/.byte/.file/.type + numeric labels
  + the mnemonic set present in the sealed corpus — DERIVED from the harvested corpus,
  never guessed) and emits ELF64 relocatable objects DIRECTLY into the `-o` operand.
  Scratch `.s` disappears from the `-c` path; `--emit-asm` still emits the text product.
  Interfaces: `blcc_assemble_text(ctx, text, out_path)`, `blcc_elfobj_*` (writer).
- **G2 Internal linker** (replaces 2): `c/src/linker/` — one-input-plus-blob static link:
  section merge by flags, apply the relocation subset the corpus actually carries
  (enumerated from golden objects at seal time; PC32/PLT32/32S/64 class), layout a static
  non-PIE ET_EXEC, entry `_start`. Interface: `blcc_link(ctx, objs, blob_obj, out_path)`.
- **G3 Driver cutover**: driver's `_run_tool` as/ld calls are DELETED at T11 — not kept
  beside the internal path (replace-do-not-add-beside, owner 2026-09-20). `cannot run
  'as'` becomes an unreachable shape on the final path; the PATH-stub test (T12) proves
  it can never fire.

### Byte-contract law for the replacements

- **BC-1 (MUST HOLD, unchanged)**: the sealed era face — `tests/fixtures/m4waz2/
  accepted-672-shas-m6o.json` and the 630/637/643/…/672 lineage — object sha256 at ship
  bytes, enforced by tools/accept_guard.py (byte-move UNCLAIMED = exit 6) and
  tests/test_core_m4waz2.py. The C assembler's acceptance IS this manifest: same sealed
  object shas, now produced WITHOUT GNU as. Comparability argument: the codegen port is
  differential-verified against the Python oracle at T3-T8 (byte-identical asm text), so
  BC-1 reduces to internal assembler + ELF-writer fidelity against GNU as's output for
  the frozen input corpus. (C2/F1: the argument is ENFORCED, not implied — the T11 C-path
  harvest instrument `scripts/harvest_c_objs.py` runs it against the C engine itself.)
- **BC-2 (NEW)**: the internal assembler's golden face — the sealed corpus's asm text,
  harvested from the Python oracle at T1 and frozen (compressed) under
  `tests/fixtures/m8_asm_golden/`; per-file (text sha → object sha) rows MUST equal BC-1.
  Post-cutover, when the Python oracle retires, this corpus IS the assembler's sealed
  contract (a gate that can never fail is not a gate: every wave plants a bad encode/
  padding/reloc row and records RED).
- **BC-3 (unchanged, secondary)**: §6 nm-parity law `blcc_U(TU) − gcc_U(TU) = ∅` stays.
- **BC-4 (NEW)**: self-host byte contract — `blcc-self1` and `blcc-self2` binaries sealed
  by sha; fixed point = byte-IDENTICAL self1 == self2 (or a named, reviewed difference —
  never silent). The M1 static-exe law stays behavioural (run the binary, assert exit
  code/stdout) — there is no sealed byte face for `ld -static` output today, so the
  internal linker is NOT breaking an existing seal; its seal is BC-4.
- **BC-5 (NEW)**: linker personality frozen at seal: ET_EXEC non-PIE, entry `_start`,
  static, no dynamic section; segment layout law recorded in docs/ELF-LAYOUT.md.

## Options — internal assembler/linker (trade-offs, recommendation)

- **Option A — blcc-internal assembler over the existing AT&T text**: codegen keeps
  emitting asm text; a new in-blcc assembler parses+encodes+writes ELF64. PRO: BC-1
  stays trivially comparable (same text in, sealed bytes out); `--emit-asm`, the sprod
  product face, and every M-series asm-text test stay meaningful; failure modes are
  local and gold-testable per directive/mnemonic. CON: the x86-64 encode table over the
  corpus mnemonic census is the single biggest cost item; ELF-writer fidelity (strtab
  order, symtab order, section layout/padding, reloc-type choice such as the call→PLT32
  law) must be DERIVED from golden objects, pinned by BC-1/BC-2.
- **Option B — direct ELF emission from codegen, bypassing assembly text**: PRO: skips
  the parser/encoder layer; smallest steady-state machinery. CON: kills the `.s` product
  face (`--emit-asm`, sprod class, the asm-differential tests that make T3-T8 verifiable
  against the oracle); BC-1 comparability now spans frontend+codegen+writer at once —
  a single drift class with no intermediate golden face; highest falsification cost.
- **Option C — minimal internal link step for the kernel-corpus object set + the self
  binary** (paired with A): one-input-plus-blob static link, no archives, no scripts,
  only the relocation subset the census carries. PRO: smallest honest linker; the corpus
  link shapes are few (M1 law + self-host exe). CON: must not silently grow — every new
  input class is a seal event.
- **RECOMMENDATION: A + C.** B is rejected: it destroys the differential face the whole
  plan's verification rides on, for a saving concentrated in one module.

## SEEDING — cross-bootstrap (named, priced; NEVER the final self-host path)

Purpose: produce `blcc-stage0` so the FIRST self-compile can happen; after stage1 the
seed is retired from every path. Statement of scope: cross-bootstrap exists ONLY to
bootstrap BC-4; the final self-host path (self-N rebuilds self-N+1) invokes no external
tools at all.

| Row | Toolchain candidate | State | Note |
|---|---|---|---|
| S1 | VM350 GCC **11.4.0-1ubuntu1~22.04.5** (x86_64-linux-gnu) | VERIFIED present this session (`gcc --version`) | builds blcc-stage0 from the same C sources; static link feasible — `/usr/lib/x86_64-linux-gnu/libc.a` VERIFIED present, NO package installs |
| S2 | binutils 2.38 on VM350 (`as`/`ld`) | VERIFIED present | dev-host instruments only (golden harvest, oracle runs); never on noa's final path |
| S3 | `gcc -static -O2` stage0 binary runs on noa | **UNVERIFIED** | needs only a copy (scp) into a fresh dir on noa; no installs, no container touches |
| S4 | freestanding shim layer compiles clean under both gcc 11.4 and blcc-self | **UNVERIFIED** — priced as the T12a conformance sweep | one source set, two builds — fixed-point meaning requires identical sources |
| S5 | noa host state (bare Ubuntu, Minecraft/firecrawl containers up) | UNVERIFIED this session (plan is repo read-only; no probe run on noa) | task T12 probes at execution time; containers stay running |

PRICED: SEEDING is entirely inside T12 (plus T9/T10 as hard prerequisites); 1 existing
build host (VM350), 0 new hardware, 0 new VMs, 0 package installs. If libc.a were absent
it would be an owner decision, not an apt-get.

## Standing constraints (all binding, restated)

noa (192.168.5.20, bare Ubuntu) is the self-host machine; no new hardware or VMs;
Minecraft/firecrawl containers stay running; /srv/backup untouched; sealed era-suite
parity at ship bytes is MUST HOLD (BC-1); M9 allyesconfig scope remains an OPEN owner
decision; the two M8 hygiene FIX rows are priced into T0; every task is RED-first (a gate
that never went RED is not a gate); commits carry profile identity, never `git config`.

**C-subset standing constraint (added C2/F3, binding from T2/T3):** every `c/` source is
written from day one inside blcc's own supported C subset — the language subset the C blcc
compiles itself. The subset is defined once in `docs/C-SUBSET.md` (DESIGN owns the
feature table — DESIGN delta request 2); growing it is a COMPILER seal event (fix the
compiler, never exempt a source). Consequence: T12's conformance leg is a verification
sweep (T12a), not a second port pass over fresh C — the double-port risk dies here.
**Interim authority (added C3/S3-support):** until DESIGN's `docs/C-SUBSET.md` row lands
(the design fixer is adding it in this same round), T2/T3 builders treat the constraint
as: no libc beyond the `sh_*` shim (§DESIGN 4.8 — the only I/O mechanism), arena-only
allocation (§4.1 BlccArena), and blcc-portable constructs per PLAN's own supported-subset
notes; the T2 builder card (board-filed as T2a; PLAN keeps T2 unlettered — reading stated
in §Revision log C3) must FAIL its review if it uses anything outside that reading. The
authoritative census table is DESIGN's, not PLAN's — this line is a stopgap authority,
retired the moment the DESIGN section exists.

**External-state precondition (added C2/F4, binding for T1 and T11):** before any harvest
or parity run, verify mechanically and record: (1)
`ls /home/claudecode/Blaha/.tmp/m4-plan/streams | wc -l` == 706 (the 706 `.i` streams,
~1 GB, OUTSIDE the repo; never copied into it); (2)
`test -e /home/claudecode/Blaha/.tmp/m6q23-build/.tmp/m4-plan` — the symlink to
`/home/claudecode/Blaha/.tmp/m4-plan` that makes the repo-relative resolution
`REPO/../.tmp/m4-plan/streams` (`tests/test_core_m4w1.py:35`) work from this worktree; a
fresh worktree creates the symlink (setup row) before the run; (3)
`test -d /home/claudecode/Blaha/.tmp/m4-w4-gate/build-gcc` — the gcc lab, an absolute test
constant (`tests/test_core_m4waz2.py:143`). Any leg missing → the task is BLOCKED, naming
the failed leg. The silent `_HAVE` skip (`tests/test_core_m4waz2.py:288`; skip sites
:779,:805,:843,:871,:905) is NOT an acceptable outcome for a T1/T11 gate — a vacuously
green BC-1 is exactly what this precondition exists to prevent.

## Task breakdown (ordered; one concern per file; ~250 target / 400 ceiling per C file)

Commit identity for every task: `-c user.name="code (MC 13792)" -c user.email=code@agent-town.local`.
Every pytest command runs from the worktree; every task ends only with its planted-bad
RED recorded beside the green. C2/F3: T5, T6, T7 and T12 are WAVES of lettered subtasks —
each subtask is its own RED-first task with its own Step 5 commit; the top-level ids
T0–T12 stay the DESIGN module-table keys, splits land only as lettered subtasks.

### T0 — Price the two M8 hygiene FIX rows (Python side, ZERO engine bytes)

- **Files:** `blcc/lexer.py` (487, no-reason), `blcc/pp_predefines_data.py` (471,
  generated), `scripts/gen_predefines_table.py`, split/reason targets.
- **Step 1 failing test:** extend the hygiene harness call already used by
  /home/claudecode/Blaha/.tmp/m8-plan/harness/Program.cs into a pytest leg asserting
  `CheckOutHygiene` raw findings == []; expected RED (2 findings today).
- **Step 2 run and record FAIL:** `python3 -m pytest tests/test_m8_hygiene_rows.py -q`.
- **Step 3 minimal implementation:** lexer.py — split by concern (or a truthful reason
  line ONLY if the split would split one precedence ladder; the audit ranked a split
  FIRST); pp_predefines_data.py — fix THROUGH `scripts/gen_predefines_table.py` and its
  generated header (NEVER hand-edit generated data). Byte-anchors unchanged; full suite
  green.
- **Step 4 run and record PASS:** same command; then plant a >400-no-reason scratch file,
  record RED, remove.
- **Step 5:** `git add blcc/lexer.py blcc/pp_predefines_data.py scripts/gen_predefines_table.py tests/test_m8_hygiene_rows.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: close hygiene A1/A2 (lexer split, generated predefines header)"`.

### T1 — Freeze the baseline; C skeleton; harvest the golden asm corpus

- **Files:** `c/Makefile` (dev-host build only — built by VM350 gcc 11.4, a SEEDING-host
  act), `c/src/main.c`, `c/src/test_main.c`, `tests/test_c_rewrite_baseline.py`,
  `scripts/harvest_asm_golden.py`, `tests/fixtures/m8_asm_golden/` (compressed corpus),
  `.gitignore`.
- **Reuse:** bin/blcc oracle path unchanged; tests/test_core_m4waz2.py harvest law (its
  wau/wb1 instrument lineage) as the harvest pattern; accept_guard row schema.
- **Precondition (C2/F4):** the §Standing-constraints External-state precondition runs
  FIRST and is recorded in the evidence (706-stream count, `.tmp/m4-plan` symlink
  created/verified, gcc lab present). Missing leg → BLOCKED; the harvest never runs
  silently against a partial corpus.
- **Named new face (C2/F6):** `--version` on the **C engine only** is a NEW product face,
  recorded as such (T11 docs row): exit 0 + pinned version-string shape asserted by an
  explicit test row in `tests/test_c_rewrite_baseline.py`. The Python engine's
  loud-reject face is UNCHANGED and stays unchanged (VERIFIED: `blcc/driver.py` and
  `blcc/__main__.py` have no `--version` handling; the era face exists only at
  `blcc/cc_wrapper.py:100`, off the compile path). No silent face drift: the addition is
  priced here, tested here, and named in T11's ARCHITECTURE row.
- **Step 1 failing test:** baseline asserts (a) `c/build/blcc --version` succeeds with the
  pinned shape [named new face, F6], AND the golden corpus exists with rows whose object
  shas equal the sealed BC-1 manifest (assembled via GNU as ON VM350 at harvest time —
  oracle fidelity), AND (C2/F4) the harvest row count == 706 with zero kernel-tier skips.
- **Step 2 run and record FAIL:** `python3 -m pytest tests/test_c_rewrite_baseline.py -q`
  (no C binary, no corpus).
- **Step 3 minimal implementation:** Makefile + version/usage entry; harvest script dumps
  (asm text, object sha) per sealed object and writes the BC-2 corpus + its own manifest;
  record d66fbcd hygiene + sealed-face baseline in scratch evidence. No compiler stages.
- **Step 4 run and record PASS:** same command + planted-bad (delete corpus row → RED;
  C2/F4 mechanical non-vacuity row: harvest rows == 706 asserted, `pytest -rs` summary
  shows ZERO kernel-tier skips — a run with any recorded kernel-tier skip is NOT green).
- **Step 5:** `git add c/Makefile c/src/main.c c/src/test_main.c tests/test_c_rewrite_baseline.py scripts/harvest_asm_golden.py tests/fixtures/m8_asm_golden .gitignore` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: freeze baseline, C skeleton, golden asm corpus (BC-2)"`.

### T2 — Foundation: context, arena, diagnostics, source, argv

- **Files/Interfaces:** `c/include/blcc/{blcc,arena,diagnostic,source,argv}.h`,
  `c/src/{context,arena,diagnostic,source,argv}.c`. Reuse: §8 diagnostic format and the
  rc law (0/2/3) from blcc/driver.py verbatim as the pinned contract.
- **Step 1 failing test:** `tests/test_c_rewrite_foundation.py` — allocation ownership,
  diagnostic formatting, source offsets, joined/separate argv operands.
- **Step 2 run and record FAIL:** `python3 -m pytest tests/test_c_rewrite_foundation.py -q`.
- **Step 3 minimal implementation:** only the named interfaces + ownership rules.
- **Step 4 run and record PASS:** + planted allocation/diagnostic RED.
- **Step 5:** `git add c/include/blcc/arena.h c/include/blcc/diagnostic.h c/include/blcc/source.h c/include/blcc/argv.h c/include/blcc/blcc.h c/src/context.c c/src/arena.c c/src/diagnostic.c c/src/source.c c/src/argv.c tests/test_c_rewrite_foundation.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C foundation modules"`.

### T3 — Lexer + AST (parallel with T4 after T2)

- **Files:** `c/include/blcc/{token,ast}.h`, `c/src/lexer.c`, `c/src/ast.c`; test
  `tests/test_c_rewrite_lexer.py`. Reuse: escape/location laws from the T0-split lexer as
  the differential oracle; `tests/test_core_m2_lex.py` fixtures.
- **Step 1:** differential token/AST cases incl. invalid tokens + locations → RED
  (`python3 -m pytest tests/test_c_rewrite_lexer.py -q`).
- **Step 2:** record FAIL. **Step 3:** port lexer+AST constructors only.
- **Step 4:** PASS + planted bad escape/location RED.
- **Step 5:** `git add c/include/blcc/token.h c/include/blcc/ast.h c/src/lexer.c c/src/ast.c tests/test_c_rewrite_lexer.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: port C lexer and AST"`.

### T4 — Preprocessor

- **Files:** `c/include/blcc/preprocessor.h`, `c/src/{preprocessor,pp_text,pp_include,pp_expand,pp_eval,pp_predefines}.c`, `c/data/predefines.inc` GENERATED from `scripts/gen_predefines_table.py` (ONE macro table — extension of the generator, never a second source).
- **Step 1:** `-E` differential cases on the M1 differential inputs + generated-predefine
  byte checks → RED (`python3 -m pytest tests/test_c_rewrite_preprocessor.py -q`).
- **Step 2:** record FAIL. **Step 3:** port pp modules; generator emits the C table too.
- **Step 4:** PASS + planted macro-expansion RED.
- **Step 5:** `git add c/include/blcc/preprocessor.h c/src/preprocessor.c c/src/pp_text.c c/src/pp_include.c c/src/pp_expand.c c/src/pp_eval.c c/src/pp_predefines.c c/data/predefines.inc scripts/gen_predefines_table.py tests/test_c_rewrite_preprocessor.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: port C preprocessor"`.

### T5 — Parser, expressions, types, folding — WAVE T5a–T5e (split C2/F3)

Port surface (measured this session; DA-plan.md numbers identical): `types/type_map.py`
2,173; `expr_parser.py` 934; `parser/parser_core.py` 5,130; `parse_fold.py` 378 +
`memfold.py` 231. One task could never hold the ~400-line C-file law; each subtask is its
own RED-first task (Step 1 failing test → record FAIL → implement → record PASS +
planted-bad RED), differential vs the Python oracle, loud-rejection law preserved, C files
≤400 LOC each or a reason line (split scheduled), written inside the C-subset standing
constraint.

- **T5a — Types + layout** ← `type_map.py` (2,173). Files: `c/include/blcc/types.h`,
  `c/src/{types,type_layout}.c`. Step 1 RED: `tests/test_c_rewrite_types.py` (size/align/
  layout/fn-pointer/array differentials). Step 5: `git add c/include/blcc/types.h c/src/types.c c/src/type_layout.c tests/test_c_rewrite_types.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C type system (T5a)"`.
- **T5b — Expression parser** ← `expr_parser.py` (934). Files: `c/include/blcc/parser.h`,
  `c/src/expr_parser.c`. Step 1 RED: `tests/test_c_rewrite_expr_parser.py` (precedence/
  location/invalid-expr differentials). Step 5: `git add c/include/blcc/parser.h c/src/expr_parser.c tests/test_c_rewrite_expr_parser.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C expression parser (T5b)"`.
- **T5c — parser_core slice A: specifiers/declarations/declarators.** Files:
  `c/src/{parser,parser_decl}.c`. Step 1 RED: `tests/test_c_rewrite_parser_decl.py`
  (declaration differentials vs the oracle; census of the slice from `parser_core.py`
  recorded first). Step 5: `git add c/src/parser.c c/src/parser_decl.c tests/test_c_rewrite_parser_decl.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C parser declarations (T5c)"`.
- **T5d — parser_core slice B: statements/blocks/externals.** Files: `c/src/parser_stmt.c`.
  Step 1 RED: `tests/test_c_rewrite_parser_stmt.py` (stmt/block/control differentials).
  Step 5: `git add c/src/parser_stmt.c tests/test_c_rewrite_parser_stmt.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C parser statements (T5d)"`.
- **T5e — Constant folding** ← `parse_fold.py` + `memfold.py` (609). Files:
  `c/src/parse_fold.c`. Step 1 RED: `tests/test_c_rewrite_fold.py` (fold/overflow/
  i128-boundary differentials + planted wrong-fold RED at Step 4). Step 5: `git add c/src/parse_fold.c tests/test_c_rewrite_fold.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C constant folding (T5e)"`.

Wave closes when T5a–T5e are all committed (no parent-level commit beyond these;
top-level id T5 kept as the DESIGN module-table key).

### T6 — Statement/data codegen (asm-text emitter) — WAVE T6a–T6c (split C2/F3)

Port surface: `codegen/codegen_core.py` 3,489 + `data.py` 1,555 (measured this session).
Each subtask RED-first (failing differential → FAIL → implement → PASS + planted-bad),
asm-text byte-diff vs the Python oracle, C files ≤400 LOC or a reason line (split
scheduled), in-subset (standing constraint).

- **T6a — codegen_core slice A: function prologue + statement emitters.** Files:
  `c/include/blcc/codegen.h`, `c/src/{codegen,codegen_stmt}.c`. Step 1 RED:
  `tests/test_c_rewrite_codegen_stmt.py` (stmt-emitter byte-diffs + padding/section cases
  from the sealed corpus). Step 5: `git add c/include/blcc/codegen.h c/src/codegen.c c/src/codegen_stmt.c tests/test_c_rewrite_codegen_stmt.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C statement emitters (T6a)"`.
- **T6b — codegen_core slice B: calls/labels/sections remainder.** Files:
  `c/src/codegen_tail.c`. Step 1 RED: `tests/test_c_rewrite_codegen_tail.py` (call/label/
  section-class byte-diffs; census slice recorded from `codegen_core.py`). Step 5:
  `git add c/src/codegen_tail.c tests/test_c_rewrite_codegen_tail.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C codegen remainder (T6b)"`.
- **T6c — Data emission** ← `data.py` (1,555). Files: `c/src/data.c`. Step 1 RED:
  `tests/test_c_rewrite_data.py` (aggregate/padding/reloc-in-data byte-diffs). Step 4
  planted padding RED. Step 5: `git add c/src/data.c tests/test_c_rewrite_data.py` then
  `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C data emission (T6c)"`.

Deterministic ordering + explicit buffer ownership across the wave (v2 law kept). Wave
closes at T6a–T6c; id T6 kept for the DESIGN module table.

### T7 — Expressions, inline asm, runtime blob — WAVE T7a–T7c (split C2/F3)

Port surface: `expr_codegen/expr_emitter.py` 2,883 + `asmsub.py` 811 + `asmgen.py` 799 +
`runtime.py` 105 (measured this session). RED-first per subtask; differentials vs the
Python oracle; C files ≤400 LOC or a reason line (split scheduled); in-subset.

- **T7a — Expression emitter** ← `expr_emitter.py` (2,883). Files: `c/src/expr_codegen.c`
  (+ `c/src/expr_emit_tail.c` if the slice law needs a second file). Step 1 RED:
  `tests/test_c_rewrite_expr_emit.py` (expression byte-diffs incl. cast/i128/short-circuit
  classes). Step 5: `git add c/src/expr_codegen.c c/src/expr_emit_tail.c tests/test_c_rewrite_expr_emit.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C expression emitter (T7a)"`.
- **T7b — Inline asm** ← `asmsub.py` + `asmgen.py` (1,610). Files: `c/src/{asm_subst,asm_gen}.c`.
  Step 1 RED: `tests/test_c_rewrite_asm_inline.py` (substitution/gen differentials +
  planted asm-substitution RED at Step 4). Step 5: `git add c/src/asm_subst.c c/src/asm_gen.c tests/test_c_rewrite_asm_inline.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C inline asm (T7b)"`.
- **T7c — Runtime blob** ← `runtime.py` (105; RUNTIME_ASM + BUILTINS stay the ONE source
  of truth; the seven-pin table is UNMOVED). Files: `c/src/runtime.c`,
  `c/data/runtime_asm.inc` GENERATED via `scripts/gen_c_runtime.py`. Step 1 RED:
  `tests/test_c_rewrite_runtime.py` (runtime-byte comparison vs RUNTIME_ASM). Step 5:
  `git add c/src/runtime.c c/data/runtime_asm.inc scripts/gen_c_runtime.py tests/test_c_rewrite_runtime.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C runtime blob from single source (T7c)"`.

Wave closes at T7a–T7c; id T7 kept for the DESIGN module table.

### T8 — Driver, depfile, kbuild wrapper (still shelling to as/ld HERE — deleted at T11)

- **Files:** `c/include/blcc/{driver,depfile}.h`, `c/src/{driver,depfile,cc_wrapper}.c`,
  `c/bin/blcc`, `c/bin/blcc-cc`; test `tests/test_c_rewrite_driver.py`. Reuse:
  blcc/depfile.py writer law (gcc-measured write point), cc_wrapper §3.2 precedence
  ladder + ledger law verbatim. C3/S5: `driver.c` carries the NEW `--link-static` mode
  (the final path's link step, DESIGN §4.5 `blcc_link_static` engine — here only as the
  argv-parsed mode + arity law; the linker behind it lands at T10).
- **Step 1:** CLI/`-c`/`-E`/`--emit-asm`/`--link-static`/depfile/wrapper-ledger/
  failure-cleanup cases from `tests/test_driver.py`, `tests/test_depfile_m4.py`,
  `tests/test_cc_wrapper_m4.py`, PLUS the DESIGN §4.1 mode-arity REDs (C3/S5): `-E`/`-c`/
  link-one with n_ins 0 or ≥2 → rc 2 usage; `--link-static` with n_ins ≥ 1 where EVERY
  entry must end in `.o` — a .c/.o mix or any non-.o input → LOUD rc 2 naming the
  offending operand; missing `out_path` on `-c`/`--link-static` → rc 2. → RED
  (`python3 -m pytest tests/test_c_rewrite_driver.py -q`).
- **Step 2:** record FAIL. **Step 3:** port driver+wrapper; candidates under `c/bin/`.
- **Step 4:** PASS + planted wrapper-logging RED.
- **Step 5:** `git add c/include/blcc/depfile.h c/include/blcc/driver.h c/src/driver.c c/src/depfile.c c/src/cc_wrapper.c c/bin/blcc c/bin/blcc-cc tests/test_c_rewrite_driver.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C driver depfile wrapper"`.

### T9 — Internal assembler (G1): AT&T subset → ELF64 objects, sha-faithful

- **Files (one concern each):** `c/include/blcc/asm.h`, `c/src/asm/as_text.c`
  (line/directive parser), `c/src/asm/as_expr.c` (numeric/label/`1f` expressions),
  `c/src/asm/as_encode.c` (+ generated `c/data/opcode_table.inc`, script
  `scripts/gen_opcode_table.py` derived from the golden-corpus mnemonic census),
  `c/src/asm/as_obj.c` (ELF64 writer: sections, strtab/symtab order, reloc types —
  layout law DERIVED from golden objects). Test `tests/test_c_rewrite_assembler.py`.
- **Step 1 failing test:** assemble EVERY BC-2 golden text row with the C assembler and
  require sha256 == the sealed BC-1 manifest object sha (672/672 + lineage), in-process,
  no external `as` invoked (PATH stub asserts it).
- **Step 2 run and record FAIL:** `python3 -m pytest tests/test_c_rewrite_assembler.py -q`.
- **Step 3 minimal implementation:** grow the census → encode → write loop until corpus
  closes; each closed directive/mnemonic family is one commit-slice; `as_encode.c` carries
  a truthful LINES reason if the table file crosses 400.
- **Step 4 run and record PASS:** 672/672 sha-equal; planted-bad: corrupt one encode row,
  record RED, restore.
- **Step 5:** `git add c/include/blcc/asm.h c/src/asm/as_text.c c/src/asm/as_expr.c c/src/asm/as_encode.c c/src/asm/as_obj.c c/data/opcode_table.inc scripts/gen_opcode_table.py tests/test_c_rewrite_assembler.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: internal assembler, sha-faithful to sealed 672"`.

### T10 — Internal linker (G2): static ET_EXEC, BC-4/BC-5 contract

- **Files:** `c/include/blcc/linker.h`, `c/src/linker/{link_input,link_layout,link_reloc}.c`,
  `docs/ELF-LAYOUT.md`; test `tests/test_c_rewrite_linker.py` (C3/S4, lead decision: THE
  single name for this artifact, both documents). C3/S5: the multi-object legs run through
  the `--link-static` engine path (`blcc_link_static` in T8's `c/src/driver.c` →
  `blcc_link`: blob assembled ONCE and prepended, then ins[] in argv order, DESIGN
  §4.1/§4.5/§7).
- **Step 1 failing test:** link the M1 static-exe shape (RUNTIME_ASM blob + fixture TU)
  with the internal linker and RUN the binary (exit code/stdout law from
  `tests/test_asm_m1.py`); assert layout facts (ET_EXEC, entry `_start`, no dynamic
  section); relocation-subset from the census. PLUS the FOUR DESIGN §4.7
  symbol-resolution RED plants as named planned rows (C3/S4 — the RED legs that close
  BC-4's self-consistency≠correctness gap): `test_link_undefined_loud` (referenced
  symbol defined nowhere, blob included → LOUD rc 3 naming it), `test_link_strong_dup_loud`
  (same global STRONG in two inputs → LOUD rc 3 naming symbol + first definer),
  `test_link_weak_strong_resolves_strong` (strong def + weak def, any order → strong
  wins), `test_link_weak_weak_first_wins` (two weak defs → link, NO diagnostic, first in
  input order wins). PLUS (C3/S5) multi-object `--link-static` legs (blob + ≥2 `.o` in
  argv order, merged-by-flag-class layout per DESIGN §4.7) and the fixture-scale BC-4b
  run-the-linked-exe leg: link multiple objects, RUN the exe through a real
  `-c <fixture .i> -o out.o` whose object sha equals the oracle-built reference object
  for the same fixture (the Python engine at T10's stage — stage0 exists only from T12b;
  the full ~60-object BC-4b run against the stage0-built sha stays in T12c, DESIGN §7).
- **Step 2 run and record FAIL:** `python3 -m pytest tests/test_c_rewrite_linker.py -q`;
  the four §4.7 RED plants above are expected first failures — record each RED BY NAME
  beside the green (a plant that never went RED is not a plant).
- **Step 3 minimal implementation:** merge/apply/layout per BC-5, blob-first +
  argv-order multi-input merge (the `--link-static` contract, DESIGN §4.7 merged-layout
  law); refuse (LOUD, rc 3) any input class outside the sealed subset.
- **Step 4 run and record PASS:** + planted bad relocation-target RED.
- **Step 5:** `git add c/include/blcc/linker.h c/src/linker/link_input.c c/src/linker/link_layout.c c/src/linker/link_reloc.c docs/ELF-LAYOUT.md tests/test_c_rewrite_linker.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: internal linker (BC-4/BC-5)"`.

### T11 — Sealed era parity + product cutover (as/ld calls DELETED here)

- **Files:** `bin/blcc`, `bin/blcc-cc` (point to `c/build/*`, no Python fallback),
  `c/src/driver.c` (G3 deletion), `scripts/harvest_c_objs.py` (NEW, C2/F1 — see Step 1),
  `tests/test_c_rewrite_parity.py`, LEDGER.md, README.md, docs/ARCHITECTURE.md.
- **Precondition (C2/F4):** the §Standing-constraints External-state precondition runs
  FIRST and is recorded (706-stream count, symlink, gcc lab). Missing leg → BLOCKED.
- **C-path parity instrument (C2/F1, named):** `scripts/harvest_c_objs.py` — the
  `wb1_objs.py` lineage (named at `tests/test_core_m4waz2.py:9`) RE-POINTED from
  `python3 -m blcc` at the C binary (`c/bin/blcc`; post-cutover reached through `bin/blcc`):
  drives the C engine over the sealed streams at VM350, emits the same 6-field harvest
  rows, and feeds the UNCHANGED `tools/accept_guard.py` against the UNCHANGED
  `tests/fixtures/m4waz2/accepted-672-shas-m6o.json` manifest. THIS is the BC-1 proof
  through the shipped engine — the era suites cannot be it: their shared `blcc` helper
  execs `python3 -m blcc` (`tests/test_core_m4w1.py:39` — name/site fixed C3/L-7),
  `bin/blcc` is a 5-line sh wrapper, and
  `grep bin/blcc tests/` returns zero files, so the unchanged suites are labelled
  PYTHON-SIDE NO-REGRESSION legs — explicitly NOT "parity through the C path" (C2/F1).
- **Step 1 failing test:** `tests/test_c_rewrite_parity.py` drives (a) `scripts/harvest_c_objs.py`
  over the corpus → accept_guard clean against the exact m6o manifest (BC-1 through the C
  engine); (b) RC histogram + timer canary through `bin/blcc`; (c) the skip-posture and
  non-vacuity rows below; (d) no `as`/`ld` child process exists (PATH stubs + `/proc`
  self-audit). Expected RED pre-cutover (bin/blcc still execs `python3 -m blcc`).
- **Step 2 run and record FAIL:** `python3 -m pytest tests/test_c_rewrite_parity.py -q`.
- **Step 3 minimal implementation:** cut entry points; delete `_run_tool` as/ld calls;
  truthful docs/ledger rows only, including the **LEDGER/ARCHITECTURE row (C2/F1)**:
  *post-T11 the Python engine is RETIRED FROM THE PRODUCT PATH — `bin/*` execs
  `c/build/*`, no Python fallback; the `blcc/` package survives as a FROZEN differential
  oracle for the harness suites only (it still execs GNU as/ld in VM350 test-instrument
  context — dev-host furniture, outside the ruling's final-path scope); its removal is a
  later named decision, never a silent keep-live.* Plus the face-list row naming
  `--version` as the T1 C-only addition (C2/F6).
- **Step 4 run and record PASS:** Python-side no-regression run — full plain suite,
  `tests/test_core_m4waz2.py`, `tests/test_core_m6q22_doors.py` (valid `KERNEL_510`),
  `python3 tools/accept_guard.py selftest` — labelled as such (F1); PLUS the C-path
  harvest instrument green. Mechanical non-vacuity rows (C2/F4): harvest rows == 706
  (streams universe; the accepted face is the 672-row m6o manifest) AND `pytest -rs`
  summary shows ZERO kernel-tier skips recorded (`_HAVE` skip sites :779,:805,:843,:871,
  :905 all FIRED = vacuous = NOT green). PASS only with zero unexplained object moves/
  losses; otherwise STOP and name the delta. Push-gate + knut review after this commit
  (not performed by the plan).
- **Step 5:** `git add bin/blcc bin/blcc-cc c/src/driver.c scripts/harvest_c_objs.py README.md docs/ARCHITECTURE.md LEDGER.md tests/test_c_rewrite_parity.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: cutover to C blcc, external as/ld deleted"`.

### T12 — SEEDING + noa self-host fixed point (the no-external-tools proof) — WAVE T12a–T12c (split C2/F3)

Under the C-subset standing constraint (F3) the former "port every compiler module" wave
collapses: conformance is already true by construction and T12a only VERIFIES it. Split:
T12a conformance / T12b seed + noa legs / T12c fixed point — each its own RED-first task.

- **T12a — Subset-conformance VERIFICATION sweep** (not a re-port — standing constraint):
  compile EVERY `c/` source with the C `blcc` itself over the explicit file list; any gap
  is fixed COMPILER-side (seal event, `docs/C-SUBSET.md` updated, never a source
  exemption). Files: `tests/test_c_rewrite_subset.py` (+ the compiler fixes it forces).
  Step 1 RED (pre-sweep gaps exist by construction). Planted-bad: one source using an
  out-of-subset construct → RED, remove. Step 5: `git add tests/test_c_rewrite_subset.py docs/C-SUBSET.md` (+ the compiler fixes actually committed, staged explicitly) then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: C-subset conformance sweep (T12a)"`.
- **T12b — SEEDING + noa legs.** Files: `c/selfhost/` (the freestanding shim: syscall
  layer via inline asm — the §6 seven-pin table UNMOVED; close/lseek/etc. ride inline asm,
  not new builtins — plus file list + build recipe as an explicit argv manifest, no
  directory enumeration), `c/scripts/seed.sh` (VM350 gcc 11.4 static build →
  `blcc-stage0`), `tests/test_c_rewrite_seed.py`. Steps: RED seed test → build stage0 on
  VM350 → copy to noa (scp, fresh dir; containers untouched, NOTHING installed) → record
  S3/S4/S5 rows (UNVERIFIED → VERIFIED or BLOCKED). Step 5: `git add c/selfhost c/scripts/seed.sh tests/test_c_rewrite_seed.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: seeding + noa legs (T12b)"`.
- **T12c — Fixed point + the no-external-tools proof (F2 pinned).** Files:
  `c/scripts/selfhost.sh` (fixed-point recipe driven by `BLCC=`), `docs/SELFHOST.md`,
  `tests/test_c_rewrite_selfhost.py`. On noa: stage0 builds `blcc-self1` (stage0's gcc is
  a SEEDING act, outside the final path and outside this test's PATH); `blcc-self1` builds
  `blcc-self2` with **no PATH entry providing the FULL DESIGN §7 stub set: cc, gcc, clang,
  as, ld + python3 + sh** (C3/S6 — the set is every exec the final blcc could historically
  reach: base `bin/blcc` is `#!/bin/sh … exec python3 -m blcc`, VERIFIED in base, so the
  final path must survive the interpreter AND shell stubs too — dropping python3/sh drops
  a leg design-DA verified as necessary); the PATH-stub dir is
  KEPT (C2: it catches PATH-lookup regressions loudly); planted-bad (C3/S6): one recipe
  line execing `python3` or `sh` via PATH → stub hit = FAIL — record RED, remove; record
  all shas, build log,
  clean-rebuild; BC-4 self1==self2 byte-identical (or named + reviewed — never silent);
  parity smoke through self2; BC-4b RUN the linked executables (DESIGN §7: self1/self2
  each complete a real compile, exit 0 + object-sha equality asserted, not sampled —
  T10's fixture-scale leg is the same contract at smaller scale). Three mechanically
  closed proof legs (C2/F2 — PATH stubs alone are defeatable by absolute-path exec; these
  are not):
  1. **Static symbol law:** `nm` and `objdump -T` over stage0, self1 AND self2 assert ZERO
     references matching `execve|execvp|posix_spawn|fork|vfork|system|popen` — the static
     binary's closed symbol table makes this mechanical; a hardcoded
     `execve("/usr/bin/as",…)` regression cannot hide from it. Planted-bad: a stub
     `system()` call → symbol law goes RED, remove.
  2. **Grep row:** `c/scripts/selfhost.sh` + the argv manifest contain no `blcc-cc` and no
     tool name (cc/gcc/clang/as/ld) except the stub path — mechanically pricing that the
     wrapper/probe/sprod classes are OFF the recipe (VERIFIED: the recipe is argv-manifest
     direct-blcc).
  3. **`/proc` child audit** — T11's self-audit wording ported to the noa run: during the
     self1→self2 build the only processes are the shell and blcc itself.
  Any external-tool invocation on any leg = FAIL, no exceptions. Step 5: `git add c/scripts/selfhost.sh docs/SELFHOST.md tests/test_c_rewrite_selfhost.py` then `git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local commit -m "m8: no-external-tools self-host fixed point (T12c)"`.

Wave closes at T12a–T12c; id T12 kept for the DESIGN module table.

## Dependency order and parallelism

- Sequential spine: T0 (independent, first) → T1 → T2 → {T3 ∥ T4} → T5a→T5b→T5c→T5d→T5e
  → T6a→T6b→T6c → T7a→T7b→T7c → T8 (T8 may run in parallel with T6/T7 once T5 lands —
  driver depends on the interfaces, not codegen internals). Subtasks inside a wave are
  sequential (shared file family, fleet law); wave order = Python-module order of the
  measured port surface.
- T9 needs T1 (BC-2 corpus) and T6/T7 stable asm text; T10 needs T9; T11 needs
  T8+T9+T10; T12a needs T11 (the C engine must BE the product to sweep it); T12b needs
  T12a; T12c needs T12b + T11.
- Parallel waves (max 2 children, shared files disallowed in a wave): {T3,T4}, {T7b,T8},
  and T0 beside anything (Python-side only). T12a's prep (the `docs/C-SUBSET.md` feature
  census) may run in parallel with T9/T10.
- Two children touching one file are sequential regardless of dependency (fleet law).

## Reuse inventory (name it, don't rebuild it)

`blcc/runtime.py` RUNTIME_ASM+BUILTINS (ONE runtime truth, generated into C at T7);
`scripts/gen_predefines_table.py` → generated `pp_predefines_data.py` (extended to emit
`c/data/predefines.inc` at T4, T0 closes its hygiene row); `tools/accept_guard.py`
(the BC-1 checker, used unchanged as the T11 parity instrument);
`tests/test_core_m4waz2.py` sealed 672-object face (BC-1, byte freeze);
`blcc/depfile.py` writer law; `blcc/cc_wrapper.py` §3.2/§3.4 laws; M-series differential
suites as the oracle harness for T3-T8. Rejected beside-mechanisms: no second macro
table, no second runtime source, no second accept checker, no `as`/`ld` fallback path
kept behind a flag.

## Open questions — owner decisions (named, not papered over)

1. **§6 seven-pin builtin table.** Self-host needs close/lseek-class syscalls. Reading
   used here: table stays UNMOVED (leg `test_builtin_symbol_table_matches_seven_pin`
   stands); self-host I/O rides inline asm in `c/selfhost/`. Alternative: extend the
   table and move a sealed leg — needs an explicit ruling. RECOMMENDATION: don't move it.
2. **Scope of "no external tools" on the era-suite.** The wrapper's gcc delegation
   classes (.s/.S assembly, sprod, host-tier, ISA, try-run probes) stay on gcc. Reading
   used here: the ruling binds the FINAL SELF-HOST PATH (blcc builds blcc on noa); era
   reproduction instruments keep running on VM350 with binutils. If the owner wants the
   full era reproduction gcc-free too (internal .S assembler, internal host-tool tier),
   that is a materially larger scope — DECISION NEEDED. RECOMMENDATION: exclude, as read.
3. **BC-2 golden corpus placement**: in-repo compressed (recommended — it IS the
   assembler's sealed face once the oracle retires) vs evidence dir. Size: 672 texts,
   ~1-3 MB compressed. DECISION (small) NEEDED at T1.
4. **Build orchestration on the final path**: one shell line + explicit argv file list
   (recommended — a shell is process launch, not a compiler tool) vs growing blcc a
   `--build-self` mode (no readdir needed either way under the file-list reading).
5. **M9 allyesconfig scope** remains an open owner decision (carried, unchanged).
   RECOMMENDATION (added C2/F5): **DEFER** — a separate owner ruling after M8 GA; it is
   NOT scoped into M8 and must not be pulled in without that ruling.
6. **ELF personality** BC-5 (static non-PIE ET_EXEC) is a freeze choice; flag now if the
   owner wants otherwise, because moving it after T12 re-opens BC-4.

## Verification rows for this plan (what the lead can check)

- VERIFIED this session: base HEAD `d66fbcd…` + empty status; the external-tool call
  sites (driver.py as/ld commands, cc_wrapper gcc delegation, test_asm_m1.py `as`); the
  freestanding runtime (runtime.py `_start`, no crt); sealed 672 manifest exists and is
  sha256-per-object; VM350 gcc 11.4 + libc.a + binutils 2.38 present.
- UNVERIFIED (rows above): S3/S4/S5 noa-side feasibility; encode-table effort sizing is
  INFERRED from the corpus census, priced as the T9 growth loop, not a fixed estimate.
- VERIFIED in the C2 fix session (this revision): base HEAD `d66fbcd…` + empty
  `status --porcelain`; the F3 port-surface parse (`find blcc -name '*.py' | xargs wc -l`
  = 25,881 total; per-module numbers exactly as printed in the T5/T6/T7 wave headers and
  DA-plan.md); the F4 external state (706 stream files / 1,014 MB at
  `/home/claudecode/Blaha/.tmp/m4-plan/streams`; symlink
  `/home/claudecode/Blaha/.tmp/m6q23-build/.tmp/m4-plan -> /home/claudecode/Blaha/.tmp/m4-plan`
  present; lab `/home/claudecode/Blaha/.tmp/m4-w4-gate/build-gcc` present); the F6 face
  absence (no `--version` in `blcc/driver.py` / `blcc/__main__.py`; `blcc/cc_wrapper.py:100`
  is the only era face); the F1 instrument facts (`bin/blcc` is the 5-line sh wrapper,
  `grep bin/blcc tests/` = zero, `wb1_objs.py` lineage named at `tests/test_core_m4waz2.py:9`,
  `_HAVE` skip sites :288/:779/:805/:843/:871/:905).
- VERIFIED in the C3 fix session (this revision): base HEAD `d66fbcd…` + empty
  `status --porcelain`; `tests/test_core_m4w1.py:39` is `def blcc(args)` with the
  subprocess call at :41 (L-7 fix); `bin/blcc` is the 5-line `#!/bin/sh … exec python3 -m
  blcc` wrapper (the S6 stub-set rationale); DESIGN §4.1 arity law + §4.7 four RED-plant
  test names + §7 full stub set (cc, gcc, clang, as, ld, python3, sh) read from the
  cross-reference snapshot — DESIGN-v2.md itself NOT edited (parallel design-fix round).

RESULT
STATUS: DONE (REVISED-C3 — seams-gate findings S4/S5/S6 + S3 interim authority pinned in place)
ARTIFACT: /home/claudecode/Blaha/.tmp/m8-plan/cycle2/PLAN-v2.md
DID: v2 under the owner's "No external tools at all" ruling (external-tool inventory,
G1-G3, BC-1..BC-5, options A/B/C rec A+C, named+priced SEEDING, RED-first tasks, reuse
inventory, owner-decision OQs, hygiene rows in T0) PLUS the C2 fix round: F1 named C-path
harvest instrument (`scripts/harvest_c_objs.py`, wb1_objs lineage re-pointed at the C
binary → unchanged accept_guard + m6o manifest) + Python-engine LEDGER row + suite
re-labelling; F2 T12c static symbol law + grep row + /proc audit ported (PATH stubs kept);
F3 C-subset standing constraint from T2/T3 + T5a–e/T6a–c/T7a–c/T12a–c lettered RED-first
splits (ids T0–T12 preserved); F4 exact external-state preconditions + mechanical
706-row/zero-skip non-vacuity rows in T1 and T11; F5 OQ-5 recommendation (defer to a
post-M8-GA ruling); F6 `--version` pinned as a NAMED NEW C-only face with test row.
Mapping + DESIGN delta requests: §Revision log C2. PLUS the C3 seams-fix round: S4 single
T10 test name (`tests/test_c_rewrite_linker.py`, lead decision) with the four DESIGN §4.7
symbol-resolution RED plants named as planned rows; S5 `--link-static` priced in T8
(mode + §4.1 arity REDs) and T10 (multi-object legs + fixture-scale BC-4b run-the-linked-
exe); S6 T12c stub set = DESIGN §7 FULL set (cc/gcc/clang/as/ld + python3 + sh) in
precondition + planted-bad; S3 interim-authority line on the C-subset constraint pending
DESIGN's docs/C-SUBSET.md. Mapping: §Revision log C3; plan-side P3 rows: §Fix-at-touch
ledger (plan side).
VERIFY: the required title header phrase occurs once (the document title itself; counted
at revision time, deliberately not quoted here); the No External Tools section marker
occurs ≥1 (section untouched);
Step 5 commit rows = 23 — one per executable leaf (9 non-split top-level tasks + 14
lettered subtasks; wave parents close via their subtasks' commits)
(grep -c at close); last line is VERIFY_EXIT=0; base worktree HEAD
d66fbcd80c379282baede9e4d1966fb6def734f9, `status --porcelain` empty (no repo writes by
this leaf).
BLOCKERS: none. (Readings adopted where the ruling is open-textured: §Open-questions 1–2;
F6 resolved by NAMING the face, not by removing it.)
VERIFY_EXIT=0
