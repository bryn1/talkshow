# blcc

A C compiler written in pure stdlib Python 3 that accepts a documented C
subset and emits x86-64 AT&T assembly, assembled and linked with the system
`as` and `ld` into static, freestanding ELF executables that run on Linux
x86-64. There is no libc: programs reach the kernel through raw syscalls
(implicit builtins `_sys_write`, `_sys_open`, `_sys_read`, `_sys_exit`,
`strlen`, `strcmp`), and the compiler ships its own `_start`.

## Program: goal and current phase

blcc is a compiler *for* Linux — and, on this branch, a compiler *of* Linux.
The v1 GA (2026-11-12) explicitly scoped kernel compilation out; the
`kernel` branch (MC 12404) supersedes that exclusion. The program's goal, as
stated in `LEDGER.md`: compile and link an UNMODIFIED Linux 5.10 LTS (x86_64)
with blcc for C and GNU `as`/`ld` for assembly and link, and BOOT the result
in QEMU. Host-side build tooling (kconfig, scripts, objtool) remains gcc's.

Milestones M0 (harness + gap report), M1 (GCC-grade preprocessor), M2 (full
C) and M3 (GNU extensions, inline asm) are CLOSED per their LEDGER rows. M4 —
multi-TU scale-up through the final link — has its LINK MILESTONE CLOSED: a
real `make` walk drives `blcc -c` over the kernel's C units through the
`bin/blcc-cc` wrapper, and the pinned full march at the current tip completes
rc=0 — blcc COMPILES AND LINKS an UNMODIFIED Linux 5.10.274 x86-64: vmlinux
26,383,016 B (ELF x86-64, statically linked), `bzImage` built, System.map
27,262 rows, zero compile REDs and UNDEF-refs 0 (receipts: the LEDGER's
W20c/W20d rows and their banked march and battery faces). BOOT IS
ACHIEVED: that blcc-built kernel boots in QEMU to an interactive shell —
serial `BLCC-HARNESS-OK` plus an echoed command round-trip from the busybox
initramfs, at the tinyconfig+virtio rung (receipts: LEDGER W21 boot-arc rows,
card 13375 verified). Machine-verified counts
live in LEDGER.md — this README deliberately hard-codes none beyond the
dated, tool-reproduced snapshot of §Project scale below, the dated
link-milestone receipt figures just named (pinned in the LEDGER), because
every other count moves each wave.

## Requirements

- Python 3, stdlib only — zero pip dependencies (no `requirements.txt`).
  The host reference is Ubuntu 22.04 with Python 3.10 (a 3.10 syntax ceiling
  is contract law). Running the test suite additionally needs `pytest` (a
  host test runner, never imported by the compiler — not a product dep).
- System GNU `as` and `ld` on `PATH` — invoked exactly as `as --64 -o <tmp>.o
  <file>.s` then `ld -static -o <output> <tmp>.o`.
- A Linux x86-64 host; other targets and ISAs are out of scope.

## Install and quickstart

No package to install — clone the repository (`https://github.com/bryn1/talkshow`)
and run the compiler from the repo root as a Python module, or use the thin
exec wrapper `bin/blcc` (forwards every argument, works from any directory).
Compile and run a sample — this is real, verified output on Linux x86-64:

    $ python3 -m blcc samples/hello.c -o /tmp/hello && /tmp/hello
    Hello, Linux from blcc

The `samples/` directory ships a pinned set of small programs whose exact
stdout bytes and exit codes the contract (§7) pins and the test suite
asserts end-to-end. Quoted `#include "..."` resolves includer-dir first.

## CLI

Two forms — the actual usage text the compiler prints (the `-c` object-mode
flag in the table below is not listed in it):

    python3 -m blcc <input.c> [-o <output>] [--emit-asm] [-v]
    python3 -m blcc -E <input.c> [-D name[=tokens]] [-U name]
           [-I dir] [-isystem dir] [-nostdinc] [-include file] [-std=X]

| Flag | Effect (contract §2) |
|---|---|
| `-o FILE` | output path — REQUIRED for compilation (omitting it is a loud exit 2) |
| `-c` | compile to the `-o` file as an object, stopping before the link — M4 kernel-integration mode; requires `-o`; `main` is a link-mode requirement, so a main-less TU compiles fine |
| `--emit-asm` | keep and print the emitted asm; also writes `<output>.s` beside the binary (still assembles and links) |
| `-v` | echo each external `as` / `ld` command before running it |
| `-E` | preprocess only: stream to stdout, or to the `-o` FILE; no `main` required |
| `-D name[=tokens]` / `-U name` | define/undefine macros after builtins; operands ride the same identifier reader as in-source directives |
| `-I dir` / `-isystem dir` | include search dirs; `#include <...>` resolves through these ONLY — no default system directories |
| `-nostdinc` / `-include file` | accepted no-op / force-include (CWD, then -I, then -isystem) |
| `-std=X` | selects the predefined-macro profile; accepted spellings are the driver's validation table (contract §2); unknown exits 2 |

