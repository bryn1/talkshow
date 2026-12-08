#!/usr/bin/env python3
"""walk_quote_pin selftest — every RED leg PLANTED (a check that never went
RED is not a check; same battery law as the W9 trio accept_guard/dc_check_v4/
m4_probe). Card 12404.2.195 (W11 COMMIT-0), gate-routed per W10 gate FINDING 1;
W12 COMMIT-0 (card 13052) adds the SECTION-SCOPE legs per the W11 gate F-1
routing: extraction reads ONLY inside the LAST `## WALK-PIN` section (body ends
at the next `## ` heading or the first `M4 ` wave row).

Legs: GREEN control; kcopy-path-normalized; PLANTED-WRONG-QUOTE (the gate's
own 9999:99 experiment, INSIDE the home — rc6); newest-marker-wins (appended
new WALK-PIN section carries a re-anchor; rc0); last-section-wins; in-section-
newest-marker-wins; MUST-STAY-GREEN anti-legs — ship-row-marker-phrase-
no-hijack (marker phrase + WRONG backticked quote in ship prose UNDER ITS OWN
HEADING) and ship-row-appended-directly-no-hijack (the exact 24c737d shape:
`M4 …` ship row with the marker phrase appended right after the pin row) —
both the false-green plant attempts the W11 gate banked, re-materialized here
as fixtures that must NEVER flip RED; no-section-marker-only (rc3 — prose
marker feeds NOTHING); section-without-marker (rc3); vacuous walk (rc4);
unreadable input (rc2).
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
## WALK-PIN (extraction home):
the CURRENT pin = NEW first-RED `{quote}` (class sema, SAME unit; quote rides
VERBATIM); history rows stay HISTORY.
"""

# The two shapes the W11 gate banked as FALSE-GREEN plant attempts on a
# de-markerized row (marker-phrase no-op + last-occurrence decoy). Under the
# W12 structural fix BOTH must be inert — extraction resolves to the section
# pin and the real-traffic check stays rc0. MUST STAY GREEN, forever.
SHIP_ROW_HEAD = """
## WAVE SHIP ROW:
ship row prose (NO `M4 ` prefix — this leg isolates the HEADING cut) quoting
`the CURRENT pin = WRONG first-RED `net/x.c:9999:99: sema: planted ship-row
quote'` — OUTSIDE the home: inert.
"""

