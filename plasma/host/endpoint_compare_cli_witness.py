#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""App-shell acceptance from independently saved fictional grid endpoints."""
import collections
import pathlib
import re
import subprocess
import sys
import tempfile

LABELS = ('Empty', 'InP', 'Mask', 'Film', 'SiC', 'GaN', 'AlGaN', 'Si')
checks = 0


def require(condition, message):
    global checks
    checks += 1
    if not condition:
        raise AssertionError(message)


def decode(path):
    lines = path.read_text().splitlines()
    start = next(i for i, line in enumerate(lines) if re.fullmatch(r'SIFT_PLASMA [1-5]', line))
    version = int(lines[start].split()[1])
    pos = start + 3

    def section():
        nonlocal pos
        w, h = map(int, lines[pos].split()[:2])
        pos += 1
        grid = [list(map(int, row)) for row in lines[pos:pos+h]]
        pos += h
        require(all(len(row) == w for row in grid), 'fixture dimensions')
        damage = None
        if version >= 2:
            flag = int(lines[pos]); pos += 1
            if flag:
                damage = [bytes.fromhex(row) for row in lines[pos:pos+h]]
                pos += h
        return w, h, grid, damage

    return section(), section()


def display_oracle(left, right, windows, text):
    ref, a = decode(left); ref2, b = decode(right)
    require(ref == ref2, 'reference matched')
    blocks = text.split('VIRTUAL SAVED EXPERIMENT COMPARISON |')[1:]
    require(len(blocks) == len(windows), 'explicit region count')
    for i, ((lo, hi), block) in enumerate(zip(windows, blocks), 1):
        w, h, before, _ = ref
        counts = collections.Counter(); transitions = collections.Counter(); severity = 0
        for y in range(h):
            for x in range(lo, hi):
                l, r, original = a[2][y][x], b[2][y][x], before[y][x]
                transitions[LABELS[l], LABELS[r]] += 1
                counts['neither' if l == original and r == original else 'left' if r == original else
                       'right' if l == original else 'agree' if l == r else 'diverge'] += 1
                if a[3] is not None:
                    severity += a[3][y][x] != b[3][y][x]
        require(f'Region {i}/{len(windows)} columns [{lo},{hi}) | cells {(hi-lo)*h}' in block, 'window area')
        require(f"Neither changed: {counts['neither']} | Left only: {counts['left']} | Right only: {counts['right']}" in block, 'single sides')
        require(f"Both agree changed: {counts['agree']} | Both diverge: {counts['diverge']}" in block, 'joint outcomes')
        require((f'Stored severity differs at {severity} cells' if a[3] is not None else 'Stored severity unavailable') in block, 'severity availability/count')
        parsed = {}
        for source, row in re.findall(r'(?m)^(\w+) ->(.+)$', block):
            for target, n in re.findall(r'(\w+):(\d+)', row):
                require((source, target) not in parsed, 'matrix no duplicate')
                parsed[source, target] = int(n)
        require(parsed == dict(transitions), 'exact sparse transition matrix')
    return blocks


def main():
    exe = pathlib.Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix='virtual endpoints ') as d:
        cwd = pathlib.Path(d)
        def run(commands):
            p = subprocess.run([str(exe)], input='\n'.join(commands + ['quit'])+'\n', cwd=cwd,
                               text=True, capture_output=True, check=True)
            return p.stdout, p.stderr
        def save(name, commands):
            _, err = run(commands + [f'save {name}']); require(not err, 'save: '+err)
            return cwd / name
        left = save('left endpoint.siftplasma', ['sic','ppde','run 5','regions 0 4'])
        right = save('right endpoint.siftplasma', ['sic','ordinary','run 3','regions 7 14'])
        original = {p:p.read_bytes() for p in (left,right)}
        ref, _ = decode(left); width = ref[0]
        windows = [(0,width//3),(width//2,width)]
        args = ' '.join(str(v) for pair in windows for v in pair)
        cmd = f'compare-saves "{left.name}" "{right.name}" {args}'
        out,err = run(['coating','ald','step','regions 0 3','save active-before',cmd,'save active-after'])
        require(not err,'valid compare: '+err)
        require((cwd/'active-before').read_bytes()==(cwd/'active-after').read_bytes(),'active pending state unchanged')
        display_oracle(left,right,windows,out)
        reverse,err=run([f'compare-saves "{right.name}" "{left.name}" {args}']);require(not err,'reverse compare')
        display_oracle(right,left,windows,reverse)
        require(all(p.read_bytes()==v for p,v in original.items()),'input files untouched')
        p = save('pending.siftplasma',['coating','ald','step'])
        q = save('committed.siftplasma',['coating','ald','run 4'])
        ref,_=decode(p)
        out,err=run([f'compare-saves {p.name} {q.name} 0 {ref[0]}']);require(not err,'pending compare')
        require('Left committed entries: 0 | surface: PENDING (uncommitted)' in out,'pending badge')
        require('Right committed entries: 1 | surface: no pending' in out,'committed badge')
        display_oracle(p,q,[(0,ref[0])],out)
        foreign=save('foreign.siftplasma',['sic-clean'])
        bad=[f'compare-saves "{left.name}" {foreign.name} 0 4', f'compare-saves "{left.name}" "{right.name}" 0 {width+1}',
             f'compare-saves "{left.name}" "{right.name}" 0 4 3 6',f'compare-saves "{left.name}" "{right.name}"',
             f'compare-saves "{left.name}" absent 0 4',f'compare-saves "{left.name}" "{right.name}" 0 4 garbage']
        for line in bad:
            out,err=run(['save before-bad',line,'save after-bad'])
            require(bool(err) and 'VIRTUAL SAVED EXPERIMENT COMPARISON |' not in out,'refusal: '+line)
            require((cwd/'before-bad').read_bytes()==(cwd/'after-bad').read_bytes(),'refusal unchanged')
    print(f'Virtual saved endpoint CLI presentation PASS {checks} checks')


if __name__ == '__main__':
    main()
