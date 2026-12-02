#!/usr/bin/env python3
"""m4_probe SELFTEST battery (card 12986 shelter law: every gate proves it
can go RED). Legs run the REAL instrument in subprocesses over a synthetic
objtree. Exit 0 all legs bite | 3 a leg is blind."""
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "m4_probe.py")


def _mk_universe(root, n_units):
    """Synthetic OBJTREE with n_units gcc -c recipes + link/binutils noise;
    returns the objtree path. Sources are stub .c files (never compiled by a
    real compiler in the RED legs — stub BLCC answers instead)."""
    obj = os.path.join(root, "obj")
    for i in range(n_units):
        rel = "d%02d/u%d.o" % (i % 4, i)
        d = os.path.join(obj, os.path.dirname(rel))
        os.makedirs(d, exist_ok=True)
        cmd = ("gcc -D__KERNEL__ -c -o %s %s\n" % (rel, "u%d.c" % i)).replace(
            "u%d.c" % i, os.path.join(obj, "d%02d" % (i % 4), "u%d.c" % i))
        open(os.path.join(d, ".u%d.o.cmd" % i), "w").write(
            "cmd_%s := %s\n" % (rel, cmd.strip()))
        open(os.path.join(d, "u%d.c" % i), "w").write("int u%d;\n" % i)
    os.makedirs(os.path.join(obj, "scripts"), exist_ok=True)
    open(os.path.join(obj, "scripts", ".noise.o.cmd"), "w").write(
        "cmd_noise := ar dcs a.b.o\n")
    open(os.path.join(obj, ".link.o.cmd"), "w").write(
        "cmd_link := ld -o vmlinux a.o b.o\n")
    return obj


def _run(env, *args):
    e = dict(os.environ, **env)
    return subprocess.run([sys.executable, TOOL] + list(args),
                          capture_output=True, text=True, env=e, timeout=300)


def main():
    root = tempfile.mkdtemp(prefix="m4probe-selftest-")
    fails = []

    def leg(name, cond):
        print(("LEG-OK   " if cond else "LEG-BLIND ") + name)
        if not cond:
            fails.append(name)

    # T1 universe derivation: units count, scripts/ + ld records excluded.
    obj = _mk_universe(root, 101)
    out = os.path.join(root, "out")
    r = _run({"M4W9_OBJ": obj, "M4W9_BLCC": "/bin/false"}, "universe", out)
    rows = [json.loads(l) for l in open(os.path.join(out, "universe.jsonl"))]
    leg("T1 universe==101, scripts+ld excluded (rc=%d n=%d)"
        % (r.returncode, len(rows)), r.returncode == 0 and len(rows) == 101)

    # T2 RED leg (E3): EMPTY objtree -> universe implausibly small -> rc 3.
    r = _run({"M4W9_OBJ": os.path.join(root, "empty"),
              "M4W9_BLCC": "/bin/false"}, "universe", out)
    leg("T2 E3 empty-universe RED (rc=%d)" % r.returncode, r.returncode == 3)

    # T3 RED leg (E3): probe-list names a unit absent from the universe.
    lst = os.path.join(root, "list")
    open(lst, "w").write("nosuch/foo.o\n")
    r = _run({"M4W9_OBJ": obj, "M4W9_BLCC": "/bin/false"},
             "probe-list", out, lst)
    leg("T3 E3 listed-unit-absent RED (rc=%d)" % r.returncode,
        r.returncode == 3)

    # T4 RED leg (E6): stub answers rc0 but writes NO object, >10 units ->
    # posture VACUOUS. (The P2 lineage: all-silently-FAIL inverted — objects
    # promised, none on disk.)
    stub = os.path.join(root, "stub.sh")
    open(stub, "w").write("#!/bin/sh\nexit 0\n")
    os.chmod(stub, 0o755)
    r = _run({"M4W9_OBJ": obj, "M4W9_BLCC": stub,
              "M4W9_LEDGERS": os.path.join(root, "led")}, "probe", out)
    leg("T4 E6 write-path-vacuous RED (rc=%d out=%s)"
        % (r.returncode, r.stdout.strip().splitlines()[-1] if r.stdout else ""),
        r.returncode == 6)

    # T5 GREEN control: stub WRITES the object -> posture self-check green.
    stub2 = os.path.join(root, "stub2.sh")
    open(stub2, "w").write('#!/bin/sh\nwhile [ $# -gt 0 ]; do\n'
                           '  [ "$1" = "-o" ] && { printf x > "$2"; exit 0; }\n'
                           '  shift\ndone\nexit 0\n')
    os.chmod(stub2, 0o755)
    out2 = os.path.join(root, "out2")
    r = _run({"M4W9_OBJ": obj, "M4W9_BLCC": stub2,
              "M4W9_LEDGERS": os.path.join(root, "led2")}, "probe", out2)
    leg("T5 green control posture rc0 (rc=%d)" % r.returncode,
        r.returncode == 0)

    # T6 RED_RE law: the accept.sh classes (incl. the W7 asm|pp additions)
    # MUST be extractable; a non-class line must NOT match.
    sys.path.insert(0, HERE)
    import m4_probe
    good = ("fs/x.c:3:4: sema: boom\ny.h:1:2: asm: ir\nz.c:9: pp: paste\n"
            "w.c:1: codegen: nope\nq.S:2:3: parse: nope")
    bad = "make: *** [Makefile:1] Error 2"
    hits = sum(1 for ln in good.splitlines() if m4_probe.RED_RE.match(ln))
    leg("T6 RED_RE extracts all 5 accept.sh classes, not make noise "
        "(hits=%d, noise=%s)" % (hits, bool(m4_probe.RED_RE.match(bad))),
        hits == 5 and not m4_probe.RED_RE.match(bad))

    if fails:
        print("M4PROBE-SELFTEST: UNMET")
        return 3
    print("M4PROBE-SELFTEST-OK: universe + 3 RED legs + control + RED_RE law")
    return 0


if __name__ == "__main__":
    sys.exit(main())