SHIP_ROW_DIRECT = """
M4 SHIP ROW APPENDED DIRECTLY (the 24c737d shape, no heading between it and
the pin row): prose says the CURRENT pin = `net/y.c:9999:99: sema: planted
appended ship quote` — the `M4 ` row start TRUNCATES the home: inert.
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
        print("%-40s want rc=%d got rc=%d %s %s"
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

        # PLANTED-WRONG-QUOTE: the W10 gate's own experiment — the pin INSIDE
        # the home edited to 9999:99 while the walk keeps speaking the real
        # first-RED. rc6 names BOTH texts.
        bad = _w("LEDGER-bad.md", LEDGER_TMPL.format(
            quote="kernel/events/core.c:9999:99: sema: planted wrong quote"), d)
        leg("planted-wrong-quote", 6, wqp.do_check(bad, walk))

        # newest-marker-wins: a re-anchor APPENDS a new WALK-PIN section;
        # the LAST section carries the CURRENT pin, history never shadows it.
        newer = open(led, encoding="utf-8").read() + LEDGER_TMPL.format(
            quote="net/x.c:1:2: sema: newer wave moved the wall")
        led2 = _w("LEDGER2.md", newer, d)
        walk2 = _w("walk2.txt", "prefix noise\n%s\n%s\n"
                   % ("net/x.c:1:2: sema: newer wave moved the wall", GOOD), d)
        leg("newest-marker-wins", 0, wqp.do_check(led2, walk2))

        # last-section-wins: a WALK-PIN section EARLIER in the file holds an
        # old marker; a later one carries the current pin — LAST wins.
        older = ("## WALK-PIN (old home):\nthe CURRENT pin = `net/old.c:1:1: "
                 "sema: superseded old home`\n" + open(led, encoding="utf-8").read())
        led3 = _w("LEDGER3.md", older, d)
        leg("last-section-wins", 0, wqp.do_check(led3, walk))

        # in-section-newest-marker-wins: two markers INSIDE one section —
        # the newest row of the home wins (SUPERSEDED-IN-PLACE form).
        twin = open(led, encoding="utf-8").read().rstrip("\n") + (
            "\nthe CURRENT pin = `net/z.c:3:4: sema: moved within the home`, "
            "SUPERSEDED-IN-PLACE\n")
        led4 = _w("LEDGER4.md", twin, d)
        got = wqp.ledger_quote(led4)
        leg("in-section-newest-marker-wins", 0,
            0 if got == "net/z.c:3:4: sema: moved within the home" else 1,
            "extracted=%r" % (got,))

        # MUST STAY GREEN (anti-leg 1, W11 gate banked attempt): ship-row
        # prose under ITS OWN heading spells the marker phrase with a WRONG
        # backticked quote — outside the home, extraction resolves to the
        # section pin; the planted hijack is INERT.
        anti1 = _w("LEDGER-anti1.md",
                   open(led, encoding="utf-8").read() + SHIP_ROW_HEAD, d)
        leg("ship-row-marker-phrase-no-hijack", 0, wqp.do_check(anti1, walk))

        # MUST STAY GREEN (anti-leg 2, the EXACT 24c737d shape): `M4 ` ship
        # row appended DIRECTLY after the pin row, marker phrase + decoy
        # quote — the `M4 ` row start truncates the home; last-occurrence
        # greeding (the old instrument) would take the decoy and go rc6.
        anti2 = _w("LEDGER-anti2.md",
                   open(led, encoding="utf-8").read() + SHIP_ROW_DIRECT, d)
        leg("ship-row-appended-directly-no-hijack", 0,
            wqp.do_check(anti2, walk))

        # E3: marker ONLY in prose, no WALK-PIN section anywhere — the old
        # last-marker-greedy extraction would feed on it; the home refuses.
        nom = _w("LEDGER-nomarker.md",
                 "# LEDGER\nM4 prose row: the CURRENT pin = "
                 "`net/p.c:1:1: sema: prose only`\n", d)
        leg("no-section-marker-only", 3, wqp.do_check(nom, walk))

        # E3: the section EXISTS but its home holds no marker — blind refused.
        empt = _w("LEDGER-nohome.md",
                  "# LEDGER\n## WALK-PIN (extraction home):\nrow without a "
                  "marker phrase\n", d)
        leg("section-without-marker", 3, wqp.do_check(empt, walk))

        # E4: a walk log with zero REDs is never a witness.
        empty = _w("walk-clean.txt", "  CC      all done\n", d)
        leg("vacuous-walk", 4, wqp.do_check(led, empty))

        # E2: unreadable inputs.
        leg("unreadable-input", 2, wqp.do_check(led, os.path.join(d, "nope")))

        # ---- W18 ALLCLEAR legs (MC 12404.2.225): the wall-free ceremony.
        ac_led = _w("LEDGER-allclear.md", LEDGER_TMPL.format(
            quote="WALK-ALLCLEAR"), d)
        clean = _w("walk-clean2.txt", "  CC      all done\n", d)
        # GREEN control: ALLCLEAR marker in the home + zero-RED walk.
        leg("allclear-green", 0, wqp.do_allclear(ac_led, clean))
        # SCREAM leg 1 (RED-first, the ceremony lying LEDGER-side): ALLCLEAR
        # against a walk that DOES speak a RED — rc6, never a silent pass.
        leg("allclear-scream-ledger-lies", 6, wqp.do_allclear(ac_led, walk))
        # SCREAM leg 2 (walk lying): a LITERAL pin demanded ALLCLEAR against
        # a clean walk — rc6.
        leg("allclear-scream-walk-side", 6, wqp.do_allclear(led, clean))
        # rc3: no extraction home for the ceremony.
        leg("allclear-no-section", 3, wqp.do_allclear(nom, clean))
        # UNMOVED: the check mode refuses an ALLCLEAR pin over a clean walk
        # exactly as before — rc4 vacuous walk, never rc0 through the back
        # door (the modes do not substitute).
        leg("check-mode-allclear-pin-vacuous", 4,
            wqp.do_check(ac_led, clean))

    if fails:
        print("WQP-SELFTEST FAILED legs: %s" % fails)
        return 1
    print("WQP-SELFTEST-OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
