#!/usr/bin/env python3
"""Prints the netlist of Quartus schematics (.bdf): each part with the net on each of its pins.

    python bdfnet.py 65C816_MEM_MAP/65C816_MEM_MAP.bdf 65C816_VIDEO/*.bdf

Programming.md was worked out from what this prints.  A 21mux passes A when S is 1 and B when it is 0.
"""
import re, sys
from collections import defaultdict

def parse(text):
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'(?m)^//.*$', '', text)
    tokens = re.findall(r'"(?:[^"\\]|\\.)*"|[()]|[^\s()"]+', text)
    stack = [[]]
    for t in tokens:
        if t == '(':
            stack.append([])
        elif t == ')':
            n = stack.pop(); stack[-1].append(n)
        else:
            stack[-1].append(t)
    return stack[0]

def kids(n, k): return [c for c in n if isinstance(c, list) and c and c[0] == k]
def flag(n, k): return any(isinstance(c, list) and c and c[0] == k for c in n)
def q(s): return s.strip('"')

def main(path):
    top = parse(open(path, encoding='latin-1').read())
    ports, segs, names, juncs, notes = [], [], [], [], []
    trans = []
    for n in top:
        if not isinstance(n, list) or not n: continue
        k = n[0]
        if k == 'pin':
            r = list(map(int, kids(n, 'rect')[0][1:5]))
            t = [q(x[1]) for x in kids(n, 'text')]
            p = list(map(int, kids(n, 'pt')[0][1:3]))
            d = 'in' if flag(n, 'input') else 'out' if flag(n, 'output') else 'bidir'
            for tr in ('flipx', 'flipy', 'rotate90', 'rotate180', 'rotate270'):
                if flag(n, tr): trans.append((t[1], tr))
            ports.append(((r[0] + p[0], r[1] + p[1]), 'PIN', t[1], d))
        elif k == 'symbol':
            r = list(map(int, kids(n, 'rect')[0][1:5]))
            t = [q(x[1]) for x in kids(n, 'text')]
            for tr in ('flipx', 'flipy', 'rotate90', 'rotate180', 'rotate270'):
                if flag(n, tr): trans.append((t[1], tr))
            for po in kids(n, 'port'):
                p = list(map(int, kids(po, 'pt')[0][1:3]))
                d = 'in' if flag(po, 'input') else 'out' if flag(po, 'output') else 'bidir'
                nm = q(kids(po, 'text')[0][1])
                ports.append(((r[0] + p[0], r[1] + p[1]), t[0] + ':' + t[1], nm, d))
        elif k == 'connector':
            ps = [tuple(map(int, p[1:3])) for p in kids(n, 'pt')]
            segs.append(tuple(ps))
            for x in kids(n, 'text'): names.append((ps[0], q(x[1])))
        elif k == 'junction':
            juncs.append(tuple(map(int, kids(n, 'pt')[0][1:3])))
        elif k == 'text':
            notes.append((tuple(map(int, kids(n, 'rect')[0][1:5])), q(n[1])))
    parent = {}
    def find(a):
        parent.setdefault(a, a)
        while parent[a] != a:
            parent[a] = parent[parent[a]]; a = parent[a]
        return a
    def union(a, b): parent[find(a)] = find(b)
    for a, b in segs: union(a, b)
    def on(p, s):
        (x1, y1), (x2, y2) = s
        return min(x1, x2) <= p[0] <= max(x1, x2) and min(y1, y2) <= p[1] <= max(y1, y2) \
            and (x2 - x1) * (p[1] - y1) == (y2 - y1) * (p[0] - x1)
    for j in juncs:
        for s in segs:
            if on(j, s): union(j, s[0])
    # A wire named like another wire, or like a pin, is the same net.
    byname = {}
    def named(p, nm):
        if nm in byname: union(p, byname[nm])
        else: byname[nm] = p
    for p, nm in names: named(p, nm)
    for p, o, nm, d in ports:
        find(p)
        if o == 'PIN': named(p, nm)
    nets = defaultdict(list)
    for p, o, nm, d in ports: nets[find(p)].append((o, nm, d))
    label = {}
    for nm, p in byname.items(): label[find(p)] = nm
    for root, l in nets.items():
        if root in label: continue
        src = [f"{o.split(':')[1]}.{nm}" for o, nm, d in l if d == 'out']
        if any(o.split(':')[0] in ('VCC', 'GND') for o, nm, d in l if o != 'PIN'):
            label[root] = next(o.split(':')[0] for o, nm, d in l if o.split(':')[0] in ('VCC', 'GND'))
        else: label[root] = src[0] if src else ('(open)' if len(l) == 1 else '(undriven)')
    print('#', path, 'ports', len(ports), 'transforms', trans)
    print('# notes', notes)
    sym = defaultdict(list)
    for p, o, nm, d in ports: sym[o].append((nm, d, label[find(p)], len(nets[find(p)])))
    for o, l in sorted(sym.items()):
        if o == 'PIN':
            for nm, d, net, c in l:
                drv = [f"{a}.{b}" for a, b, e in nets[find(next(p for p, oo, n2, dd in ports if oo == 'PIN' and n2 == nm))] if a != 'PIN' and e != 'in']
                print(f"PIN {d:5} {nm:22} {'driven by ' + ', '.join(drv) if drv else ''}")
        elif o.split(':')[0] in ('VCC', 'GND'): continue
        else:
            i = ', '.join(f"{a}={n}" for a, d, n, c in l if d == 'in')
            u = ', '.join(f"{a}->{n}" for a, d, n, c in l if d != 'in' and c > 1)
            print(f"{o:22} IN[{i}] OUT[{u}]")

for f in sys.argv[1:]: main(f); print()
