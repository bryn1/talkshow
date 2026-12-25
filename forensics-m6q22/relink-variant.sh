#!/bin/bash
# Fast variant relink (MC 13775): rebuild chosen TUs with ENGINE in copied
# objtree O, then relink WITHOUT the kconfig-churn full walk: after flushing
# kconfig once, make every object newer than the regenerated config files so
# all stale targets look fresh; then vmlinux + bzImage.
# usage: relink-variant.sh O ENGINE TU1:PATH... (PATH = objtree-relative .o)
set -u
O=$1; ENGINE=$2; shift 2
S=/home/claudecode/Blaha/.tmp/m6q22-build
KB=/home/claudecode/Blaha/m4-w20d-kbuild/kcopy
export XDG_RUNTIME_DIR=/run/user/1000 PYTHONDONTWRITEBYTECODE=1
export BLCC_DELEGATE_LOG=$O/delegate.log BLCC_PROBE_LOG=$O/probe.log
for spec in "$@"; do
  out=${spec#*:}
  python3 - "$O" "$ENGINE" "$out" <<'PY'
import shlex,subprocess,sys
from pathlib import Path
O,eng,out = map(Path[0] if False else str, (sys.argv[1],sys.argv[2],sys.argv[3]))
cmdf = Path(O, Path(out).parent, "." + Path(out).name + ".cmd")
cmdline = None
for l in cmdf.read_text().splitlines():
    if " :=" in l:
        cmdline = l.split(" :=", 1)[1].strip(); break
toks = shlex.split(cmdline); toks[0] = str(Path(eng) / "bin/blcc-cc")
i = toks.index("-o"); del toks[i:i+2]; toks += ["-o", out]
p = Path(O, out); p.unlink(missing_ok=True)
env = {"PATH": "/usr/bin:/bin", "PYTHONDONTWRITEBYTECODE": "1",
       "PYTHONPATH": str(Path(eng)),
       "BLCC_DELEGATE_LOG": O + "/delegate.log",
       "BLCC_PROBE_LOG": O + "/probe.log"}
r = subprocess.run(toks, cwd=O, env=env, capture_output=True, text=True, timeout=1800)
print(out, "rc", r.returncode, r.stderr[-200:] if r.returncode else "")
raise SystemExit(r.returncode)
PY
  [ $? -ne 0 ] && exit 3
done
make -C "$KB" O="$O" ARCH=x86_64 olddefconfig > "$O/olddef.log" 2>&1 || exit 4
find "$O" -name "*.o" -exec touch {} +
rm -f "$O/vmlinux" "$O/System.map" "$O/arch/x86/boot/bzImage"
# RELINK_CC = the engine path RECORDED in the tree's .cmd files (march wt) —
# anything else trips if_changed's command-line comparison and churns the
# whole walk.
RELINK_CC=${RELINK_CC:-/home/claudecode/Blaha/.tmp/m6q22-build/wt/bin/blcc-cc}
make -C "$KB" O="$O" ARCH=x86_64 CC="$RELINK_CC" HOSTCC=gcc -j8 vmlinux > "$O/relink-vmlinux.log" 2>&1 || { tail -5 "$O/relink-vmlinux.log"; exit 5; }
make -C "$KB" O="$O" ARCH=x86_64 CC="$RELINK_CC" HOSTCC=gcc -j8 bzImage > "$O/relink-bzimage.log" 2>&1 || { tail -5 "$O/relink-bzimage.log"; exit 6; }
grep -c "  CC " "$O/relink-vmlinux.log" "$O/relink-bzimage.log"
ls -la "$O/arch/x86/boot/bzImage"
