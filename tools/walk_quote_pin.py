#!/usr/bin/env python3
# LINES reason: the walk-quote law is ONE cross-check (LEDGER pin text vs
# walk-log first-RED, byte-identical); splitting would fork the extraction
# between the two sides it must join. Selftest battery: walk_quote_pin_selftest.py.
"""walk_quote_pin — the LEDGER walk-quote CROSS-CHECK (M4-CLOSE W11 COMMIT-0,
card 12404.2.195 / job 13019).

GATE-ROUTED (W10 gate card 12404.2.194 / job 13018, FINDING 1, VERBATIM):
"the brief's parenthetical (\"LEDGER new-quote edited to a WRONG sentence ->
walk re-crawl REFUSES\") has NO instrument behind it — own experiment:
NEW-quote edited to 9999:99 ... 22 PASSED (nothing refuses); no test reads
LEDGER.md for the walk-quote (own grep)". Quote pins were TEXT-ONLY: the
in-git teeth (battery queue leg + wag0) assert the MEASURED face, but nothing
cross-checked the LEDGER's quote TEXT against a walk's first-RED. This tool IS
that missing instrument:

  LEDGER side  — the CURRENT pin: the LAST `CURRENT pin` marker INSIDE the
                 LEDGER's WALK-PIN SECTION (a `## WALK-PIN…` level-2 heading;
                 when several exist the LAST section wins — the re-anchor
                 append law; the section body ends at the next `## ` heading
                 OR at the first `M4 `-prefixed wave row — the 24c737d
                 ship-row shape), first backtick-quoted span after the marker
                 (the row form "the CURRENT pin = NEW first-RED `...`").
                 SECTION SCOPING IS STRUCTURAL (W12 COMMIT-0, W11 gate F-1,
                 card 13052): the ship-row prose of a wave quoted the marker
                 phrase literally and the old last-marker-greedy extraction
                 RE-HIJACKED the pin at tip (rc6; the 3bafa57 prose reword
                 was a bandage). Pin QUOTE COPIES OUTSIDE the section are
                 NOT extractable — prose can no longer steal the pin; the
                 anti-legs `ship-row-marker-phrase-no-hijack` +
                 `last-occurrence-outside-section-no-hijack` in
                 walk_quote_pin_selftest.py are the two false-green plants
                 the W11 gate banked, MUST STAY GREEN.
  WALK side    — the first RED diagnostic in a walk log, extracted with the
                 ONE accept.sh RED law imported from m4_probe.RED_RE (no
                 second pattern home); lines are lstripped because kbuild
                 indents recipe output while the LEDGER pins the bare line.
  LAW          — the two texts must be BYTE-IDENTICAL; a planted WRONG quote
                 goes rc!=0 and NAMES the mismatch (both texts printed).

ALLCLEAR MODE (M4-CLOSE W18, MC 12404.2.225): when a walk holds ZERO RED
diagnostics the LEDGER's WALK-PIN section carries the CURRENT pin =
`WALK-ALLCLEAR` — the pin ceremony for a wall-free walk. rc0 iff the section
marker says WALK-ALLCLEAR AND the walk log holds no RED; a marker naming a
literal sentence against a clean walk (or ALLCLEAR against a walk that DOES
speak a RED) is the ceremony Lying — rc6 scream, both halves printed. The
`check` mode above is UNMOVED: an ALLCLEAR pin never cross-checks via check
(rc4 vacuous would answer), a literal pin never via allclear.

usage: walk_quote_pin.py check     <ledger.md> <walk-log>
       walk_quote_pin.py allclear  <ledger.md> <walk-log>
       walk_quote_pin.py selftest
exit: 0 QUOTE-PIN OK / ALLCLEAR OK | 2 usage/preflight (unreadable input)
     | 3 extraction home missing (no WALK-PIN section, or no CURRENT-pin
       marker inside it) | 4 walk log holds NO RED at all
       (a vacuous walk is never a witness) | 6 QUOTE MISMATCH / ALLCLEAR
       SCREAM (both printed).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4_probe import RED_RE  # one home for the RED law (accept.sh pattern)  # noqa: E402

PIN_RE = re.compile(r"CURRENT pin[^`]*`([^`]+)`")
# The extraction home (W12 COMMIT-0, W11 gate F-1 structural fix): a level-2
# heading whose first word is WALK-PIN; its body ends at the next level-2
# heading OR at the first `M4 `-prefixed wave row (the 24c737d ship-row
# shape). Quote copies OUTSIDE the home — ship rows, history prose — are NOT
# extractable no matter how they spell the marker phrase.
SEC_RE = re.compile(r"(?m)^## +WALK-PIN\b")
HOME_END_RE = re.compile(r"(?m)^(?:## |M4 )")


def _pin_section(txt):
    """Body of the LAST WALK-PIN section (up to the next level-2 heading or
    first `M4 ` wave row, else EOF), or None when there is no such section."""
    starts = [m.end() for m in SEC_RE.finditer(txt)]
    if not starts:
        return None
    body = txt[starts[-1]:]
    nxt = HOME_END_RE.search(body)
    return body[:nxt.start()] if nxt else body


def ledger_quote(path):
    """The CURRENT pin text: the LAST marker inside the LAST WALK-PIN
    section; None when the section or the marker is absent."""
    txt = open(path, encoding="utf-8", errors="replace").read()
    body = _pin_section(txt)
    if body is None:
        return None
    hits = PIN_RE.findall(body)
    return hits[-1] if hits else None


def _rel(line):
    """One path basis before the byte-identity law: kbuild walks emit paths
    of the COPY tree (`…/kcopy/…`, absolute or relative depending on the
    make invocation); the LEDGER pin quotes the repo-relative form (the
    W10 sealed form). Normalize the FILE field only — everything from the
    first ':' rides untouched."""
    head, sep, rest = line.partition(":")
    i = head.rfind("/kcopy/")
    if i >= 0:
        head = head[i + len("/kcopy/"):]
    return head + sep + rest


def walk_quote(path):
    """First RED diagnostic of a walk log (bare, lstripped, kcopy-normalized),
    or None."""
    with open(path, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            line = line.rstrip("\n").lstrip()
            if RED_RE.match(line):
                return _rel(line)
    return None


def do_check(ledger, walklog):
    for p, what in ((ledger, "LEDGER"), (walklog, "walk log")):
        if not os.path.isfile(p):
            print("E2: %s not readable: %s" % (what, p))
            return 2
    lq = ledger_quote(ledger)
    if lq is None:
        print("E3: no extractable CURRENT pin in %s — no WALK-PIN section or "
              "no `CURRENT pin` marker inside it: the cross-check would go "
              "blind" % ledger)
        return 3
    wq = walk_quote(walklog)
    if wq is None:
        print("E4: walk log holds NO RED diagnostic — a vacuous walk is never "
              "a witness for the pin (%s)" % walklog)
        return 4
    if lq == wq:
        print("QUOTE-PIN OK  first-RED VERBATIM == LEDGER CURRENT pin:")
        print("  " + wq)
        return 0
    print("QUOTE MISMATCH — LEDGER walk-quote vs walk first-RED:")
    print("  LEDGER: " + lq)
    print("  WALK:   " + wq)
    return 6


ALLCLEAR = "WALK-ALLCLEAR"


def do_allclear(ledger, walklog):
    """W18 WALK-ALLCLEAR ceremony (MC 12404.2.225): rc0 iff the LEDGER pin
    IS `WALK-ALLCLEAR` AND the walk holds zero REDs; rc3 no extraction home;
    rc6 SCREAM when either half of the ceremony lies (printed both)."""
    for p, what in ((ledger, "LEDGER"), (walklog, "walk log")):
        if not os.path.isfile(p):
            print("E2: %s not readable: %s" % (what, p))
            return 2
    lq = ledger_quote(ledger)
    if lq is None:
        print("E3: no extractable CURRENT pin in %s — the ALLCLEAR ceremony "
              "needs the WALK-PIN section marker" % ledger)
        return 3
    wq = walk_quote(walklog)
    if lq == ALLCLEAR and wq is None:
        print("ALLCLEAR OK — the walk log holds ZERO REDs and the LEDGER "
              "carries the CURRENT pin = `%s`" % ALLCLEAR)
        return 0
    print("ALLCLEAR SCREAM — the ceremony and the walk disagree:")
    print("  LEDGER pin: " + lq)
    print("  WALK first-RED: %s" % (wq if wq is not None else "(none)"))
    return 6


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode == "selftest":
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import walk_quote_pin_selftest  # noqa: E402
        sys.exit(walk_quote_pin_selftest.main())
    if mode in ("check", "allclear") and len(sys.argv) == 4:
        sys.exit(do_check(sys.argv[2], sys.argv[3]) if mode == "check"
                   else do_allclear(sys.argv[2], sys.argv[3]))
    print("E2: usage: walk_quote_pin.py check|allclear <ledger.md> "
          "<walk-log> | selftest")
    sys.exit(2)