Exit codes: `0` success; `2` compile or preprocessor error (a
`file:line:col: <phase>: <message>` diagnostic on stderr); `3` assembler or
linker failure (tool stderr passed through). Scratch lives under `.tmp/`.

Kernel-build integration rides `bin/blcc-cc`, a wrapper presenting blcc with
gcc-shaped argv: it classifies every option the kernel build emits
(delegate/ignore/probe/reject per its law) and never silently swallows one —
it is what the M4 kbuild walks run under (`CC=<repo>/bin/blcc-cc make ...`).

## Supported C

The exact supported/rejected line is owned by the LEDGER.md milestone rows, which
record each wave's measured accepts and rejects. `docs/ARCHITECTURE.md` §4/§5 pin
the GA-era baseline; where the kernel milestones have shipped constructs §4/§5
still list as rejects, the LEDGER rows are the current truth (the §4/§5 re-pin is a
tracked out-of-scope contract finding). In summary:

- The GA foundation: the integer types and interning rules, structs and
  fixed-size arrays of any rank, `typedef`/`enum`, functions, the statement
  forms, `switch`, the operator set, string literals, the pinned escape set.
- Shipped by the kernel milestones (each RED-first, gcc-twin tested): the
  full C preprocessor (M1); unsigned types, unions, bitfields, designated
  initializers, compound literals, statement expressions, `goto`/labels,
  `volatile`, variadic calls, the ternary family (M2); GNU inline asm with
  constraints and asm-goto (M3); multi-TU object compilation via `-c`,
  function-pointer declarators/values/calls, `_Bool`, `__int128`, struct
  assignment as a measured block copy, the comma operator, `__auto_type`,
  `fallthrough;`, the attribute/section laws (M4).
- `float`/`double` remain storage-only: value-level arithmetic is a LOUD
  DEFERRED diagnostic naming the construct.
- Anything outside the shipped subset fails LOUD (exit 2, construct named);
  guessing codegen is the one failure mode the design forbids.

## Preprocessor

GCC-grade preprocessing built to the oracle's measured behavior: the full
directive set with macro-expanded `#include` operands, GNU variadic macros,
`#` stringify, `##` paste per the measured oracle law, blue-paint recursion
hiding, and the gcc cpp 64-bit-wide `#if` value model. Predefines are
GENERATED DATA captured from the pinned gcc oracle per `-std` profile. Every
option spelling the reference kernel build emits is classified against gcc
in the contract §2 inventory: preprocessing-surface spellings are
measured-equal, unshipped cc-phase flags exit 2 naming the flag — never a
silent pretend-support.

## Kernel testbed

`scripts/kernel-harness/HARNESS.md` documents the pinned testbed: an
upstream-unmodified linux-5.10 tree with a busybox static initramfs, a gcc
reference build that boots in QEMU printing `BLCC-HARNESS-OK`, and the
artifact paths. GCC-differential tests run kernel-tier legs when `KERNEL_510`
names a linux-5.10 tree; unset, they skip and the suite stays green.

## Tests

    python3 -m pytest tests/ -q

Unit files per pipeline stage, end-to-end runs of every §7 sample asserting
exact stdout and exit codes, negative suites asserting the loud-diagnostic
contract, per-fix-cycle regression files, the M3/M4 batteries with sealed
accepted-object fixtures, and the GCC-differential suite (kernel-tier legs
under `KERNEL_510`). Deterministic, no third-party deps. The suite grows
every wave — machine-verified counts live in LEDGER.md.

## How evidence is tracked

- `LEDGER.md` — the authoritative ledger: milestone close rows, per-wave
  receipts, sealed accepted-object fixtures, the WALK-PIN row naming the
  current first wall, and every live count.
- `docs/ARCHITECTURE.md` — the pinned executable contract, versioned in git
  history (repo history is the version store).
- `docs/CODELAYOUT.md` — the engine's file-layout doctrine — the LADDER (owner
  doctrine, amended 2026-12-16; the original 1-function-per-file law SUPERSEDED
  and kept there as history), the map of the splits that shipped under the
  original law, and what each wave's proof means.
- `docs/KERNEL-GAPS.md` — the M0b corpus gap-sweep report;
  `scripts/kernel-harness/HARNESS.md` — harness legs, hashes, boot proof.
