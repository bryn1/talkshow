#!/usr/bin/env python3
"""walk_quote_pin selftest — every RED leg PLANTED (a check that never went
RED is not a check; same battery law as the W9 trio accept_guard/dc_check_v4/
m4_probe). Card 12404.2.195 (W11 COMMIT-0), gate-routed per W10 gate FINDING 1.

Legs: GREEN control; PLANTED-WRONG-QUOTE (the gate's own 9999:99 experiment —
must go rc6 NAMING both texts); newest-row-wins (history pins never shadow
the CURRENT one); E3 missing marker; E4 vacuous walk log; E2 unreadable input.
exit 0 = all legs bite per contract (prints WQP-SELFTEST-OK).
"""
import os
import sys
import tempfile

import walk_quote_pin as wqp

GOOD = ("kernel/events/core.c:7243:56: sema: global initializer must be an "
        "integer/char constant or address-of-global (§4), found 'construct'")

LEDGER_TMPL = """# LEDGER
## history row (SUPERSEDED — DO NOT USE as pin):
old sealed pin `kernel/events/core.c:9122:584: sema: called object is not a
'function' or a 'function pointer' (§8), found 'call'` — history, stays.
## RE-ANCHOR row:
the CURRENT pin = NEW first-RED `{quote}` (class sema, SAME unit); timer pin
rides the walk receipt; history rows stay HISTORY.
"""


def _w(name, text, d):
    p = os.path.join(d, name)
    with open(p, "w", encoding="utf-8") as fh:
        fh.write(text)
    return p


def main():
    fails = []

    def leg(name, want, got, detail=""):
        ok = want == got
        print("%-28s want rc=%d got rc=%d %s %s"
              % (name, want, got, "OK" if ok else "FAIL", detail))
        if not ok:
            fails.append(name)

    with tempfile.TemporaryDirectory() as d:
        led = _w("LEDGER.md", LEDGER_TMPL.format(quote=GOOD), d)
        # kbuild indents recipe output; the pin carries the bare line —
        # the lstrip law must make both postures identical witnesses.
        walk = _w("walk.txt", "  CC      kernel/events/core.o\n  %s\n" % GOOD,
                  d)
        leg("green-control", 0, wqp.do_check(led, walk))

        # kcopy-prefixed real traffic: kbuild walks emit COPY-TREE paths
        # (absolute …/kcopy/…) while the LEDGER pin quotes the repo-relative
        # sealed form (W10) — the one-basis law `_rel` must make them the
        # SAME witness; without it the real rc0 leg screams rc6 on paths.
        pref = GOOD.replace("kernel/events/core.c",
                            "/KB/kcopy/kernel/events/core.c", 1)
        walkp = _w("walk-prefixed.txt", "  %s\n" % pref, d)
        leg("kcopy-path-normalized", 0, wqp.do_check(led, walkp))

        # PLANTED-WRONG-QUOTE: the W10 gate's own experiment — quote edited
        # to 9999:99 while the walk keeps speaking the real first-RED.
        bad = _w("LEDGER-bad.md", LEDGER_TMPL.format(
            quote="kernel/events/core.c:9999:99: sema: planted wrong quote"), d)
        leg("planted-wrong-quote", 6, wqp.do_check(bad, walk))

        # newest-row-wins: a second (newer) RE-ANCHOR moves the marker; the
        # history pin from the template must NOT shadow it.
        newer = open(led, encoding="utf-8").read() + LEDGER_TMPL.format(
            quote="net/x.c:1:2: sema: newer wave moved the wall") + \
            "  %s\n" % "net/x.c:1:2: sema: newer wave moved the wall"
        led2 = _w("LEDGER2.md", newer, d)
        walk2 = _w("walk2.txt", "prefix noise\n%s\n%s\n"
                   % ("net/x.c:1:2: sema: newer wave moved the wall", GOOD), d)
        leg("newest-marker-wins", 0, wqp.do_check(led2, walk2))

        # E3: no CURRENT-pin marker — the cross-check refuses to go blind.
        nom = _w("LEDGER-nomarker.md", "# LEDGER\nnothing pinned here\n", d)
        leg("missing-marker", 3, wqp.do_check(nom, walk))

        # E4: a walk log with zero REDs is never a witness.
        empty = _w("walk-clean.txt", "  CC      all done\n", d)
        leg("vacuous-walk", 4, wqp.do_check(led, empty))

        # E2: unreadable inputs.
        leg("unreadable-input", 2, wqp.do_check(led, os.path.join(d, "nope")))

    if fails:
        print("WQP-SELFTEST FAILED legs: %s" % fails)
        return 1
    print("WQP-SELFTEST-OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
