#!/bin/bash
# Unchanged M5 boot harness: usage boot-m6q22.sh IMAGE LABEL
# Same wrapper as m6q21; the harness itself is never modified.
set -u
if [ "$#" -ne 2 ]; then
  echo "usage: $0 IMAGE LABEL" >&2
  exit 2
fi
IMAGE=$1
LABEL=$2
S=/home/claudecode/Blaha/.tmp/m6q22-build
OUT=$S/logs/boot
mkdir -p "$OUT"
LOG=$OUT/$LABEL-serial.log
FACE=$OUT/$LABEL-face.txt
WRAPPER=$OUT/$LABEL-wrapper.txt
echo "== $LABEL M5 start $(date -u +%FT%TZ)" > "$FACE"
/home/claudecode/Blaha/boot-harness/boot_test.sh -t 300 -l "$LOG" "$IMAGE" > "$WRAPPER" 2>&1
RC=$?
echo "$LABEL-BOOT-RC=$RC $(date -u +%FT%TZ)" | tee -a "$FACE"
python3 - "$LOG" "$FACE" "$LABEL" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1])
text = p.read_text(errors="replace") if p.exists() else ""
with Path(sys.argv[2]).open("a") as fh:
    fh.write(f"{sys.argv[3]}-BLCC-HARNESS-OK={text.count('BLCC-HARNESS-OK')}\n")
    fh.write(f"{sys.argv[3]}-KERNEL-PANIC={text.count('Kernel panic')}\n")
    fh.write(f"{sys.argv[3]}-STACK-OVERFLOW={text.count('kernel stack overflow')}\n")
    for line in text.splitlines():
        if 'RIP:' in line or 'rb_insert_color' in line:
            fh.write(f"{sys.argv[3]}-{line}\n")
PY
exit "$RC"
