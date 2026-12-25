#!/usr/bin/env python3
"""M6q22 probe-path bisection v3: gdb logging breakpoints (stop()=False =
auto-continue). Run inside gdb: gdb -q vmlinux -x this. Requires QEMU -s up."""
import gdb, time, os
from pathlib import Path

FACE = Path("/home/claudecode/Blaha/.tmp/m6q22-build/logs/dbg4/hits.log")
SYMS = ("do_one_initcall", "virtio_pci_probe", "virtio_pci_modern_probe",
        "virtio_dev_probe", "really_probe", "virtblk_probe", "init_vq",
        "virtblk_get_id", "virtblk_name_format", "virtblk_get_cache_mode",
        "virtio_add_status", "device_add_disk")
addr = {}
for line in open("/home/claudecode/Blaha/.tmp/m6q22-build/M-M-ship/System.map"):
    a, t, n = line.split()
    if n in SYMS:
        addr.setdefault(n, int(a, 16))
gdb.execute("set pagination off")
gdb.execute("target remote :" + os.environ.get("GDB_PORT", "1234"))
fh = FACE.open("a", buffering=1)
class L(gdb.Breakpoint):
    def __init__(self, a, n):
        super().__init__("*0x%x" % a)
        self.n = n
        self.count_total = 0
    def stop(self):
        self.count_total += 1
        fh.write("HIT %s #%d\n" % (self.n, self.count_total))
        return False
for n, a in addr.items():
    L(a, n)
    fh.write("SET %s %s\n" % (n, hex(a)))
fh.write("CONT\n")
try:
    gdb.execute("continue")
except KeyboardInterrupt:
    pass
gdb.execute("detach")
