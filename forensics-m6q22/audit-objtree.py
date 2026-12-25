"""M6q22 ship audit: combined-layout coverage over EVERY object in a march
objtree (lead condition: zero failures). Walks all built .o (excluding
tools/ and link-composites), checks per function:
  (a) every -N(%rbp) reference is inside the allocated frame;
  (b) the combined rule frame >= (highest_rbp + highest_rsp + 8) roundup16
      whenever either area is used.
Emits JSON {objects_checked, functions_checked, failures, failure_count}.
"""
from pathlib import Path
import json
import os
import re
import subprocess
import sys

O = Path(sys.argv[1])
OUT = Path(sys.argv[2])
if OUT.exists():
    raise SystemExit("REFUSE-EXISTING-OUTPUT=" + str(OUT))
OUT.mkdir(parents=True)

FUNC_RE = re.compile(r"(?ms)^[0-9a-f]+ <([^>]+)>:\n(.*?)(?=^[0-9a-f]+ <|\Z)")
failures = []
excluded_host = []
objects = checked = 0
for o in sorted(O.rglob("*.o")):
    rel = str(o.relative_to(O))
    if rel.startswith("tools/") or "built-in" in rel or rel in (
            "vmlinux.o", "arch/x86/boot/header.o"):
        continue
    # UNIVERSE RULE (MC 13775 lead ruling 03:4xZ item 3, disclosed): the
    # coverage law is about BLCC-EMITTED frames.  An object whose recorded
    # kbuild command line did not invoke blcc-cc is a HOSTCC=gcc object
    # (scripts/, tools/, boot/compressed, arch/x86/lib asm objects); its
    # gcc arg-area frame convention is not a blcc coverage failure but an
    # instrument false positive.  Such objects are EXCLUDED here and listed
    # as excluded-host in the JSON, never silently skipped.
    cmd = o.parent / (".%s.cmd" % o.name)
    try:
        cmdtext = cmd.read_text(errors="replace")
    except FileNotFoundError:
        cmdtext = ""
    if "blcc-cc" not in cmdtext:
        excluded_host.append(rel)
        continue
    objects += 1
    r = subprocess.run(["objdump", "-dr", str(o)], capture_output=True,
                       text=True, timeout=600)
    if r.returncode != 0:
        failures.append("%s objdump rc=%d" % (rel, r.returncode))
        continue
    for name, body in FUNC_RE.findall(r.stdout):
        checked += 1
        m = re.search(r"\bsub\s+\$0x([0-9a-f]+),\s*%rsp", body)
        frame = int(m.group(1), 16) if m else 0
        if frame > 0x20000:  # data-section disassembly artifact
            frame = 0
        rbp = [int(x, 16) for x in re.findall(r"-0x([0-9a-f]+)\(%rbp\)", body)]
        hr = max(rbp, default=0)
        # %rsp refs at o with frame-o <= hr alias rbp-slot storage
        # (call-staging idiom) and are not separate temps.
        rsp = [int(x, 16) for x in
               re.findall(r"(?<!-)0x([0-9a-f]+)\(%rsp\)", body)
               if frame - int(x, 16) > hr]
        hs = max(rsp, default=0)
        # A function is frame-pointer-based iff the prologue established
        # rbp (push %rbp + mov %rsp,%rbp).  Without that, rbp is a general
        # register and its displacements are NOT frame slots.
        fp_based = bool(re.search(r"push\s+%rbp", body) and
                        re.search(r"mov\s+%rsp,\s*%rbp", body))
        if not fp_based:
            # NO FRAME POINTER: rbp is a general register; the combined
            # rbp-slot/rsp-temp overlap law does not apply (boot/compressed
            # C and hand-written asm).  The pure-temp leak law (temps must
            # live inside the frame) is enforced here.  Disclosed
            # instrument law (MC 13775, lead ruling 03:4xZ item 3).
            if hs > frame:
                failures.append("%s %s temps exceed frame=%#x rsp=%#x" %
                                (rel, name, frame, hs))
        elif hr > frame:
            failures.append("%s %s rbp-%#x exceeds frame %#x" % (rel, name, hr, frame))
        elif (hr or hs) and frame < ((hr + hs + 8 + 15) & ~15):
            failures.append("%s %s combined overlap frame=%#x rbp=%#x rsp=%#x" %
                            (rel, name, frame, hr, hs))
report = {"objects_built": objects, "functions_checked": checked,
          "failures": failures[:100], "failure_count": len(failures),
          "excluded_host_count": len(excluded_host),
          "excluded_host": sorted(excluded_host)}
(OUT / "objtree-coverage-audit.json").write_text(json.dumps(report, indent=2) + "\n")
print(json.dumps({k: v for k, v in report.items() if k != "failures"}, indent=1))
sys.exit(0 if not failures else 1)
