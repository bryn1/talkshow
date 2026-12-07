#!/usr/bin/env python3
"""accept_guard SELFTEST (card 12986 shelter law): the exact-gains GREEN leg
plus every planted-bad form the wave predicts — the guard MUST SCREAM on each,
with the exit class named. Exit 0 all bite | 1 a leg is blind."""
import copy
import sys

from accept_guard import check

NAMED = {"g%d" % i for i in range(6)}   # the six streams RED at base,
                                        # GREEN at tip (the synthetic W9 face)


def mk_rows(with_gains=True, move=None, extra=None, revert=None,
            base_six=True):
    sealed = {"s%03d" % i: "sha%03d" % i for i in range(630)}
    base = {}
    for i in range(630):
        base["s%03d" % i] = ["s%03d" % i, 0, "", "s%03d.o" % i,
                             "sha%03d" % i, {}]
    for i in range(630, 706):
        base["s%03d" % i] = ["s%03d" % i, 2, "wall", "", "", None]
    tip = copy.deepcopy(base)
    if with_gains:
        for i, k in enumerate(sorted(NAMED)):
            tip["g%d" % i] = ["g%d" % i, 0, "", "g%d.o" % i, "newsha%d" % i, {}]
            # named streams are RED at base, GREEN at tip:
            base_key = "g%d" % i
            base[base_key] = [base_key, 2, "expected an expression", "", "",
                              None]
            del tip["g%d" % i]
            tip[base_key] = [base_key, 0, "", base_key + ".o",
                             "newsha%d" % i, {}]
    if revert:                       # a NAMED gain fails to materialize
        tip[revert] = [revert, 2, "still red", "", "", None]
    if extra:                        # an UNCLAIMED 7th stream accepts
        tip[extra] = [extra, 0, "", extra + ".o", "shax", {}]
    if move:                         # a previously-accepted object byte-moves
        tip[move] = [move, 0, "", move + ".o", "MOVED", {}]
    return base, tip, sealed


def main():
    fails = []
    named = sorted(NAMED)

    def leg(name, rc, want):
        ok = (rc == want) if isinstance(want, int) else (rc in want)
        print(("LEG-OK   " if ok else "LEG-BLIND ") + "%s -> %d (want %s)"
              % (name, rc, want))
        if not ok:
            fails.append(name)

    b, t, seal = mk_rows()
    leg("control exact-6 gains", check(b, t, seal, named), 0)
    b, t, seal = mk_rows(extra="s650")
    leg("PLANT ACCEPT-COUNT-INFLATION", check(b, t, seal, named), 5)
    b, t, seal = mk_rows(revert="g0")
    leg("PLANT shortfall (named stays RED)", check(b, t, seal, named), 3)
    b, t, seal = mk_rows()
    t["s007"] = [t["s007"][0], 2, "reverted", "", "", None]
    leg("PLANT ACCEPT-LOSS", check(b, t, seal, named), 4)
    b, t, seal = mk_rows(move="s008")
    leg("PLANT byte-move", check(b, t, seal, named), 6)
    b, t, seal = mk_rows(move="s008")
    seal["s008"] = "MOVED"          # the wave reseals the face at tip
    leg("CLAIMED byte-move (W-LINK-1 channel)",
        check(b, t, seal, named, ["s008"]), 0)
    b, t, seal = mk_rows(move="s008")
    seal["s008"] = "MOVED"
    leg("PLANT byte-move UNCLAIMED-vs-other-name",
        check(b, t, seal, named, ["s009"]), 6)
    b, t, seal = mk_rows(move="s008")
    leg("PLANT move WITHOUT resealing the manifest",
        check(b, t, seal, named, ["s008"]), 6)
    b, t, seal = mk_rows()
    leg("PLANT move over-claim (NAMED, not observed)",
        check(b, t, seal, named, ["s008"]), 3)
    b, t, seal = mk_rows(move="s008")
    del seal["s009"]              # base carries a stream the face lacks
    leg("PLANT base != sealed face", check(b, t, seal, named), 7)
    b, t, seal = mk_rows()
    b["s010"][4] = "LIED"          # base sha contradicts the sealed manifest
    leg("PLANT base-face sha drift", check(b, t, seal, named), 6)
    if fails:
        print("ACCEPT-GUARD-SELFTEST: UNMET")
        return 1
    print("ACCEPT-GUARD-SELFTEST-OK: control green + inflation/shortfall/"
          "loss/byte-move/base-drift all SCREAM")
    return 0


if __name__ == "__main__":
    sys.exit(main())
