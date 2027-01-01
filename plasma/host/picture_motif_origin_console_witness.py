# SPDX-License-Identifier: GPL-3.0-only
"""Exercise actual console origin drilldown and refusal without mutating saves."""
import pathlib,re,subprocess,sys,tempfile
exe=pathlib.Path(sys.argv[1]).resolve()
checks=0
def check(value,label):
    global checks
    checks+=1
    if not value: raise AssertionError(label)
with tempfile.TemporaryDirectory() as d:
    root=pathlib.Path(d)
    q='motif-origin 0 0 2 2 0 0 96 58 '
    cmds=['run 3','checkpoint','deposit','run 6','reference','section','save before.sift',
          'motif-search 0 0 2 2 0 0 96 58 0']
    def run(cmd):
        p=subprocess.run([str(exe)],input='\n'.join(cmd+['quit','']),text=True,capture_output=True,cwd=root,timeout=60)
        check(p.returncode==0,'actual console')
        return p.stdout,p.stderr
    census,err=run(cmds)
    check(not err,'actual setup')
    rows=[r.removeprefix('> ') for r in census.splitlines()]
    grids=[r for r in rows if len(r)==96 and re.fullmatch(r'[.#MFSgAS]+',r)]
    check(len(grids)==116,'reference and committed dumps')
    ref,live=grids[:58],grids[58:]
    origins=[]
    for y in range(57):
        for x in range(95):
            a=all(ref[j][x:x+2]=='..' for j in (y,y+1))
            b=all(live[j][x:x+2]=='..' for j in (y,y+1))
            if a or b: origins.append((x,y,('neither','lost','gained','both')[int(a)+2*int(b)]))
    chosen=next((o for o in origins if o[2]=='lost'))
    x,y,status=chosen
    bad=next((i,j) for j in range(57) for i in range(95) if not any(o[:2]==(i,j) for o in origins))
    out,err=run(['load before.sift',q+f'{x} {y} 1',q+f'{x} {y} 2',q+f'{bad[0]} {bad[1]} 0',
                 q+f'{x} {y} 0 junk','save after.sift'])
    check(f'Motif origin {x} {y} {status} | tile-column offset 1' in out,'actual lost motif selection')
    check(f'Column {x+1} | rows [{y},{y+2})' in out,'bounded absolute trace')
    expected=sum(ref[j][x+1]!=live[j][x+1] for j in (y,y+1))
    check(f'Changed reference -> live: {expected}' in out,'literal picture difference')
    check('FROZEN AFTER ETCH' in out and 'Reference -> frozen:' in out,'frozen trace present')
    check(out.count('Motif origin ')==1 and err.count('motif-origin TL TT TR TB')==3,'invalid origin, offset, suffix refuse')
    check((root/'before.sift').read_bytes()==(root/'after.sift').read_bytes(),'exact save state unchanged')
    q='motif-origin 0 0 1 1 0 0 72 48 0 0 0'
    out,err=run(['coating','ald','step','save pending-before.sift',q,'save pending-after.sift'])
    check(not err and 'pending excluded: yes' in out,'actual pending excluded')
    check((root/'pending-before.sift').read_bytes()==(root/'pending-after.sift').read_bytes(),'pending unchanged')
print(f'Native motif origin drilldown: {checks}/{checks}')
