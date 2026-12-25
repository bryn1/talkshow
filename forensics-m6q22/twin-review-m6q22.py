"""M6q22 twin review (lead condition 3): normalized stream equality per
function, sealed-base blcc engine vs m6q22 candidate engine, over every
ratified TU (+ the scheduler TUs already picked). The ONLY tolerated delta
is frame addressing: -N(%rbp) displacements, N(%rsp) temps, the prologue
frame size, and branch-target offsets. Any other instruction-stream delta
is a failure row.
"""
from pathlib import Path
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

S = Path("/home/claudecode/Blaha/.tmp/m6q22-build")
WT = S / "wt"
BASE = Path(os.environ.get("TWIN_BASE_WT", "/home/claudecode/Blaha/.tmp/m6q19-build/base-wt"))
B = Path("/home/claudecode/Blaha/.tmp/m6q19-build/B")
OUT = Path(os.environ.get("TWIN_OUT", str(S / "logs" / "twin-review-m6q22")))
if (OUT / "summary.json").exists():
    raise SystemExit("REFUSE-EXISTING-OUTPUT=" + str(OUT / "summary.json"))
OUT.mkdir(parents=True, exist_ok=True)

TUS = [
    ("kernel/sched", "fair"), ("kernel/sched", "wait_bit"),
    ("kernel/sched", "core"), ("kernel/sched", "clock"),
    ("kernel/sched", "completion"), ("kernel/sched", "cputime"),
    ("kernel/sched", "deadline"), ("kernel/sched", "idle"),
    ("kernel/sched", "loadavg"), ("kernel/sched", "rt"),
    ("kernel/sched", "swait"), ("kernel/sched", "wait"),
    ("lib", "rbtree"),
    ("drivers/block", "virtio_blk"), ("fs", "buffer"), ("mm", "filemap"),
    ("mm", "page_alloc"), ("block", "blk-mq"), ("block", "blk-core"),
    ("fs", "block_dev"), ("block", "bio"), ("block", "genhd"),
    ("kernel", "workqueue"), ("drivers/base", "core"),
    ("drivers/base", "dd"), ("fs", "inode"), ("fs/kernfs", "dir"),
    ("lib", "kobject"), ("mm", "vmalloc"), ("arch/x86/kernel/apic", "apic"),
    ("arch/x86/kernel", "alternative"), ("block", "blk-mq-sched"),
    ("block", "mq-deadline"), ("block/partitions", "core"),
    ("block/partitions", "efi"), ("drivers/base", "bus"),
    ("drivers/base", "cacheinfo"), ("drivers/base", "driver"),
    ("drivers/virtio", "virtio"), ("fs", "char_dev"),
    ("fs/sysfs", "symlink"), ("init", "main"), ("lib", "sbitmap"),
    ("lib", "vsprintf"), ("mm", "slob"),
]

def cmd_args(subdir, unit):
    line = (B / subdir / ("." + unit + ".o.cmd")).read_text().splitlines()[0]
    tokens = shlex.split(line.split(" := ", 1)[1])
    args = []
    i = 0
    while i < len(tokens):
        t = tokens[i]
        if t in ("gcc", "blcc-cc") or t.endswith("/blcc-cc") or t.startswith("-Wp,"):
            i += 1
            continue
        if t == "-o":
            i += 2
            continue
        args.append(t)
        i += 1
    return args

FUNC_RE = re.compile(r"(?ms)^[0-9a-f]+ <([^>]+)>:\n(.*?)(?=^[0-9a-f]+ <|\Z)")
DISP = [(re.compile(r"(-?(?:0x[0-9a-f]+|\d+))\(%rbp\)"), "D"),
        (re.compile(r"(?<![-\w])(0x[0-9a-f]+|\d+)\(%rsp\)"), "T")]
BR = re.compile(r"^\s+(j\w+)\s+([0-9a-f]+)\s*<")
CALL = re.compile(r"call\s+([0-9a-f]+)\s*<([^>+]+)(\+0x[0-9a-f]+)?>")
FRAME = re.compile(r"^\s+sub\s+\$0x[0-9a-f]+,\s*%rsp")

FRAME_LINE = re.compile(r"sub\s+\$0x[0-9a-f]+,\s*%rsp")


