#!/usr/bin/env python3
"""project_stats — ONE-RUN measured project scale from the harness session store.

Scans every session store of this build-host's DeepSeek Harness for THIS project
directory and prints the seven measurement rows once, then exits 0.

Usage:  python3 tools/project_stats.py [sessions-root]
  sessions-root defaults to the store dir for /home/claudecode/Blaha.

Semantics (VERIFIED against the harness store format and its source,
packages/bundle/headless/src/json-stream.ts, at authoring time 2026-12-08):
  * each `assistant/message` row carries `data.usage` PER CALL (not cumulative)
    with optional int fields inputTokens/outputTokens/cacheReadTokens/totalTokens;
  * a subagent session announces itself with a row whose TOP-LEVEL
    "type" == "session" AND TOP-LEVEL "origin" == "subagent";
  * usage fields may be absent (never None-padded by the writer) — every read
    is an isinstance-int guard, so an absent field adds 0 and counts no call.

Rows (order fixed, exactly one line each):
  SESSIONS            session dirs under the root that hold session.v4.jsonl.zstd
  SUBAGENT-SESSIONS   session rows with origin == "subagent"
  MODEL-CALLS         assistant/message rows carrying a usage dict
  TOKENS-READ         sum(inputTokens) + sum(cacheReadTokens)
  TOKENS-CACHED       sum(cacheReadTokens)
  TOKENS-FRESH        sum(inputTokens)
  TOKENS-WRITTEN      sum(outputTokens)

Stdlib only, Python 3.10 ceiling; zstd decompression via the system `zstdcat`.
Unparseable lines are skipped and counted to stderr only if any are seen.
"""
import glob
import json
import os
import subprocess
import sys

ROOT = "/home/claudecode/.dsh/sessions/--home-claudecode-Blaha--"
STORE = "session.v4.jsonl.zstd"


def _int(value):
    """The writer omits unknown fields; guard anyway: non-int contributes 0."""
    return value if isinstance(value, int) and not isinstance(value, bool) else 0


def scan_store(path, acc):
    """Stream one zstd store through zstdcat; fold its rows into acc."""
    proc = subprocess.Popen(
        ["zstdcat", path], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL
    )
    assert proc.stdout is not None
    bad = 0
    try:
        for line in proc.stdout:
            # Rows serialize with "type" first; the byte prefilter skips
            # everything else (tool runs, deltas) without a JSON parse.
            if b'"type":"session"' not in line and b'"type":"assistant/message"' not in line:
                continue
            try:
                row = json.loads(line)
            except ValueError:
                bad += 1
                continue
            rtype = row.get("type")
            if rtype == "session":
                if row.get("origin") == "subagent":
                    acc["subagent_sessions"] += 1
            elif rtype == "assistant/message":
                data = row.get("data")
                usage = data.get("usage") if isinstance(data, dict) else None
                if isinstance(usage, dict):
                    acc["model_calls"] += 1
                    acc["fresh"] += _int(usage.get("inputTokens"))
                    acc["written"] += _int(usage.get("outputTokens"))
                    acc["cached"] += _int(usage.get("cacheReadTokens"))
    finally:
        proc.stdout.close()
        proc.wait()
    return bad


def main(argv):
    root = argv[1] if len(argv) > 1 else ROOT
    stores = sorted(glob.glob(os.path.join(root, "*", STORE)))
    acc = {"subagent_sessions": 0, "model_calls": 0, "fresh": 0, "written": 0, "cached": 0}
    bad_total = 0
    for store in stores:
        bad_total += scan_store(store, acc)
    if bad_total:
        print(f"note: skipped {bad_total} unparseable rows", file=sys.stderr)
    read_total = acc["fresh"] + acc["cached"]
    print(f"SESSIONS={len(stores)}")
    print(f"SUBAGENT-SESSIONS={acc['subagent_sessions']}")
    print(f"MODEL-CALLS={acc['model_calls']}")
    print(f"TOKENS-READ={read_total}")
    print(f"TOKENS-CACHED={acc['cached']}")
    print(f"TOKENS-FRESH={acc['fresh']}")
    print(f"TOKENS-WRITTEN={acc['written']}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
