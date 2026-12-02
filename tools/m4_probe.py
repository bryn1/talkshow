#!/usr/bin/env python3
# LINES reason: the targeted-probe law is ONE pipeline (universe derivation +
# recipe re-run + RED extraction); splitting would fork the posture between
# the collector and the runner. Selftest battery lives in m4_probe_selftest.py.
"""m4_probe — the 903-universe TARGETED PROBE (M4-CLOSE lineage instrument,
SHELTERED under git by W9 COMMIT-0, card 12986, same destruction law as
dc_check_v4.py).

Lineage (VERBATIM law, paths re-based every wave — sims card 12972 -> W7 card
12974 -> W8 card 12976 -> this repo copy): derive the REAL accept-path compile
universe from the gcc-twin build tree's recorded kbuild recipes
(build-gcc/**/.<obj>.o.cmd, outside scripts/ tools/), re-run EVERY recipe with
the compiler swapped to blcc-cc (the exact substitution `make CC=blcc-cc`
performs), -o redirected into scratch, -Wp,-MMD dropped (named deviation:
depfile only, compile semantics untouched), cwd = OBJTREE (kbuild's cwd).
First diagnostic extracted with the ACCEPT.SH RED-REGEX LAW (byte-identical
pattern, post-W7 asm|pp classes) so blocker classes are gate-comparable.
Delegations (.S / -m16 / boot units) ride the wrapper ledger receipts.

usage: m4_probe.py probe   <out-dir>            [env M4W9_OBJ, M4W9_BLCC]
       m4_probe.py universe <out-dir>           (universe.jsonl only)
       m4_probe.py probe-list <out-dir> <objs>  (filtered receipt leg)
       m4_probe.py selftest                     (RED-legs; see selftest file)
exit: 0 ok | 2 usage/preflight | 3 universe empty or listed units absent
      | 4 pin missing | 5 RED parse vacuous | 6 write-path/posture VACUOUS.
Concurrency cap 8 (external tenant law, -j8 MAX) — never raised.
"""
import json
import os
import re
import shlex
import subprocess
import sys
import threading
import time
import queue

OBJ = os.environ.get("M4W9_OBJ",
                     "/home/claudecode/Blaha/.tmp-m4accept/build-gcc")
BLCC = os.environ.get("M4W9_BLCC",
                      os.path.join(os.path.dirname(os.path.dirname(
                          os.path.abspath(__file__))), "bin", "blcc-cc"))
# accept.sh RED law, copied VERBATIM from boot-harness/m4-accept/accept.sh
# (post-W7 class set incl. the asm|pp rows W20-sims priced as invisible):
RED_RE = re.compile(r"^[^ \t].*\.(c|h|S|s|cc|cpp):[0-9]+(:[0-9]+)?:\s*"
                    r"(sema|parse|lex|lexer|codegen|asm|pp|internal error|"
                    r"fatal error|error): ")


def parse_cmd(path):
    txt = open(path, encoding="utf-8", errors="replace").read()
    i = txt.find(" := ")
    if i < 0:
        return None
    block = txt[i + 4:].split("\n\n", 1)[0]
    cmd = " ".join(l.rstrip("\\").rstrip() for l in block.splitlines()
                   if l.strip())
    try:
        return shlex.split(cmd)
    except ValueError:
        return None


def collect_universe(objtree):
    rows = []
    for root, dirs, files in os.walk(objtree):
        dirs[:] = [d for d in dirs if d not in ("scripts", "tools")]
        for f in files:
            if not (f.startswith(".") and f.endswith(".o.cmd")):
                continue
            argv = parse_cmd(os.path.join(root, f))
            if argv is None:
                continue
            if not argv or argv[0] != "gcc" or "-c" not in argv:
                continue          # host tools / link recipes are not CC-legs
            obj = argv[argv.index("-o") + 1]
            ci = argv.index("-c")
            # kbuild order is "-c -o <obj> <src>" (measured on main.o.cmd)
            src = argv[ci + 1] if argv[ci + 1] != "-o" else argv[ci + 3]
            rows.append({"obj": obj, "src": src, "argv": argv})
    return rows


def fix_argv(argv, out_obj):
    out, skip_next = [], False
    for k, a in enumerate(argv):
        if skip_next:
            skip_next = False
            continue
        if a.startswith("-Wp,-MMD"):
            continue              # named deviation: depfile drop, neutral
        if a == "-o":
            out.append("-o")
            out.append(out_obj)
            skip_next = True
            continue
        if k == 0:
            out.append(BLCC)
            continue
        out.append(a)
    return out


