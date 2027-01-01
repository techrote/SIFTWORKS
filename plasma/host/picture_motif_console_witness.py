# SPDX-License-Identifier: GPL-3.0-only
"""Canonical console motif query: independent literal-picture and persistence checks."""
import pathlib,re,subprocess,sys,tempfile
exe=pathlib.Path(sys.argv[1]).resolve()
checks=0

def check(value,label):
    global checks
    checks+=1
    if not value: raise AssertionError(label)

def run(root,commands):
    p=subprocess.run([str(exe)],input="\n".join(commands+["quit",""]),text=True,capture_output=True,cwd=root,timeout=60)
    check(p.returncode==0,"actual console exit")
    return p.stdout,p.stderr

def grids(out,w,h):
    rows=[r.removeprefix("> ") for r in out.splitlines()]
    rows=[r for r in rows if len(r)==w and re.fullmatch(r"[.#MFSgAS]+",r)]
    check(len(rows)==2*h,"two actual endpoint picture dumps")
    return rows[:h],rows[h:]

def oracle(ref,now,tile,search):
    l,t,r,b=tile;sl,st,sr,sb=search;w=r-l;h=b-t
    token=tuple(row[l:r] for row in ref[t:b]);check(set(''.join(token))=={'.'},"unambiguous empty tile; no encoded colour alias")
    counts=[0]*4;origins=[];names=['neither','lost','gained','both']
    for y in range(st,sb-h+1):
        for x in range(sl,sr-w+1):
            code=int(tuple(row[x:x+w] for row in ref[y:y+h])==token)+2*int(tuple(row[x:x+w] for row in now[y:y+h])==token)
            counts[code]+=1
            if code:origins.append((x,y,names[code]))
    return tuple(counts),origins

def reports(out):
    rows=[]
    for block in out.split('Fictional exact palette motif |')[1:]:
        counts=re.search(r'Motif census: neither (\d+) \| lost (\d+) \| gained (\d+) \| both (\d+)',block)
        page=re.search(r'Motif matching origins: (\d+) \| page (\d+) of (\d+) \(zero based\) \| shown \[(\d+),(\d+)\)',block)
        check(counts and page,"complete census and explicit page")
        rows.append((tuple(map(int,counts.groups())),tuple(map(int,page.groups())),[(int(x),int(y),s) for x,y,s in re.findall(r'^Origin (\d+) (\d+) (lost|gained|both)$',block,re.M)],'pending excluded: yes' in block))
    return rows

with tempfile.TemporaryDirectory(prefix="sift-motif-console-") as td:
    root=pathlib.Path(td);query='motif-search 0 0 2 2 0 0 96 58'
    out,err=run(root,['run 3','reference','section',query])
    check(not err,"ordinary etch query")
    ref,now=grids(out,96,58);etch_counts,etch_origins=oracle(ref,now,(0,0,2,2),(0,0,96,58));etch=reports(out)[0]
    check(etch[0]==etch_counts and etch_counts[2]>0 and etch[2]==etch_origins[:32],"actual etch creates exact empty motifs")
    out,err=run(root,['run 3','checkpoint','deposit','run 6','reference','section','save before.sift',query,query+' 1','save after.sift'])
    check(not err,"ordinary etch/coating + motif commands")
    ref,now=grids(out,96,58);counts,origins=oracle(ref,now,(0,0,2,2),(0,0,96,58));a,b=reports(out)
    check(sum(counts)==95*57 and counts[1]>0,"genuine lost motif origins after coating")
    for i,actual in enumerate((a,b)):
        check(actual[0]==counts,"independent full census")
        check(actual[1]==(len(origins),i,(len(origins)+31)//32,i*32,min(len(origins),(i+1)*32)),"paging exactly bounded")
        check(actual[2]==origins[i*32:(i+1)*32],"row-major exact match page")
    check((root/'before.sift').read_bytes()==(root/'after.sift').read_bytes(),"read-only exact save")
    out,err=run(root,['load before.sift',query+' 1','save reopened.sift','motif-search -1 0 1 1 0 0 96 58','motif-search 0 0 2 2 0 0 1 1','motif-search 0 0 2 2 0 0 96 58 999999','motif-search 0 0 2 2 0 0 96 58 0 extra','motif-search 0 0 2 2 0 0 96','save invalid.sift'])
    check(reports(out)==[b],"reopened exact page and no stale invalid result")
    check(err.count('motif-search TL TT TR TB')==5,"bad boxes, page and tokens refused")
    check((root/'before.sift').read_bytes()==(root/'reopened.sift').read_bytes()==(root/'invalid.sift').read_bytes(),"load/invalid state unchanged")
    q='motif-search 0 0 1 1 0 0 72 48'
    out,err=run(root,['coating','ald',q,'step','save pending-before.sift',q,'save pending-after.sift','run 3',q])
    check(not err,"ordinary staged coating")
    original,pending,committed=reports(out)
    check(pending[:3]==original[:3] and pending[3] and not original[3],"pending proposals excluded exactly")
    check(committed[0][1]>0 and not committed[3],"actual committed coating removes empty origins")
    check((root/'pending-before.sift').read_bytes()==(root/'pending-after.sift').read_bytes(),"pending state unchanged")
print(f"Native motif console: {checks}/{checks}; actual etch {etch_counts}, coated {counts}, staged committed {committed[0]}")
