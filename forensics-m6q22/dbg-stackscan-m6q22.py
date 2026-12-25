#!/usr/bin/env python3
"""M6q22 blocked-stack scan: attach gdb to hung QEMU; scan vmalloc task-stack
region for 16K blocks dense in kernel-text return addresses; dump the
symbolized chain of the best candidate (the blocked initcall task)."""
import gdb, re, struct, os
from pathlib import Path

S = Path("/home/claudecode/Blaha/.tmp/m6q22-build")
syms = []
for line in (S / "M-M-ship/System.map").read_text().splitlines():
    a, t, n = line.split()
    syms.append((int(a, 16), t, n))
syms.sort()
def sym(a):
    lo, hi = 0, len(syms) - 1
    best = None
    while lo <= hi:
        mid = (lo + hi) // 2
        if syms[mid][0] <= a:
            best = mid; lo = mid + 1
        else:
            hi = mid - 1
    return "%s+0x%x" % (syms[best][2], a - syms[best][0]) if best is not None else "?"
TEXT_LO, TEXT_HI = syms[0][0], syms[-1][0]

gdb.execute("set pagination off")
gdb.execute("target remote :" + os.environ.get("GDB_PORT", "1234"))
inf = gdb.selected_inferior()
face = []
BASE, END = 0xffffc90000000000, 0xffffc90002000000   # 32MB of task stacks
STEP = 0x1000
for off in range(0, END - BASE, STEP):
    try:
        mem = inf.read_memory(BASE + off, STEP).tobytes()
    except gdb.MemoryError:
        continue
    hits = []
    for i in range(0, STEP, 8):
        v = struct.unpack_from("<Q", mem, i)[0]
        if TEXT_LO <= v < TEXT_HI:
            hits.append((off + i, v))
    if len(hits) >= 4:
        face.append("== stack-block @%x (%d text ptrs)" % (BASE + off, len(hits)))
        for addr, v in hits:
            face.append("   +%04x  %s" % (addr, sym(v)))
face.append("done scan")
(S / "logs/dbg5/stackscan-face.txt").parent.mkdir(exist_ok=True)
(S / "logs/dbg5/stackscan-face.txt").write_text("\n".join(face))
gdb.execute("detach")
print("blocks-with-4+-ptrs:", sum(1 for l in face if l.startswith("==")))