def do_probe(outdir, only=None, quiet=False):
    rows = collect_universe(OBJ)
    if only is not None:
        rows = [r for r in rows if r["obj"] in only]
        missing = only - {r["obj"] for r in rows}
        if missing:
            print("E3: listed units absent from the universe: %s"
                  % sorted(missing))
            return 3
    elif len(rows) < 100:
        print("E3: universe implausibly small — non-compile cmd filter broken")
        return 3
    outdir = os.path.abspath(outdir)  # LAW: cwd is OBJTREE; -o must be ABSOLUTE
    ledgers = os.environ.get("M4W9_LEDGERS", os.path.join(outdir, "ledgers"))
    os.makedirs(os.path.join(outdir, "objects"), exist_ok=True)
    os.makedirs(ledgers, exist_ok=True)
    stamp = time.strftime("%Y%m%d-%H%M%S")
    env = dict(os.environ)
    env["BLCC_DELEGATE_LOG"] = "%s/probe-delegate-%s.log" % (ledgers, stamp)
    env["BLCC_PROBE_LOG"] = "%s/probe-ledger-%s.log" % (ledgers, stamp)
    q = queue.Queue()
    for r in rows:
        q.put(r)
    results, lock = [], threading.Lock()

    def worker():
        while True:
            try:
                r = q.get_nowait()
            except queue.Empty:
                return
            safe = r["obj"].replace("/", "_")
            out_obj = os.path.join(outdir, "objects", safe)
            argv = fix_argv(r["argv"], out_obj)
            t0 = time.time()
            try:
                p = subprocess.run(argv, cwd=OBJ, env=env,
                                   capture_output=True, text=True, timeout=600)
                rc, err = p.returncode, (p.stderr or "") + (p.stdout or "")
            except subprocess.TimeoutExpired:
                rc, err = 247, "TIMEOUT-600s"
            red = None
            for line in err.splitlines():
                if RED_RE.match(line):
                    red = line
                    break
            rec = {"obj": r["obj"], "src": r["src"], "rc": rc,
                   "wall_s": round(time.time() - t0, 2), "red": red,
                   "tail": err.strip().splitlines()[-1][:300] if err.strip() else ""}
            with lock:
                results.append(rec)
    workers = int(os.environ.get("M4W9_WORKERS", "8"))
    ts = [threading.Thread(target=worker) for _ in range(min(workers, 8))]
    [t.start() for t in ts]
    [t.join() for t in ts]
    results.sort(key=lambda x: x["obj"])
    with open(os.path.join(outdir, "probes.jsonl"), "w") as fh:
        for rec in results:
            fh.write(json.dumps(rec) + "\n")
    n = len(results)
    ok = sum(1 for x in results if x["rc"] == 0)
    reds = [x for x in results if x["rc"] != 0]
    withred = sum(1 for x in reds if x["red"])
    onfs = len([f for f in os.listdir(os.path.join(outdir, "objects"))
                if f.endswith(".o")])
    print("PROBE-N=%d OK=%d RED=%d RED-WITH-CLASSIFIABLE-DIAG=%d OBJ-ON-FS=%d"
          % (n, ok, len(reds), withred, onfs))
    if (ok > 10 and onfs < ok // 2) or (n > 50 and ok == 0):
        print("E6: objects-vs-verdicts incoherent — write-path or posture "
              "VACUOUS (self-check)")
        return 6
    if n > 20 and len(reds) > 5 and withred == 0:
        print("E5: reds exist but ZERO classifiable diagnostics — RED parser "
              "vacuous")
        return 5
    return 0


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "probe"
    if mode == "selftest":
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import m4_probe_selftest  # noqa: E402
        sys.exit(m4_probe_selftest.main())
    outdir = sys.argv[2] if len(sys.argv) > 2 else "."
    if mode == "universe":
        os.makedirs(outdir, exist_ok=True)
        u = collect_universe(OBJ)
        with open(os.path.join(outdir, "universe.jsonl"), "w") as fh:
            for r in u:
                fh.write(json.dumps({"obj": r["obj"], "src": r["src"]}) + "\n")
        print("UNIVERSE-N=%d" % len(u))
        sys.exit(0 if len(u) >= 100 else 3)
    if mode == "probe":
        sys.exit(do_probe(outdir))
    if mode == "probe-list":
        only = {ln.strip() for ln in open(sys.argv[3]) if ln.strip()}
        sys.exit(do_probe(outdir, only=only))
    print("E2: unknown mode")
    sys.exit(2)
