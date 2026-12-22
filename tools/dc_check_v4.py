# LINES reason: this file is the ONE §8 DC-v4 law (classifier + PAIRS +
# parser); splitting the law across files would let the parts drift apart.
# The selftest battery lives in dc_check_v4_selftest.py (one concern each).
#!/usr/bin/env python3
"""DC-v4 — the delegate-ledger PAIRS checker (plan-m4.md v4 §8), RECONSTRUCTED
and SHELTERED under git by M4-CLOSE W9 COMMIT-0 (card 12986).

PROVENANCE (destruction incident): the original out/creep_check_v4.py lived in
host scratch `.tmp/m4-plan-v4/out` and was destroyed mid-W8 together with its
scratch home by a host antagonist (inventory m4-w8-verdict.md; W8 bridged the
gap with the byte-identity substitution law — walk ledger byte-identical to
W7's rc0'd ledger). The fleet ruling (m4-w8-close.md): promote the fleet
instruments INTO this repo — scratch is reachable by the antagonist, git is
not. Reconstructed from plan §8 (the FROZEN spec), the kb-stored behavioral
laws, the surviving consumers (blcc/cc_wrapper.py grammar, its ISA lockstep
literal, tests/test_cc_wrapper_m4.py w10/w16), and the W-era verdict DC rows.
Name moves to dc_check_v4.py (the scratch name's untracked path is retired);
every historical `creep_check_v4.py <build> <ledger> [hostlist]` invocation
maps 1:1 onto this CLI.

SPEC (plan §8 — v3 POSITIVE-shape classifier KEPT verbatim, argv[0]-agnostic):
  classify(argv): probe-shape (print*/--version/stdin//dev/null) -> probe;
  .S source -> asm; -S + `-o …​.s` -> sprod; no -D__KERNEL__ -> host; ISA hit
  -> isa:<sorted hits>; target = the `-o` operand. The ladder ORDER is the
  shipped wrapper's L4 table (probe-guard -> asm -> sprod -> host -> isa):
  checker and producer classify with ONE law or every isa row would false-
  CLASS-MISMATCH. binutils/tool-name records (ar/ld/objcopy/objtool/… — argv0
  only for THIS exclusion, never for classification) and non-CC-shape records
  (no -c, no -o target) are never CC-legs. Four v4 laws:
  1. PAIRS LAW — the diff keys on (target, class) PAIRS: expected-uncoversed
     -> CREEP-KERNEL-DROPPED (target absent) / CREEP-CLASS-MISMATCH (present,
     wrong class); observed-extra -> CREEP-UNDECLARED-DELEGATION. Any row rc1.
  2. LOUD-GARBAGE LAW — EVERY non-grammatical ledger line is
     CREEP-MALFORMED-LEDGER-LINE rc1: garbage rows, <5-field delegate rows
     (the wrapper's MISSING-TARGET shape is 4 fields — anti-masking), and
     probe-grammar lines in the delegate ledger (ledger-class leak).
     LAST-WRITER-WINS dedup per target (parallel-make reruns; W0 F-c4-2b).
  3. PATH-NORMALISATION LAW — targets re-spelled corpus-root-relative on BOTH
     sides before comparison (W0 F-c4-1: strip the corpus ROOT, never its
     parent — a foreign scratch dir must not fork the frozen lists).
  4. HOST-TRAFFIC LAW — the host-out-of-scope list (49 rows, §0.1: host
     traffic never sees the wrapper) is SUBTRACTED from the derived set; a
     host-list target appearing in the ledger anyway -> UNDECLARED + host note.
  KB-STORED LAW (fleet memory d27bf215, identity-screens/dc-v4): the checker
  is WHOLE-CORPUS — a PARTIAL ledger (targeted makes after a stopped walk)
  emits false CREEP-KERNEL-DROPPED rows; concatenate walk + targeted delegate
  ledgers into ONE file before checking. The same kb fact's residue classes
  (objtool host objects, init/version.o UTS face, usr/initramfs_data.o packed
  blob) belong to the cross-kbuild-dir byte-IDENTITY screens: they are
  CLASSIFIED there, never silently skipped — for DC-v4 they are ordinary
  rows: objtool hosts are the host-list class; initramfs_data/vdso lds legs
  ride the asm class; version.o is a normal kernel-tier leg. Nothing skips.

usage: dc_check_v4.py <build-dir> <delegate-ledger> [host-out-of-scope-file]
       dc_check_v4.py selftest          (GREEN leg + the planted RED battery;
                                         an instrument that never went RED is
                                         not a check — §8 battery law)
exit: 0 clean | 1 any CREEP row | 2 usage/preflight | 3 selftest unmet.
"""
from __future__ import annotations