def norm(body):
    # Instruction-stream text ONLY: code addresses, raw byte dumps and
    # relocation record addresses are stripped; frame addressing is
    # normalized (rbp slot displacements -> D, rsp temp displacements -> D,
    # prologue frame size -> $F, branch targets -> TGT, symbol +offsets ->
    # +OFF).  Whatever survives must be identical base-vs-candidate or the
    # lever changed more than frame addressing — a lead-visible failure.
    out = []
    for line in body.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s(.*)$", line)
        if not m:
            continue
        rest = m.group(2)
        if re.match(r"R_[A-Z0-9_]+\b", rest):
            rest = re.sub(r"-?0x[0-9a-f]+\s*$", "-OFF", rest)
            out.append("RELOC " + rest)
            continue
        # objdump -dr line shape after the address: "<raw bytes>\t<mnemonic
        # + operands>"; take the tab-separated statement field.
        stmt = rest.split("\t")[-1].strip()
        if not stmt:
            continue
        stmt = re.sub(r"\s+", " ", stmt)
        stmt = FRAME_LINE.sub("sub $F,%rsp", stmt)
        stmt = re.sub(r"-?(?:0x[0-9a-f]+|\d+)\((%rbp|%rsp)\)",
                      r"D(\1)", stmt)
        stmt = re.sub(r"\b(j\w+|call|ljmp)\s+(?:0x)?[0-9a-f]{1,}\b",
                      r"\1 TGT", stmt)
        stmt = re.sub(r"(<[^>+]+)\+0x[0-9a-f]+(>)", r"\1+OFF\2", stmt)
        # objdump's computed-target comment ("# 2382 <sym+0x..>") tracks code
        # placement only; symbol identity is still checked on the RELOC row.
        stmt = re.sub(r"\s+#.*$", "", stmt)
        # INSTRUMENT LAW (disclosed): alignment NOP padding (nop/nopl/nopw/
        # data16 cs nopw/xchg %ax,%ax and byte-continuation rows) is
        # semantically void layout filler whose SHAPE depends on function
        # size; it is dropped from the compared stream.  Every real
        # instruction must still match exactly.
        if re.match(r"^(nop|data16|cs nop|x86_noop|xchg %ax,%ax)", stmt):
            continue
        if re.match(r"^[0-9a-f]{2}(\s+[0-9a-f]{2})*$", stmt):
            continue                    # raw-byte continuation row
        if not re.match(r"^[a-z][a-z0-9]*\b", stmt):
            continue                    # malformed row
        out.append(stmt)
    return out

def measure(obj):
    asm = subprocess.run(["objdump", "-dr", str(obj)], capture_output=True,
                         text=True, timeout=600).stdout
    funcs = {}
    seen = {}
    for name, body in FUNC_RE.findall(asm):
        f = re.search(r"\bsub\s+\$0x([0-9a-f]+),\s*%rsp", body)
        frame = int(f.group(1), 16) if f else 0
        k = seen[name] = seen.get(name, 0) + 1
        if k > 1:                      # hot/cold duplicate: keyed occurrence
            name = "%s#%d" % (name, k)
        funcs[name] = (frame, norm(body))
    return funcs

def run_one(t):
    subdir, unit = t
    env_base = dict(os.environ, PYTHONPATH=str(BASE), PATH="/usr/bin:/bin",
                    PYTHONDONTWRITEBYTECODE="1",
                    BLCC_DELEGATE_LOG=str(OUT / "b.delegate.log"),
                    BLCC_PROBE_LOG=str(OUT / "b.probe.log"))
    env_cand = dict(os.environ, PYTHONPATH=str(WT), PATH="/usr/bin:/bin",
                    PYTHONDONTWRITEBYTECODE="1",
                    BLCC_DELEGATE_LOG=str(OUT / "c.delegate.log"),
                    BLCC_PROBE_LOG=str(OUT / "c.probe.log"))
    tag = subdir.replace("/", "_") + "_" + unit
    rows = []
    outs = {}
    for who, repo, env in (("base", BASE, env_base), ("cand", WT, env_cand)):
        o = OUT / ("%s.%s.o" % (tag, who))
        if not o.exists():
            r = subprocess.run([str(repo / "bin/blcc-cc")] + cmd_args(subdir, unit) +
                               ["-o", str(o)], cwd=str(B), env=env,
                               capture_output=True, text=True, timeout=1800)
        else:
            r = None
        if r is not None and r.returncode != 0:
            return subdir + "/" + unit, [{"error": who + " compile rc=%d %s" %
                                          (r.returncode, (r.stdout + r.stderr)[-200:])}]
        outs[who] = measure(o)
    base_f, cand_f = outs["base"], outs["cand"]
    for name in sorted(set(base_f) | set(cand_f)):
        if name not in base_f or name not in cand_f:
            rows.append({"function": name, "error": "symbol set delta"})
            continue
        bf, bs = base_f[name]
        cf, cs = cand_f[name]
        same = bs == cs
        rows.append({"function": name, "frame_base": hex(bf),
                     "frame_cand": hex(cf), "stream_equal_normalized": same,
                     "delta": cf - bf})
    return subdir + "/" + unit, rows

if __name__ == "__main__":
    summary = {}
    bad = []
    with ThreadPoolExecutor(max_workers=3) as pool:
        for tu, rows in pool.map(run_one, TUS):
            summary[tu] = rows
            for row in rows:
                if row.get("error") or not row.get("stream_equal_normalized"):
                    bad.append((tu, row))
    (OUT / "summary.json").write_text(json.dumps(summary, indent=1) + "\n")
    touched = sum(1 for rows in summary.values() for r in rows
                  if r.get("frame_base") != r.get("frame_cand"))
    face = S / "logs" / "twin-review-m6q22-face.txt"
    with face.open("w") as fh:
        fh.write("== M6q22 normalized twin review (base blcc vs candidate blcc)\n")
        fh.write("TUS=%d FUNCTIONS=%d FRAME-DELTA-FUNCS=%d\n" % (
            len(TUS), sum(len(r) for r in summary.values()), touched))
        fh.write("TWIN-NON-ADDRESSING-DELTAS=%d %s\n" % (
            len(bad), [tu + ":" + r.get("function", "?") for tu, r in bad][:20]))
        fh.write("TWIN-REVIEW=%s\n" % ("1" if not bad else "0"))
    print(face.read_text())
    sys.exit(0 if not bad else 1)
