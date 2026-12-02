#!/usr/bin/env python3
# LINES reason: the selftest battery is ONE fixture + the §8 six planted
# classes over it; splitting the plants from the fixture would let a plant
# and the corpus it prices drift apart.
"""DC-v4 SELFTEST battery (plan-m4.md §8 battery law, card 12986 shelter law):
GREEN on honest synthetic traffic + the SIX planted RED classes — every gate
must prove it can go RED. Each plant mutates a COPY of the ledger, never the
fixture. Exit: 0 all legs bite | 3 a leg is BLIND (then the instrument is not
trusted and the wave stops).

Run: python3 tools/dc_check_v4.py selftest  (or this file directly).
"""
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from dc_check_v4 import check  # noqa: E402  (the checker under test)


def _mk_corpus(root):
    """Synthetic objtree + honest delegate ledger covering every class the
    classifier can answer: sprod, asm(.S), isa, host (excluded), blcc-path
    (no class), binutils record (excluded) — plus the path-law face."""
    b = os.path.join(root, "build")
    rows = [  # (cmd-file rel [dot-files are kbuild's shape], argv, class)
        ("kernel/.__bounds.s.cmd",
         "gcc -Wp,-MMD kernel -c -S -o kernel/bounds.s kernel/bounds.c",
         "sprod"),
        ("arch/x86/entry/._entry_64.o.cmd",
         "gcc -D__KERNEL__ -c -o arch/x86/entry/entry_64.o arch/x86/entry/entry_64.S",
         "asm"),
        ("usr/._initramfs_data.o.cmd",
         "gcc -D__KERNEL__ -c -o usr/initramfs_data.o usr/initramfs_data.S",
         "asm"),
        ("arch/x86/boot/._a20.o.cmd",
         "gcc -D__KERNEL__ -m16 -c -o arch/x86/boot/a20.o arch/x86/boot/a20.c",
         "isa:-m16"),
        ("tools/objtool/._check.o.cmd",
         "gcc -O2 -c -o tools/objtool/check.o tools/objtool/check.c",
         "host"),
        ("init/._main.o.cmd",
         "gcc -D__KERNEL__ -c -o init/main.o init/main.c",
         "blcc-path"),
        ("kernel/._vmlinux.ar.cmd",
         "ar dcs kernel/built-in.a kernel/main.o",
         "binutils"),
    ]
    ledg = []
    for rel, cmd, cls in rows:
        p = os.path.join(b, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, "w").write("cmd_%s := %s\n\n" % (rel.split(".")[-2], cmd))
        if cls in ("asm", "sprod", "isa:-m16"):
            tgt = cmd.split(" -o ")[1].split(" ")[0]
            # THE 5-field ledger grammar (wrapper §3.4), verbatim shape:
            ledg.append("delegate %s %s §3.4x rc0" % (tgt, cls))
    open(os.path.join(root, "deleg.log"), "w").write("\n".join(ledg) + "\n")
    open(os.path.join(root, "host.txt"), "w").write("tools/objtool/check.o\n")


def _run(build, ledg, hosts):
    import contextlib
    import io
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = check(build, ledg, hosts)
    return rc, buf.getvalue()


def main():
    root = tempfile.mkdtemp(prefix="dcv4-selftest-")
    _mk_corpus(root)
    b = os.path.join(root, "build")
    l = os.path.join(root, "deleg.log")
    h = os.path.join(root, "host.txt")
    fails = []

    def red(name, mutate, needle):
        led = os.path.join(root, "plant.log")
        open(led, "w").write(mutate(open(l).read()))
        rc, out = _run(b, led, h)
        if rc == 1 and needle in out:
            print("PLANT-RED-OK  %s" % name)
        else:
            fails.append("%s: rc=%d out=%s"
                         % (name, rc, out.replace("\n", "|")))
            print("PLANT-BLIND   %s (rc=%d)" % (name, rc))

    rc, out = _run(b, l, h)
    if rc != 0:
        fails.append("GREEN leg went RED: %s" % out.replace("\n", "|"))
    print("GREEN rc=%d %s" % (rc, out.splitlines()[0] if out else ""))

    # PATH-NORMALISATION LAW: every target ABSOLUTE under the corpus root is
    # the same pair — abs spelling must not fork the diff (F-c4-1/F-B).
    abspath_led = os.path.join(root, "abs.log")
    lines = []
    for line in open(l):
        f = line.split()
        if f[0] == "delegate":
            t = f[1] if os.path.isabs(f[1]) else os.path.join(b, f[1])
            lines.append(" ".join(["delegate", t] + f[2:]))
    open(abspath_led, "w").write("\n".join(lines) + "\n")
    rc, out = _run(b, abspath_led, h)
    if rc != 0:
        fails.append("PATH-NORM leg reddened on abs spelling: %s" % out)
    print("PATH-NORM-ABS rc=%d" % rc)

    red("RED-1 class-mismatch (entry_64 asm->host; the DA-c3 plant v3 passed)",
        lambda t: t.replace("entry_64.o asm", "entry_64.o host"),
        "CREEP-CLASS-MISMATCH: arch/x86/entry/entry_64.o")
    red("RED-2 dropped sprod row (partial ledger face)",
        lambda t: "\n".join(ln for ln in t.splitlines()
                            if "bounds.s" not in ln) + "\n",
        "CREEP-KERNEL-DROPPED: kernel/bounds.s")
    red("RED-3 garbage line", lambda t: t + "nonsense junk row\n",
        "CREEP-MALFORMED-LEDGER-LINE")
    red("RED-4 4-field delegate (MISSING-TARGET shape, anti-masking)",
        lambda t: t + "delegate  sprod §3.4 rc2\n",
        "CREEP-MALFORMED-LEDGER-LINE")
    red("RED-5 probe row leaked into the delegate ledger",
        lambda t: t + "probe try-run-cc gcc -fooble rc1\n",
        "CREEP-MALFORMED-LEDGER-LINE")
    red("RED-6 host-class traffic delegated (+host note)",
        lambda t: t + "delegate tools/objtool/check.o host §3.1 rc0\n",
        "CREEP-UNDECLARED-DELEGATION: tools/objtool/check.o")
    if fails:
        print("DCV4-SELFTEST: UNMET")
        for f in fails:
            print("  FAIL " + f)
        return 3
    print("DCV4-SELFTEST-OK: green + path-law + 6 planted RED classes all bite")
    return 0


if __name__ == "__main__":
    sys.exit(main())
