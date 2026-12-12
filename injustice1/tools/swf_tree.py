# SPDX-License-Identifier: GPL-3.0-only
"""swf_tree.py MOVIE.swf : named instance tree, frame labels and default texts."""
import sys, struct, re
def tags(d, o, end):
    while o < end:
        h, = struct.unpack_from('<H', d, o); o += 2; t, l = h >> 6, h & 63
        if l == 63: l, = struct.unpack_from('<I', d, o); o += 4
        yield t, o, l; o += l
        if t == 0: return
def cstr(d, o):
    e = d.index(b'\0', o); return d[o:e].decode('utf8', 'replace'), e + 1
def place(d, o, t):
    f = d[o]; o += 1; f3 = 0
    if t == 70: f3 = d[o]; o += 1
    depth, = struct.unpack_from('<H', d, o); o += 2
    if f3 & 8 or (f3 & 16 and f & 2): _, o = cstr(d, o)
    cid = None
    if f & 2: cid, = struct.unpack_from('<H', d, o); o += 2
    bits = lambda: None
    if f & 4:
        b = int.from_bytes(d[o:o + 40], 'big'); p = 320
        def u(n):
            nonlocal p; p -= n; return (b >> p) & ((1 << n) - 1)
        for _ in range(2):
            if u(1): n = u(5); u(n); u(n)
        n = u(5); u(n); u(n); o += (320 - p + 7) // 8
    if f & 8:
        b = int.from_bytes(d[o:o + 40], 'big'); p = 320
        a = (b >> 319) & 1; m = (b >> 318) & 1; n = (b >> 314) & 15
        o += (6 + n * 4 * (a + m) + 7) // 8
    if f & 16: o += 2
    name = None
    if f & 32: name, o = cstr(d, o)
    return cid, name, depth
def load(path):
    d = open(path, 'rb').read(); nb = d[8] >> 3; o = 8 + (5 + nb * 4 + 7) // 8 + 4
    spr, txt = {}, {}
    def scan(o, end):
        kids, labels, fr = [], [], 1
        for t, p, l in tags(d, o, end):
            if t == 39: spr[struct.unpack_from('<H', d, p)[0]] = scan(p + 4, p + l)
            elif t == 37:
                cid, = struct.unpack_from('<H', d, p); txt[cid] = 1
            elif t in (26, 70):
                try: c, n, dep = place(d, p, t)
                except Exception: continue
                if n and (n, c) not in kids: kids.append((n, c))
            elif t == 43: labels.append(f'{cstr(d, p)[0]}@{fr}')
            elif t == 1: fr += 1
        return kids, labels, fr - 1
    return scan(o, len(d)), spr, txt
def show(path, maxd=9):
    root, spr, txt = load(path)
    def rec(n, depth, seen):
        kids, labels, fr = n
        for name, c in kids:
            k = spr.get(c); tag = ' [TEXT]' if c in txt else ''
            lab = f" frames={k[2]} labels={','.join(k[1])}" if k and k[1] else ''
            print('  ' * depth + name + tag + lab)
            if k and depth < maxd and c not in seen: rec(k, depth + 1, seen | {c})
    print('ROOT labels', root[1]); rec(root, 1, frozenset())
if __name__ == '__main__': show(sys.argv[1])
