#!/usr/bin/env python3
# LINES reason: the accept-movement law is ONE checker (sealed face, named
# gain set, byte-identity); splitting the screams across files would let one
# of the five exit classes drift unnoticed. Selftest in accept_guard_selftest.py.
"""accept_guard — the deterministic ACCEPT-MOVEMENT law (M4-CLOSE).
SHELTERED under git by W9 COMMIT-0 (card 12986; the same destruction-incident
law as dc_check_v4.py). Lineage: card 12976's W8 wave instrument
(.tmp/m4-w8-build/accept_guard.py), promoted with the wave-specific sealed
face and named-gain set moved FROM literals TO arguments — the LAW is
verbatim: accepts move ONLY by the named gains; LOST must be []; every
previously-accepted object stays BYTE-IDENTICAL; new objects are receipted by
sha. Any deviation = STOP + NAME it.

rows schema (6-field jsonl, harvest lineage wau_objs/wb1_objs):
  [stream, rc, first_wall, obj, obj_sha256, syms]
sealed face: json {stream: obj_sha256} — the accepted set + object shas
(repo fixture shape, tests/fixtures/m4waz2/accepted-*.json).

usage: accept_guard.py <base-rows> <tip-rows> <sealed-json> <named-gains.txt>
                      [named-moves.txt]
       accept_guard.py selftest
exit 0 PASS | 3 named-missing/shortfall (gains AND claimed-moves) |
4 ACCEPT-LOSS | 5 ACCEPT-COUNT-INFLATION (unclaimed gain) | 6 byte-move
UNCLAIMED | 7 base != sealed face.
W-LINK-1 (card 13198) adds the NAMED byte-move channel: a binding wave's
DELIVERABLE IS the accepted objects' symbol-table bytes; moves then ride
named-moves.txt exactly as gains ride named-gains.txt — UNCLAIMED move =
SCREAM 6, over-claim (NAMED, not observed) = shortfall 3, all-claimed =
rows PASS. With no 5th argument the W9..W17b law is BYTE-EXACT.
"""
import json
import sys


def rows(path):
    out = {}
    for ln in open(path):
        r = json.loads(ln)
        out[r[0]] = r
    return out


def check(base, tip, sealed, named, named_moves=()):
    rc = 0
    acc_b = {k for k, r in base.items() if r[1] == 0}
    acc_t = {k for k, r in tip.items() if r[1] == 0}
    if acc_b != set(sealed):
        print("STOP: base accepted != sealed face (gained=%s lost=%s)" %
              (sorted(acc_b - set(sealed))[:4],
               sorted(set(sealed) - acc_b)[:4]))
        return 7
    moved = [k for k in sorted(acc_b & acc_t)
             if base[k][4] and tip[k][4] and base[k][4] != tip[k][4]]
    moved_set = set(moved)
    # base face byte-frozen against the sealed manifest (membership is not
    # enough — a moved sha at base means the sweep lied). W-LINK-1 channel:
    # the manifest is the TIP face; a base sha may differ from it ONLY at
    # a stream whose base->tip move is CLAIMED (and then TIP must match).
    drift = [k for k in sorted(acc_b)
             if base[k][4] and sealed[k] and base[k][4] != sealed[k]
             and k not in moved_set]
    if drift:
        print("STOP sealed-sha drift: base objects != sealed manifest: %s"
              % drift[:8])
        rc = 6
    lost = sorted(set(sealed) - acc_t)
    if lost:
        print("STOP ACCEPT-LOSS: previously-accepted reverted: %s" % lost)
        rc = 4
    gained = sorted(acc_t - acc_b)
    unclaimed = sorted(set(gained) - set(named))
    missing = sorted(set(named) - set(gained))
    if unclaimed:
        print("STOP ACCEPT-COUNT-INFLATION: UNCLAIMED gains: %s" % unclaimed)
        rc = 5
    if missing:
        print("STOP shortfall: NAMED not gained: %s" % missing)
        rc = rc or 3
    tdrift = [k for k in sorted(acc_t & set(sealed))
              if tip[k][4] and sealed[k] and tip[k][4] != sealed[k]]
    if tdrift:
        print("STOP tip objects != sealed manifest: %s" % tdrift[:8])
        rc = rc or 6
    unclaimed_mv = sorted(set(moved) - set(named_moves))
    missing_mv = sorted(set(named_moves) - set(moved))
    if moved and unclaimed_mv:
        print("STOP byte-move: %d accepted objects moved UNCLAIMED: %s" %
              (len(unclaimed_mv), unclaimed_mv[:8]))
        rc = rc or 6
    if missing_mv:
        print("STOP shortfall: NAMED moves not observed: %s" % missing_mv[:8])
        rc = rc or 3
    if moved and not unclaimed_mv:
        print("MOVED-BY-NAME: %d accepted objects moved bytes, ALL CLAIMED "
              "(the wave's per-object SECTION receipts own the byte law)"
              % len(moved))
    print("GUARD: base=%d tip=%d gained=%d lost=%d moved=%d" %
          (len(acc_b), len(acc_t), len(gained), len(lost), len(moved)))
    for k in gained:
        print("  NEW-OBJECT %s sha=%s" % (k, tip[k][4][:16]))
    if rc == 0:
        print("ACCEPT-GUARD PASS: %d -> %d EXACTLY the named %d, LOST=[], "
              "byte-identity %d/%d" % (len(acc_b), len(acc_t), len(named),
                                        len(acc_b & acc_t), len(acc_b)))
    return rc


if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "selftest":
        sys.path.insert(0, __file__.rsplit("/", 1)[0])
        import accept_guard_selftest
        sys.exit(accept_guard_selftest.main())
    if len(sys.argv) not in (5, 6):
        print(__doc__)
        sys.exit(2)
    sealed = json.load(open(sys.argv[3]))
    named = [ln.strip() for ln in open(sys.argv[4]) if ln.strip()]
    moves = ([ln.strip() for ln in open(sys.argv[5]) if ln.strip()]
             if len(sys.argv) == 6 else ())
    sys.exit(check(rows(sys.argv[1]), rows(sys.argv[2]), sealed, named,
                   moves))