- Per-wave evidence transcripts and verdict files live outside the repo
  (host evidence dirs referenced by the Mission Control card named in each
  LEDGER row); sealed expectations ride as fixtures under `tests/fixtures/`.

## Clean code: the LADDER (owner doctrine, amended 2026-12-16)

The engine tree is laid out to **owner doctrine, amended 2026-12-16**: the
original 1-function-per-file law (owner ruling 2026-12-15, verbatim: *"Clean
code audit with 1 function per file doctrine, tech writer for documentation
and readme/about and then defconfig."*) was challenged after the W23 split
program and re-formed as **the LADDER** — the owner's ruling request,
verbatim: *"recommendation with the ladder, make sure a subagent updates the
skill and makes it a new version"* (2026-12-16; record card MC 12404.14). The
original law is **SUPERSEDED** (replace-not-delete): its seven mechanical
split-waves shipped first under it (LEDGER rows M4 W23b–W23h, all
`MOVED=EMPTY`) and stand as history. The rungs, verbatim from the doctrine's
canonical home — `coding-discipline` skill v1.9.0, §"The LADDER"
(`/home/claudecode/agent-town/agents/_shared/skills/coding-discipline/SKILL.md`):

1. **A file is one cohesive concern, one level of abstraction, readable
   top-to-bottom.** That is the actual clean-code rule — cohesion, not a
   counting game.
2. **Size alarm ~400 lines:** over it, split OR carry a reason line in the
   file's first lines (the existing hygiene gate enforces this).
3. **Giant classes decompose by sub-concern** (mixins / collaborator modules
   along concern seams) — the decomposition 1-fn-per-file never forced; this
   is where real dirt lives.
4. **"One function per file" is the DEFAULT SHAPE for extracted,
   self-contained helpers** — not a universal law.

The shipped splits are mechanical and **proved** behavior-neutral: after
every wave the kernel-object harvest is byte-identical to the sealed accepted
face (the harvest's `MOVED` set is empty — the compiler emits exactly the
same machine-code bytes as before the split). See
[`docs/CODELAYOUT.md`](docs/CODELAYOUT.md) for the amended doctrine in full,
the shipped-splits map, and the program's closing status; the per-wave
receipts live in `LEDGER.md`. The clean-code program is CLOSED; the M6
defconfig program rides on it: the 2026-12-17 M6a recon compiled
743/2,567 defconfig leaf `.o` targets and mapped 25 first-wall doors, engine
UNMOVED (dated receipt: the `LEDGER.md` row M6a; card MC 12404.15).

## Project scale (measured 2026-12-11T23:03Z)

One timed run at this tree of the reproduce command below — the tool
folds this build host's harness session store for this project directory
(`assistant/message` rows carry PER-CALL token usage; the tool's docstring
spells the row semantics):

```
SESSIONS=283
SUBAGENT-SESSIONS=280
MODEL-CALLS=42168
TOKENS-READ=5832630922
TOKENS-CACHED=5650972626
TOKENS-FRESH=181658296
TOKENS-WRITTEN=37745928
```

Reproduce: `python3 tools/project_stats.py` (stdlib Python 3.10; zstd via
`zstdcat`; exactly these seven rows, exit 0, ~10 s). One honest note: these
counts cover this build host's harness session store for this project
directory only — verifier judge calls and other harnesses are excluded.

## Scope and limits

- Static, non-PIE freestanding ELF for Linux x86-64 only — no PIE or dynamic
  linking, no other targets or ISAs. Freestanding: no libc and no bundled
  system headers; a missing header is a loud preprocessor diagnostic.
- The kernel LINK is CLOSED: at the current tip the pinned march compiles
  and links a blcc-built vmlinux, `bzImage` and System.map of an
  UNMODIFIED Linux 5.10.274 x86_64 (§Program above; receipts in the
  LEDGER's W20c/W20d rows). BOOT IS ACHIEVED at the tinyconfig+virtio rung:
  the blcc-built vmlinux boots in QEMU to an interactive shell with serial
  proofs (`BLCC-HARNESS-OK` + command round-trip; LEDGER W21 boot-arc rows).
  Host-side kbuild tooling (kconfig, scripts, objtool)
  remains gcc's, as stated in §Program.
- GA-era exclusions listed in `docs/ARCHITECTURE.md` §4/§5 are superseded by the
  kernel milestones; the retirement is recorded in the LEDGER rows named above,
  not in the §4/§5 contract text; apart from the dated §Project scale snapshot
  above (reproducible there), this README restates no live count.