import os
import sys

ISA = ("-m16", "-m32", "-mregparm", "-march=i386", "-march=i16",
       "-fpic", "-fPIC", "-fPIE", "-fpie", "-Wa,")
BINUTILS = ("ar", "ld", "ld.lld", "objcopy", "objtool", "strip", "nm",
            "ranlib", "readelf", "objdump", "gcc-ld", "ld.old")
HERE = os.path.dirname(os.path.abspath(__file__))
HOST_DEFAULT = os.path.join(HERE, "host-out-of-scope-v4.txt")


def classify(argv):
    """The §8/v3 positive-shape classifier — wrapper L4 ladder, verbatim."""
    target = ""
    o_idx = -1
    kernel = sflag = printtok = vflag = False
    cin = False
    src_S = False
    isa_hits = set()
    for i, a in enumerate(argv):
        if a == "-o" and i + 1 < len(argv) and o_idx < 0:
            o_idx = i + 1
            target = argv[i + 1]
            continue
        if a == "-S":
            sflag = True
        elif a == "-D__KERNEL__":
            kernel = True
        elif a.startswith("-print-"):
            printtok = True
        elif a == "--version":
            vflag = True
        elif a in ("/dev/null", "-"):
            cin = True
        elif a.startswith(ISA):
            isa_hits.add(a)
        elif not a.startswith("-") and i != o_idx and a.endswith(".S"):
            src_S = True
    if printtok or vflag or cin:
        return "probe", target
    if src_S:
        return "asm", target
    if sflag and target.endswith(".s"):
        return "sprod", target
    if not kernel:
        return "host", target
    if isa_hits:
        return "isa:" + ",".join(sorted(isa_hits)), target
    return "", target


def norm_target(t, build_dir):
    """PATH-NORMALISATION LAW: strip the corpus ROOT (never its parent)."""
    root = os.path.abspath(build_dir)
    t = os.path.abspath(t) if os.path.isabs(t) else t
    if t.startswith(root + os.sep):
        return t[len(root) + 1:]
    return t


def _cmd_argv(path):
    txt = open(path, encoding="utf-8", errors="replace").read()
    i = txt.find(" := ")
    if i < 0:
        return None
    block = txt[i + 4:].split("\n\n", 1)[0]
    cmd = " ".join(l.rstrip("\\").rstrip() for l in block.splitlines()
                   if l.strip())
    try:
        import shlex
        return shlex.split(cmd)
    except ValueError:
        return None


def derive_expected(build_dir):
    """Every CC-compile-shape cmd record in the objtree, classified; tool-name
    records (ar/ld/objcopy/objtool/… — argv0 is read ONLY for this exclusion)
    and non-CC-shape records are never CC-legs. Compile shape (reconstruction,
    pinned by the cross-check leg: exact 20==20 on the W8 walk objtree):
    (a) -c in argv (plain compiles: kernel C, .S asm, isa legs, host C);
    (b) -E with a .S source (the cpp_lds legs — output via argv target, the
        wrapper saw them asm-delegated: 3 lds rows);
    (c) -S with a `.s` target (the sprod legs: bounds/asm-offsets/devicetable);
    bison/flex/fixdep/link records answer NONE of these and stay out."""
    out = {}
    for root, _dirs, files in os.walk(build_dir):
        for f in files:
            if not (f.startswith(".") and f.endswith(".cmd")):
                continue
            argv = _cmd_argv(os.path.join(root, f))
            if not argv or os.path.basename(argv[0]) in BINUTILS:
                continue
            cls, target = classify(argv)
            if not cls or cls == "probe" or not target:
                continue                      # blcc path / probe shape / no -o
            if not ("-c" in argv
                    or ("-E" in argv and any(a.endswith(".S") for a in argv))
                    or (cls == "sprod")):
                continue                      # not a compile leg (link/tool)
            out[norm_target(target, build_dir)] = cls

    # ACCEPT-RUNG link-pass asm temps (M6o {DOOR-14}, LEAD RULING 03:5xZ, the
    # corrected LOCATION): the kbuild kallsyms 2-pass assembles
    # .tmp_vmlinux.kallsyms{1,2}.S (emitted by the HOST scripts/kallsyms tool)
    # with a builtin AS rule that writes NO .cmd file, so the .cmd walk above
    # cannot see them — yet the shipped wrapper DID see them and §3.4-asm-
    # DELEGATED them to gcc-as (observed in the delegate ledger). They surface
    # ONLY when the vmlinux LINK SUCCEEDS (m6n was UNDEF-26-blocked so this
    # pass never ran). Declare them expected class "asm" (present in build_dir
    # as .o). This is kernel-tier wrapper-delegated asm, NOT host-out-of-scope
    # traffic (§0.1): the host list would mislabel it "host crossed boundary".
    for name in os.listdir(build_dir):
        if (name.startswith(".tmp_vmlinux.kallsyms")
                and name.endswith(".o")
                and os.path.isfile(os.path.join(build_dir, name))):
            out[name] = "asm"
    return out


