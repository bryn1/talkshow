import hashlib, json, os, re, subprocess, sys
sys.path.insert(0,'tests')
from test_core_m4waz1 import _ledger_clean_src
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAN=json.load(open(f"{ROOT}/tests/fixtures/m4waz2/accepted-672-shas-m6o.json"))
OUT=f"{ROOT}/.tmp/census_diag_out"
def secs(path):
    out=subprocess.run(['readelf','-W','-S',path],capture_output=True,text=True).stdout
    d={}
    for m in re.finditer(r'\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+\S+\s+(\d+)\s+(\d+)', out):
        name,typ,addr,off,size,link,info,align,entsz = m.groups() if len(m.groups())>=9 else (None,)*9
        # groups: name,addr,off,size,link,info,align,entsz -> adjust
    # simpler manual parse
    rows=[]
    for line in out.splitlines():
        m=re.search(r'\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+(\d+)\s+(\d+)\s+(\d+)', line)
        if m: rows.append((m.group(1),m.group(2),int(m.group(3),16),int(m.group(4),16),int(m.group(5),16),int(m.group(6)),int(m.group(7)),int(m.group(8))))
    data=open(path,'rb').read()
    return rows,data
def bucket(g,c):
    try: gs,gd=secs(g); cs,cd=secs(c)
    except Exception as e: return 'parse_error:'+str(e)[:40]
    gn=[r[0] for r in gs]; cn=[r[0] for r in cs]
    if gn!=cn: return f'section_order/count:{gn} vs {cn}'
    for gr,cr in zip(gs,cs):
        if gr[4]!=cr[4]: return f'{gr[0]}_size:{gr[4]} vs {cr[4]}'
        gb=gd[gr[3]:gr[3]+gr[4]]; cb=cd[cr[3]:cr[3]+cr[4]]
        if gb!=cb:
            i=next((k for k in range(min(len(gb),len(cb))) if gb[k]!=cb[k]), min(len(gb),len(cb)))
            return f'{gr[0]}_bytes@{i}'
    return 'header/other (sections equal)'
# stratified sample: mismatched sorted by name, pick every Nth within prefix groups + size variety
bad=[s for s in sorted(MAN) if hashlib.sha256(open(os.path.join(OUT,s+'.o'),'rb').read()).hexdigest()!=MAN[s]]
print('bad',len(bad))
prefs={}
for s in bad:
    k=s.split('_',1)[0] if '_' in s else s
    prefs.setdefault(s.split('_')[0],[]).append(s)
sample=[]
for k,v in sorted(prefs.items()):
    step=max(1,len(v)//8); sample+=v[::step][:8]
# add size extremes: smallest/largest 4 by src len
bylen=sorted(bad,key=lambda s: len(_ledger_clean_src(s)))
sample+=bylen[:4]+bylen[-4:]
sample=sorted(set(sample))[:40]
print('sample',len(sample),sample)
res={}
for s in sample:
    src=os.path.join(OUT,s+'.clean.c')
    if not os.path.exists(src): open(src,'w').write(_ledger_clean_src(s))
    g=f"{ROOT}/.tmp/survey52_g.o"; c=f"{ROOT}/.tmp/survey52_c.o"
    rg=subprocess.run([sys.executable,'-m','blcc','-c',src,'-o',g],cwd=ROOT,capture_output=True,text=True,timeout=120)
    rc=subprocess.run([f"{ROOT}/c/build/blcc",'-c',src,'-o',c],capture_output=True,text=True,timeout=120)
    if rg.returncode or rc.returncode: res[s]=f'regen_rc g={rg.returncode} c={rc.returncode}'; continue
    b=bucket(g,c); res[s]=b; print(s,b)
from collections import Counter
print('HISTOGRAM')
for k,v in Counter(res.values()).most_common(): print(v,k)
json.dump(res,open(f"{ROOT}/.tmp/survey52.json",'w'),indent=1)
