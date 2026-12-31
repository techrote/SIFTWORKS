#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Black-box partition and session-isolation checks for fictional grid endpoints.

Only existing toy state transitions and discrete observation windows are used.
No physical process, equipment settings, or fabrication interpretation.
"""
from collections import Counter
from pathlib import Path
import argparse
import re
import subprocess
import tempfile

MATERIAL = ('Empty', 'InP', 'Mask', 'Film', 'SiC', 'GaN', 'AlGaN', 'Si')
MARK = 'VIRTUAL SAVED EXPERIMENT COMPARISON |'
END = 'Saved window selections and active experiment are unchanged.'
HEADER = re.compile(r'(\d+) (\d+) "(.*)"')
PARTS = re.compile(r'Neither changed: (\d+) \| Left only: (\d+) \| Right only: (\d+)\nBoth agree changed: (\d+) \| Both diverge: (\d+)')
checks = 0


def need(condition, description):
    global checks
    checks += 1
    if not condition:
        raise AssertionError(description)


def read_grid(path):
    # Read only the unquoted final native Lab, independently of the app view.
    lines = path.read_text().splitlines()
    starts = [i for i, line in enumerate(lines) if re.fullmatch(r'SIFT_PLASMA [1-5]', line)]
    need(len(starts) == 1, 'unique current native grid')
    pos = starts[0]
    version = int(lines[pos].split()[-1])
    commit_count = int(lines[pos + 1].split()[-1])
    pos += 3

    def section():
        nonlocal pos
        header = HEADER.fullmatch(lines[pos])
        need(header is not None, 'grid header')
        w, h = (int(header[i]) for i in (1, 2))
        pos += 1
        rows = tuple(tuple(map(int, line)) for line in lines[pos:pos+h])
        need(len(rows) == h and all(len(row) == w for row in rows), 'grid dimensions')
        pos += h
        severity = None
        if version >= 2:
            flag = int(lines[pos])
            pos += 1
            if flag:
                severity = tuple(bytes.fromhex(line) for line in lines[pos:pos+h])
                pos += h
                need(len(severity) == h and all(len(row) == w for row in severity),
                     'stored aligned severity shape')
        return (w, h, header[3], rows, severity)

    ref, cur = section(), section()
    need(ref[:2] == cur[:2], 'same geometry within save')
    return commit_count, ref, cur


def oracle(left, right, window):
    _, ref, l = left
    _, ref2, r = right
    need(ref == ref2, 'native immutable reference equality')
    lo, hi = window
    counts = [0]*5
    matrix = Counter()
    severity = 0
    for x in range(lo, hi):
        for y in range(ref[1]):
            a, b, c = l[3][y][x], r[3][y][x], ref[3][y][x]
            cls = (0 if a == b == c else 1 if b == c else 2 if a == c else
                   3 if a == b else 4)
            counts[cls] += 1
            matrix[(MATERIAL[a], MATERIAL[b])] += 1
            if l[4] is not None:
                severity += l[4][y][x] != r[4][y][x]
    return counts, matrix, severity


def response_blocks(text):
    blocks = []
    for tail in text.split(MARK)[1:]:
        need(END in tail, 'complete comparison footer')
        blocks.append(tail.split(END)[0])
    return blocks


def read_response(text, left, right, windows, pending=(False, False)):
    blocks = response_blocks(text)
    need(len(blocks) == len(windows), 'exact number of reported windows')
    decoded = []
    for i, (block, (lo, hi)) in enumerate(zip(blocks, windows), 1):
        for side, item, pend in zip(('Left', 'Right'), (left, right), pending):
            state = 'PENDING (uncommitted)' if pend else 'no pending'
            need(f'{side} committed entries: {item[0]} | surface: {state}' in block,
                 'exact separately retained commit count and pending state')
        cells = (hi-lo)*left[1][1]
        need(f'Region {i}/{len(windows)} columns [{lo},{hi}) | cells {cells}' in block,
             'actual half-open region and count')
        part = PARTS.search(block)
        need(part is not None, 'five-way partition')
        counts = list(map(int, part.groups()))
        matrix = {}
        for source, row in re.findall(r'(?m)^(\w+) ->([^\n]+)$', block):
            for target, n in re.findall(r'(\w+):(\d+)', row):
                need(source in MATERIAL and target in MATERIAL and int(n) > 0 and
                     (source, target) not in matrix, 'valid unique sparse entry')
                matrix[source, target] = int(n)
        expected = oracle(left, right, (lo, hi))
        need(counts == expected[0] and sum(counts) == cells, 'independent exact partition')
        need(matrix == expected[1] and sum(matrix.values()) == cells, 'independent exact matrix')
        severity = expected[2]
        if left[1][4] is None:
            need('Stored severity unavailable in shared reference.' in block,
                 'no inferred severity')
        else:
            need(f'Stored severity differs at {severity} cells (independent of material).' in block,
                 'matching independent severity count')
        decoded.append((counts, Counter(matrix), severity))
    return decoded


def combine(rows):
    counts = [sum(row[0][i] for row in rows) for i in range(5)]
    matrix = sum((row[1] for row in rows), Counter())
    return counts, matrix, sum(row[2] for row in rows)


def qualify(exe, root):
    def run(commands, errors=False):
        p = subprocess.run([str(exe)], input='\n'.join(commands + ['quit'])+'\n',
                           cwd=root, capture_output=True, text=True, timeout=60, check=True)
        need(bool(p.stderr) == errors, 'expected CLI diagnostic state: ' + p.stderr)
        return p.stdout, p.stderr

    def save(name, commands):
        run(commands + [f'save {name}'])
        return read_grid(root/name)

    def compare(a, b, windows):
        return f'compare-saves "{a}" "{b}" ' + ' '.join(f'{lo} {hi}' for lo, hi in windows)

    def same(a, b):
        need((root/a).read_bytes() == (root/b).read_bytes(), f'exact bytes: {a} / {b}')

    # Actual distinct branch histories from one saved common reference. Both
    # endpoints use different stored window selections; compare never uses them.
    seed = save('seed snapshot', ['mesa', 'etch', 'run 2'])
    left = save('left branch', ['load seed snapshot', 'run 3', 'regions 0 3'])
    right = save('right branch', ['load seed snapshot', 'deposit', 'run 4', 'regions 7 10'])
    w = seed[1][0]
    need(left[1] == right[1] == seed[1] and left[2] != right[2], 'actual distinct branch grids')
    need(left[0] == 5 and right[0] == 6, 'unequal committed branch histories')
    copies = {p:(root/p).read_bytes() for p in ('seed snapshot', 'left branch', 'right branch')}
    gapped = [(0, w//4), (w//2, 3*w//4), (w-1,w)]
    gaps = [(gapped[0][1],gapped[1][0]), (gapped[1][1],gapped[2][0])]
    full = [(0,w)]
    command = compare('left branch','right branch',gapped)
    p, _ = run([command, compare('left branch','right branch',gaps),
                compare('left branch','right branch',full)])
    blocks = response_blocks(p)
    sections = [MARK + b + END for b in blocks]
    a = read_response(''.join(sections[:3]), left, right, gapped)
    b = read_response(''.join(sections[3:5]), left, right, gaps)
    c = read_response(sections[5], left, right, full)
    need(combine(a+b) == c[0], 'gapped and complementary parts reconstruct full report')
    need(all(n > 0 for n in c[0][0]), 'actual native branches cover all five change categories')
    need(sum(combine(b)[0][1:]) > 0, 'excluded gaps contain actual changed cells')
    rev,_ = run([compare('right branch','left branch',gapped)])
    rev = read_response(rev, right,left,gapped)
    for forward, backward in zip(a, rev):
        f, fm, fs = forward
        need(backward == ([f[0], f[2], f[1], f[3], f[4]],
                          Counter({(y,x):v for (x,y),v in fm.items()}),fs),
             'swap transposes matrix and left/right partition')
    sameout,_ = run([compare('left branch','left branch',[(0,w//2),(w//2,w)])])
    identity = combine(read_response(sameout,left,left,[(0,w//2),(w//2,w)]))
    need(identity[0][1] == identity[0][2] == identity[0][4] == 0 and
         all(x == y for x,y in identity[1]), 'identical endpoint stays diagonal')

    # Active session may hold an uncommitted proposal on a different reference.
    # Compare the actual pending state with an independent pending continuation.
    pending = save('pending active', ['coating','ald','step','step','regions 0 3 9 12'])
    copies['pending active'] = (root/'pending active').read_bytes()
    shown,_ = run(['load pending active',command,'save after view','step','step','save viewed commit'])
    read_response(shown,left,right,gapped)
    same('pending active','after view')
    run(['load pending active','step','step','save control commit'])
    same('viewed commit','control commit')
    committed = read_grid(root/'control commit')
    copies['control commit'] = (root/'control commit').read_bytes()
    pending_show,_ = run([compare('pending active','control commit',[(0,pending[1][0])])])
    read_response(pending_show,pending,committed,[(0,pending[1][0])],(True,False))
    need(pending[0] == 0 and committed[0] == 1 and pending[2] != committed[2],
         'pending proposal does not become a committed grid until actual step')

    # Independently saved edited-reference control, same dimensions.
    mismatch = save('changed mask', ['mesa','mask 0'])
    need(mismatch[1][:2] == left[1][:2] and mismatch[1] != left[1],
         'reference difference without shape change')
    (root/'truncated save').write_bytes((root/'left branch').read_bytes()[:80])
    bad = [
        (compare('left branch','changed mask',full),'saved references differ'),
        (compare('left branch','truncated save',full),None),
        (compare('left branch','missing file',full),'Cannot open'),
        (compare('left branch','right branch',[(w//2,w),(0,w//4)]),'nonoverlapping'),
        (compare('left branch','right branch',[(0,0)]),'nonoverlapping'),
        (compare('left branch','right branch',[(-1,3)]),'nonoverlapping'),
        (compare('left branch','right branch',[(0,1),(2,3),(4,5),(6,7)]),'compare-saves'),
    ]
    for i,(cmd,diagnostic) in enumerate(bad):
        out,err = run(['load pending active',cmd,f'save refused-{i}'],errors=True)
        need(MARK not in out and (diagnostic is None or diagnostic in err),
             'refusal with no comparison output')
        same('pending active',f'refused-{i}')
    need(all((root/p).read_bytes() == raw for p,raw in copies.items()),
         'all input endpoint saves never written')
    print('Virtual endpoint partition QA PASS',checks,'checks; actual branch counts',c[0][0],
          'sparse transitions',len(c[0][1]),'gapped area',sum(combine(a)[0]))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('console',type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='virtual-endpoint-partition-') as folder:
        qualify(args.console.resolve(),Path(folder))
