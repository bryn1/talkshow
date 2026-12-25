#!/usr/bin/env python3
"""M6q22 hang forensics v3: boot ship bytes with -s (gdbstub); when serial
stalls, attach gdb to vmlinux and take all-CPU backtraces."""
import os, re, subprocess, time
from pathlib import Path

S = Path("/home/claudecode/Blaha/.tmp/m6q22-build")
D = S / "logs/dbg3"
D.mkdir(exist_ok=True)
LOG, FIFO = D / "serial.log", D / "stdin.fifo"
subprocess.run(["rm", "-rf", str(FIFO)], check=True)
os.mkfifo(str(FIFO))
VDISK = D / "vdisk.img"
VDISK.write_bytes(b""); subprocess.run(["truncate", "-s", "64M", str(VDISK)], check=True)
qemu = ["qemu-system-x86_64", "-machine", "q35", "-m", "512", "-smp", "2",
        "-display", "none", "-no-reboot", "-s",
        "-kernel", str(S / "M-M-ship/arch/x86/boot/bzImage"),
        "-initrd", "/home/claudecode/Blaha/boot-harness/initramfs.cpio.gz",
        "-append", "console=ttyS0 rdinit=/init panic=1",
        "-chardev", "stdio,id=ser0,signal=off", "-serial", "chardev:ser0",
        "-drive", "file=%s,if=none,id=disk0,format=raw,readonly=on" % VDISK,
        "-device", "virtio-blk-pci,drive=disk0",
        "-netdev", "user,id=n0", "-device", "virtio-net-pci,netdev=n0"]
p = subprocess.Popen(qemu, stdin=subprocess.DEVNULL,
                     stdout=open(LOG, "w"), stderr=subprocess.STDOUT)
try:
    last, stable = "", 0
    t0 = time.time()
    while time.time() - t0 < 240:
        txt = LOG.read_text(errors="replace")
        if "ttyS0 at I/O" in txt:
            if txt == last: stable += 1
            else: stable, last = 0, txt
            if stable >= 9: break
        else:
            last = ""
        time.sleep(5)
    bt = subprocess.run(["gdb", "-q", "-batch",
                         "-ex", "set inferior-crashing off",
                         "-ex", "target remote :" + os.environ.get("GDB_PORT", "1234"),
                         "-ex", "info threads",
                         "-ex", "thread apply all bt",
                         str(S / "M-M-ship/vmlinux")],
                        capture_output=True, text=True, timeout=120)
    (D / "bt-face.txt").write_text(bt.stdout + "\n--STDERR--\n" + bt.stderr)
    print(bt.stdout[-3000:])
finally:
    p.terminate()