def parse_ledger(path):
    """LOUD-GARBAGE LAW: returns (pairs, malformed). No silent skips."""
    pairs, malformed = {}, []
    with open(path, encoding="utf-8", errors="replace") as fh:
        for ln, line in enumerate(fh, 1):
            line = line.rstrip("\n")
            if not line.strip():
                continue                      # blank line is not a row (file artifact)
            fields = line.split()
            if fields[0] == "probe":
                malformed.append("CREEP-MALFORMED-LEDGER-LINE:%d probe-class "
                                 "row in the DELEGATE ledger %s" % (ln, line))
                continue
            if fields[0] != "delegate" or len(fields) < 5 \
                    or not fields[4].startswith("rc"):
                malformed.append("CREEP-MALFORMED-LEDGER-LINE:%d %s" % (ln, line))
                continue
            # last-writer-wins dedup (W0 F-c4-2b): reruns of a target are
            # legal traffic; the LAST row for a target is the verdict.
            pairs[fields[1]] = (fields[1], fields[2], fields[4], ln)
    return pairs, malformed


def check(build_dir, ledger, host_list):
    host = set()
    if host_list and os.path.exists(host_list):
        host = {ln.strip() for ln in open(host_list)
                if ln.strip() and not ln.startswith("#")}
    expected = derive_expected(build_dir)
    for t in host:
        expected.pop(norm_target(t, build_dir), None)   # HOST-TRAFFIC LAW
    observed, malformed = parse_ledger(ledger)
    # BOTH sides re-spelled corpus-root-relative BEFORE any comparison (§8-3):
    obs = {norm_target(t, build_dir): cls
           for t, (t2, cls, rc, ln) in observed.items()}
    rows = list(malformed)
    for t, cls in sorted(expected.items()):
        nt = norm_target(t, build_dir)
        if nt not in obs:
            rows.append("CREEP-KERNEL-DROPPED: %s expected=%s" % (nt, cls))
        elif obs[nt] != cls:
            rows.append("CREEP-CLASS-MISMATCH: %s expected=%s observed=%s"
                        % (nt, cls, obs[nt]))
    for t, cls in sorted(obs.items()):
        nt = norm_target(t, build_dir)
        if nt in expected:
            continue
        note = " (+host-class traffic crossed the boundary §0.1)" if nt in host \
            else ""
        rows.append("CREEP-UNDECLARED-DELEGATION: %s observed=%s%s"
                    % (nt, cls, note))
    print("DC-V4: expected=%d observed=%d host-subtracted=%d"
          % (len(expected), len(obs), len(host)))
    for r in rows:
        print(r)
    rc = 1 if rows else 0
    print("DCV4_RC=%d" % rc)
    return rc


# --------------------------------------------------------------------------
# selftest entry — the GREEN leg + the §8 planted RED battery ×6 live in
# dc_check_v4_selftest.py beside this file (an instrument that never went RED
# is not a check — §8 battery law).
# --------------------------------------------------------------------------
if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "selftest":
        sys.path.insert(0, HERE)
        import dc_check_v4_selftest  # noqa: E402
        sys.exit(dc_check_v4_selftest.main())
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(2)
    if not os.path.isdir(sys.argv[1]) or not os.path.isfile(sys.argv[2]):
        print("DC-V4: build-dir/delegate-ledger must exist")
        sys.exit(2)
    hosts = sys.argv[3] if len(sys.argv) > 3 else \
        (HOST_DEFAULT if os.path.exists(HOST_DEFAULT) else None)
    sys.exit(check(sys.argv[1], sys.argv[2], hosts))
