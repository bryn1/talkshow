import hashlib, json, os, re, subprocess, sys
sys.path.insert(0,'tests')
from test_core_m4waz1 import _ledger_clean_src
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAN=json.load(open(f"{ROOT}/tests/fixtures/m4waz2/accepted-672-shas-m6o.json"))
OUT=f"{ROOT}/.tmp/census_diag_out"
def funcs(path):
    out=subprocess.run(['objdump','-d','--no-show-raw-insn',path],capture_output=True,text=True).stdout
    res={}; cur=None; curfn=[]
    for line in out.splitlines():
        m=re.match(r'^[0-9a-f]+ <([^>]+)>:',line)
        if m:
            if cur: res[cur]=curfn
            cur=m.group(1); curfn=[]
        elif cur and re.match(r'\s*[0-9a-f]+:',line):
            ins=line.split(':',1)[1].strip()
            curfn.append(ins)
    if cur: res[cur]=curfn
    return res
def norm(x):
    # keep mnemonic, replace addrs/labels/imms with class
    parts=x.split(None,1); mn=parts[0]; ops=parts[1] if len(parts)>1 else ''
    ops=re.sub(r'0x[0-9a-fA-F]+','IMM',ops); ops=re.sub(r'-?[0-9]+','N',ops)
    ops=re.sub(r'\.L\S+','LBL',ops); ops=re.sub(r'<[^>]*>','',ops)
    ops=re.sub(r'#[^\n]*','',ops).strip()
    return f"{mn} {ops}".strip()
def diff_fn(g,c):
    for i,(a,b) in enumerate(zip(g,c)):
        if norm(a)!=norm(b): return f"@{i} {norm(a)} != {norm(b)}"
    if len(g)!=len(c): return f"count {len(g)} vs {len(c)}"
    return "equal"
bad=[s for s in sorted(MAN) if hashlib.sha256(open(os.path.join(OUT,s+'.o'),'rb').read()).hexdigest()!=MAN[s]]
prefs={}
for s in bad: prefs.setdefault(s.split('_')[0],[]).append(s)
sample=[]
for k,v in sorted(prefs.items()):
    step=max(1,len(v)//8); sample+=v[::step][:8]
bylen=sorted(bad,key=lambda s: len(_ledger_clean_src(s)))
sample+=bylen[:4]+bylen[-4:]
sample=sorted(set(sample))[:40]
res={}
for s in sample:
    src=os.path.join(OUT,s+'.clean.c')
    if not os.path.exists(src): open(src,'w').write(_ledger_clean_src(s))
    os.makedirs(f"{ROOT}/.tmp/s63cache",exist_ok=True)
    g=f"{ROOT}/.tmp/s63cache/{s}_g.o"; c=f"{ROOT}/.tmp/s63cache/{s}_c.o"
    if not os.path.exists(g):
        subprocess.run([sys.executable,'-m','blcc','-c',src,'-o',g],cwd=ROOT,capture_output=True,text=True,timeout=120)
    if not os.path.exists(c):
        subprocess.run([f"{ROOT}/c/build/blcc",'-c',src,'-o',c],capture_output=True,text=True,timeout=120)
    gf,cf=funcs(g),funcs(c)
    if set(gf)!=set(cf):
        only_g=sorted(set(gf)-set(cf))[:3]; only_c=sorted(set(cf)-set(gf))[:3]
        res[s]=f"FUNCSET only_golden={only_g} only_C={only_c}"; print(s,res[s]); continue
    found=None
    for fn in gf:
        d=diff_fn(gf[fn],cf[fn])
        if d!="equal": found=f"{fn}: {d}"; break
    res[s]=found or "funcs-equal (data/symtab diff)"; print(s,res[s])
from collections import Counter
print('HISTOGRAM fn-first-diff-pattern')
def key(v):
    m=re.search(r': (@\d+ )?(.*)',v)
    return m.group(2) if m else v
for k,v in Counter(key(x) for x in res.values()).most_common(25): print(v,k)
json.dump(res,open(f"{ROOT}/.tmp/survey63.json",'w'),indent=1)
