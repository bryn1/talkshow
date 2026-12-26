#!/usr/bin/env python3
"""BC-2 golden-asm corpus harvest (M8 T1, MC 13792 / record card 13822).

Per stream of the sealed 706-stream universe:
  1. CLEAN-DIR law source — strip '# ' linemarkers ONLY (lineage:
     tests/test_core_m4waz1.py::_ledger_clean_src);
  2. the asm text from the PYTHON ORACLE via the EXISTING bin/blcc path,
     `-c --emit-asm` (kernel tier: no RUNTIME_ASM blob, PLAN-v2 §BC-2);
  3. the OBJECT SHA by assembling THAT TEXT with GNU as --64 ON VM350
     (harvest host; PLAN-v2 §SEEDING row S2: binutils here is a
     dev-host instrument, never on noa's final path). The object sha
     MUST equal tests/fixtures/m4waz2/accepted-672-shas-m6o.json
     VERBATIM — oracle fidelity; a mismatch STOPS and NAMES the stream.

Writes (tests/fixtures/m8_asm_golden/):
  texts/<stream>.s.gz   deterministic gzip (mtime=0), the frozen texts
  manifest.jsonl        706 rows, stream-sorted; row schema = the 6-field
                        jsonl of tools/accept_guard.py harvest lineage
                        [stream, rc, first_wall, obj, obj_sha256, syms]
                        with the TWO BC-2 deltas: field 4 := text
                        sha256, field 6 := the corpus file name (the BC-2
                        contract is TEXT -> OBJECT, PLAN-v2 §BC-2).

Concurrency: -j8 MAX, the asserted law of tests/test_core_m4waz2.py:655.
Precondition (C2/F4) runs FIRST and exits 1 naming the missing leg —
the harvest NEVER runs silently against a partial corpus.
"""
import concurrent.futures as cf
import gzip
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(REPO, "tests"))
from test_core_m4w1 import STREAMS                                   # noqa: E402

# Absolute test constant, mirroring tests/test_core_m4waz2.py:143.
LAB = "/home/claudecode/Blaha/.tmp/m4-w4-gate/build-gcc"
FIX = os.path.join(REPO, "tests", "fixtures")
GOLDEN = os.path.join(FIX, "m8_asm_golden")
TEXTS = os.path.join(GOLDEN, "texts")
MANIFEST = os.path.join(GOLDEN, "manifest.jsonl")
SEALED = json.load(open(os.path.join(FIX, "m4waz2",
                                     "accepted-672-shas-m6o.json")))
BIN = os.path.join(REPO, "bin", "blcc")


def streams():
    return sorted(f for f in os.listdir(STREAMS) if f.endswith(".i"))


def precheck():
    """The C2/F4 external-state legs; missing leg = exit 1, NAMED."""
    blocked = []
    if not os.path.isdir(STREAMS) or len(streams()) != 706:
        blocked.append("leg 1: streams universe != 706 at %s" % STREAMS)
    if not os.path.exists(os.path.join(REPO, "..", ".tmp", "m4-plan")):
        blocked.append("leg 2: symlink %s missing"
                       % os.path.join(REPO, "..", ".tmp", "m4-plan"))
    if not os.path.isdir(LAB):
        blocked.append("leg 3: gcc lab missing at %s" % LAB)
    for line in blocked:
        print("BLOCKED " + line)
    if blocked:
        sys.exit(1)


def harvest_one(stream, scratch):
    src = os.path.join(scratch, stream + ".clean.c")
    with open(os.path.join(STREAMS, stream),
              encoding="utf-8", errors="replace") as fh:
        # CLEAN-DIR law: strip '# ' linemarkers ONLY.
        text_in = "".join(ln for ln in fh if not ln.startswith("# "))
    with open(src, "w", encoding="utf-8") as fh:
        fh.write(text_in)
    obj = os.path.join(scratch, stream + ".o")
    r = subprocess.run([BIN, "-c", "--emit-asm", src, "-o", obj],
                       capture_output=True, text=True, timeout=1200)
    if r.returncode != 0:
        wall = (r.stderr.strip().splitlines() or ["<no stderr>"])[0][:300]
        return [stream, r.returncode, wall, "", "", ""]
    if stream not in SEALED:
        raise RuntimeError("STOP: harvest accepted %s but the sealed "
                           "m6o face does not carry it" % stream)
    with open(obj + ".s", "rb") as fh:
        text = fh.read()
    as_obj = os.path.join(scratch, stream + ".as.o")
    subprocess.run(["as", "--64", "-o", as_obj, obj + ".s"], check=True)
    with open(as_obj, "rb") as fh:
        obj_sha = hashlib.sha256(fh.read()).hexdigest()
    if obj_sha != SEALED[stream]:
        raise RuntimeError("STOP: oracle fidelity broken at %s: as(text) "
                           "sha %s != sealed %s" % (stream, obj_sha,
                                                    SEALED[stream]))
    fname = stream + ".s.gz"
    with open(os.path.join(TEXTS, fname), "wb") as fh:
        fh.write(gzip.compress(text, mtime=0))
    return [stream, 0, "", hashlib.sha256(text).hexdigest(), obj_sha,
            fname]


def main():
    precheck()
    universe = streams()
    scratch = tempfile.mkdtemp(prefix="m8-harvest-", dir="/dev/shm")
    os.makedirs(TEXTS, exist_ok=True)
    rows, stops = {}, []
    try:
        with cf.ThreadPoolExecutor(max_workers=8) as ex:  # -j8 MAX law
            futs = {ex.submit(harvest_one, s, scratch): s for s in universe}
            for fut in cf.as_completed(futs):
                try:
                    row = fut.result()
                except Exception as bad:               # STOP + NAME it
                    stops.append("%s: %s" % (futs[fut], bad))
                    continue
                rows[row[0]] = row
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    if stops:
        for line in sorted(stops)[:8]:
            print("STOP " + line)
        sys.exit(2)
    accepted = {k for k, r in rows.items() if r[1] == 0}
    if accepted != set(SEALED) or len(rows) != 706:
        print("STOP: accepted set != sealed face (gained=%s lost=%s) or "
              "rows %d != 706" % (sorted(accepted - set(SEALED))[:5],
                                  sorted(set(SEALED) - accepted)[:5],
                                  len(rows)))
        sys.exit(2)
    with open(MANIFEST, "w", encoding="utf-8") as fh:
        for stream in universe:
            fh.write(json.dumps(rows[stream]) + "\n")
    total = sum(os.path.getsize(os.path.join(TEXTS, f))
                for f in os.listdir(TEXTS))
    print("HARVEST-OK rows=%d accepted=%d refused=%d corpus=%d B "
          "manifest=%s" % (len(rows), len(accepted), 706 - len(accepted),
                           total, MANIFEST))


if __name__ == "__main__":
    main()
