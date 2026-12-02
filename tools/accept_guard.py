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
       accept_guard.py selftest
exit 0 PASS | 3 named-missing/shortfall | 4 ACCEPT-LOSS | 5 ACCEPT-COUNT-
INFLATION (unclaimed gain) | 6 byte-move | 7 base != sealed face.
"""
import json
import sys


def rows(path):
    out = {}
    for ln in open(path):
        r = json.loads(ln)
        out[r[0]] = r
    return out


def check(base, tip, sealed, named):
    rc = 0
    acc_b = {k for k, r in base.items() if r[1] == 0}
    acc_t = {k for k, r in tip.items() if r[1] == 0}
    if acc_b != set(sealed):
        print("STOP: base accepted != sealed face (gained=%s lost=%s)" %
              (sorted(acc_b - set(sealed))[:4],
               sorted(set(sealed) - acc_b)[:4]))
        return 7
    # base face byte-frozen against the sealed manifest (membership is not
    # enough — a moved sha at base means the sweep lied):
    drift = [k for k in sorted(acc_b)
             if base[k][4] and sealed[k] and base[k][4] != sealed[k]]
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
    moved = [k for k in sorted(acc_b & acc_t)
             if base[k][4] and tip[k][4] and base[k][4] != tip[k][4]]
    if moved:
        print("STOP byte-move: %d accepted objects moved: %s" %
              (len(moved), moved[:8]))
        rc = rc or 6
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
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(2)
    sealed = json.load(open(sys.argv[3]))
    named = [ln.strip() for ln in open(sys.argv[4]) if ln.strip()]
    sys.exit(check(rows(sys.argv[1]), rows(sys.argv[2]), sealed, named))
