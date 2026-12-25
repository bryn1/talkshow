#!/bin/bash
# finish-variant.sh O ENGINE TU:o ... — run AFTER the tree's churn walk is DONE.
# Recompile variant objects (post-walk so nothing clobbers them), make the
# global kconfig dep older than all objects is IMPOSSIBLE (it must be OLDER:
# objects must be newer) — law learned: compile variants, then touch NOTHING
# (auto.conf stale-era already < fresh variants), BUT other march-era objects
# are older than auto.conf from the walk's own churn (walk rebuilt them at
# 08:2x+ era, newer than the 08:2x touch? walk objects written DURING walk >
# auto.conf touch ✓) → stable link = only-link. Then bzImage.
set -u
O=$1; ENGINE=$2; shift 2
S=/home/claudecode/Blaha/.tmp/m6q22-build
KB=/home/claudecode/Blaha/m4-w20d-kbuild/kcopy
export XDG_RUNTIME_DIR=/run/user/1000 PYTHONDONTWRITEBYTECODE=1
python3 - "$O" "$ENGINE" "$@" <<'PY'
import shlex,subprocess,hashlib,sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
O=Path(sys.argv[1]); eng=sys.argv[2]; outs=[s.split(":",1)[1] for s in sys.argv[3:]]
def one(out):
    env={"PATH":"/usr/bin:/bin","PYTHONDONTWRITEBYTECODE":"1","PYTHONPATH":eng,
     "BLCC_DELEGATE_LOG":str(O/"delegate.log"),"BLCC_PROBE_LOG":str(O/"probe.log")}
    cf=O/Path(out).parent/("."+Path(out).name+".cmd")
    cmdline=[l for l in cf.read_text().splitlines() if " :=" in l][0].split(" :=",1)[1].strip()
    toks=shlex.split(cmdline); toks[0]=str(Path(eng)/"bin/blcc-cc")
    i=toks.index("-o"); del toks[i:i+2]; toks+=["-o",out]
    (O/out).unlink(missing_ok=True)
    r=subprocess.run(toks,cwd=str(O),env=env,capture_output=True,text=True,timeout=1800)
    a=hashlib.sha256((O/out).read_bytes()).hexdigest()[:10]
    b=hashlib.sha256((Path("/home/claudecode/Blaha/.tmp/m6q22-build/M-M-ship")/out).read_bytes()).hexdigest()[:10]
    return out,r.returncode,(a!=b)
with ThreadPoolExecutor(max_workers=5) as ex: res=list(ex.map(one,outs))
bad=[r for r in res if r[1]!=0]
print("FAILS",bad) if bad else None
print("compiled",len(res),"moved",sum(1 for r in res if r[2]))
raise SystemExit(1 if bad else 0)
PY
[ $? -ne 0 ] && exit 3
rm -f "$O/vmlinux" "$O/System.map" "$O/arch/x86/boot/bzImage"
RCC=$S/wt/bin/blcc-cc
n1=$(make -C "$KB" O="$O" ARCH=x86_64 CC="$RCC" HOSTCC=gcc -j8 vmlinux 2>&1 | grep -c "^  CC ")
n2=$(make -C "$KB" O="$O" ARCH=x86_64 CC="$RCC" HOSTCC=gcc -j8 bzImage 2>&1 | grep -c "^  CC ")
echo "LINK-CC $n1 $n2"
[ "$n1" -gt 3 ] && { echo "CHURNED-AGAIN-ABORT"; exit 4; }
sha256sum "$O/arch/x86/boot/bzImage" | cut -c1-12
