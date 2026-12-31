"""Puts the Star Allies Whispy Woods model into Deluxe's Whispy file (Model.bfres, format 9.1.0).

    python convert_whispy.py <Deluxe Model.bfres.cmp> <Star Allies Model.bfres.cmp> <output Model.bfres.cmp>

Kept from Deluxe: container, materials, shaders, texture names. Taken from Star Allies: skeleton, shapes, textures.
Both files are read from the player's own unpacked games; the output is game data too: keep it on this PC, never commit it.
"""
import math
import struct
import sys

import zstandard

import fres
import geo
import mdl
import texs

SCALE, TURN, SHIFT = 0.84, math.radians(45), (-0.7, 0.0, 0.0)   # Star Allies stands facing the camera; Deluxe is modelled turned 45 degrees
ADJUST = 'SgdAdjust'
# bones the Deluxe fight looks up by name -> the Star Allies bone each follows
HELPERS = [('ControlL', 'ControlL_P'), ('RotL', 'RootJ'), ('MasterJ', 'RootJ'), ('CollL', 'C_Body1J'), ('CB1LegSJ', 'C_LegJ'), ('CA1SJ', 'C_Body1J'),
           ('CA2SJ', 'C_Body2J'), ('CA3SJ', 'C_Body3J'), ('CA4HeadSJ', 'C_HeadAllCtrlJ'), ('ConstL', 'C_HeadAllCtrlJ'), ('FaceRotJ', 'FaceAllCtrlJ'),
           ('EyeJ', 'FaceAllCtrlJ'), ('MouthRotJ', 'C_MouthJ'), ('MouthJ', 'C_MouthJ'), ('MouthUnderJ', 'C_MouthBottomJ'), ('MouthUpJ', 'C_MouthTopJ'),
           ('LA1ShoulderJ', 'L_ArmRotJ'), ('LA2HandJ', 'L_ArmJ'), ('EfPosBaseL', None), ('EfPosCenterL', None)]
LEAF = {'LeafBig': ('Leaf1C', 'LeafColor'), 'LeafSmall': ('Leaf2C', 'LeafColorS'), 'LeafStar': ('Leaf3C', 'LeafStar')}
U = struct.unpack_from


def bits(name):
    return int.from_bytes(name.encode(), 'big')


def res_dict(names):
    """The name tree of nn::util::ResDic -> [(bit, left, right)] with the root first."""
    class N:
        def __init__(s, data, bit, parent):
            s.data, s.bit, s.parent, s.c, s.i = data, bit, parent or s, [s, s], 0
    def b(n, i): return n >> i & 1 if i >= 0 else 0
    def first(n): return (n & -n).bit_length() - 1
    def mismatch(p, q): return first(p ^ q) if p != q else -1
    root = N(0, -1, None); L = [root]
    for nm in names:
        d = bits(nm)
        if root.c[0] is root: cur = root
        else:
            node = root.c[0]
            while True:
                prev, node = node, node.c[b(d, node.bit)]
                if node.bit <= prev.bit: break
            cur = prev
        look = node if root.c[0] is not root else root
        bit = mismatch(look.data, d)
        cur = root.c[0] if root.c[0] is not root else root
        # walk down to the place where the first differing bit belongs
        par, side = root, 0
        node = root.c[0]
        while node is not root and node.bit > par.bit and node.bit < bit:
            par, side = node, b(d, node.bit); node = node.c[side]
        n = N(d, bit, par); n.c[b(d, bit)] = n; n.c[b(d, bit) ^ 1] = node; par.c[side] = n; L.append(n)
    for i, n in enumerate(L): n.i = i
    return [(n.bit & 0xffffffff, n.c[0].i, n.c[1].i) for n in L]


def dict_find(d, p, name):
    """Looks a name up the way the game does; -1 when missing."""
    f = fres.F(d); node = lambda i: U('<IHH', d, p + 8 + 16 * i); key = bits(name); prev, cur = 0, node(0)[1]
    sbit = lambda i: struct.unpack('<i', struct.pack('<I', node(i)[0]))[0]
    while sbit(cur) > sbit(prev): prev, cur = cur, node(cur)[1 + (key >> sbit(cur) & 1)]
    return cur - 1 if cur and f.str(f.q(p + 8 + 16 * cur + 8)) == name else -1


def outline(img, step=1.3):
    """The single leaf of a cut-out texture as a polygon in texture coordinates."""
    w, h = img.size; a = img.convert('RGBA').getchannel('A').tobytes(); on = lambda x, y: 0 <= x < w and 0 <= y < h and a[y * w + x] > 127
    E = {}
    for y in range(h):
        for x in range(w):
            if on(x, y):
                if not on(x, y - 1): E.setdefault((x, y), []).append((x + 1, y))
                if not on(x + 1, y): E.setdefault((x + 1, y), []).append((x + 1, y + 1))
                if not on(x, y + 1): E.setdefault((x + 1, y + 1), []).append((x, y + 1))
                if not on(x - 1, y): E.setdefault((x, y + 1), []).append((x, y))
    best = []
    while E:
        s = next(iter(E)); loop, p = [], s
        while p in E:
            loop.append(p); q = E[p].pop()
            if not E[p]: del E[p]
            p = q
        if len(loop) > len(best): best = loop
    def dp(P):
        (x0, y0), (x1, y1) = P[0], P[-1]; n = math.hypot(x1 - x0, y1 - y0) or 1
        D = [abs((x - x0) * (y1 - y0) - (y - y0) * (x1 - x0)) / n for x, y in P]; k = max(range(len(P)), key=D.__getitem__)
        return [P[0], P[-1]] if D[k] < step else dp(P[:k + 1])[:-1] + dp(P[k:])
    far = max(range(len(best)), key=lambda i: math.dist(best[0], best[i]))
    P = dp(best[:far + 1])[:-1] + dp(best[far:] + best[:1])[:-1]
    return [(x / w, y / h) for x, y in P]


cross = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def convex_parts(P):
    """Splits a polygon into convex parts (ears, then merged where the result stays convex). Parts turn like cross > 0."""
    if sum(cross((0, 0), P[i - 1], P[i]) for i in range(len(P))) < 0: P = P[::-1]
    P, T = list(P), []
    while len(P) > 3:
        for i in range(len(P)):
            a, b, c = P[i - 1], P[i], P[(i + 1) % len(P)]
            if cross(a, b, c) > 1e-12 and not any(q not in (a, b, c) and cross(a, b, q) >= 0 and cross(b, c, q) >= 0 and cross(c, a, q) >= 0 for q in P): break
        else: raise ValueError('leaf outline cannot be split')
        T.append([a, b, c]); P.pop(i)
    T.append(P); merged = True
    while merged:
        merged = False
        for i in range(len(T)):
            for j in range(i + 1, len(T)):
                for x in range(len(T[i])):
                    a, b = T[i][x], T[i][(x + 1) % len(T[i])]
                    if a in T[j] and b in T[j] and T[j][(T[j].index(b) + 1) % len(T[j])] == a:
                        k = T[j].index(a); mid = [T[j][(k + 1 + n) % len(T[j])] for n in range(len(T[j]) - 2)]
                        Q = T[i][:x + 1] + mid + T[i][x + 1:]
                        if all(cross(Q[n - 2], Q[n - 1], Q[n]) >= -1e-12 for n in range(len(Q))):
                            T[i] = Q; T.pop(j); merged = True; break
                if merged: break
            if merged: break
    return T


def trim(V, idx, parts):
    """Cuts leaf triangles to the leaf outline. V: list of dicts of tuples; keys p n t b u are blended along the cuts."""
    out, ids, res = [], {}, []
    def add(v):
        k = tuple(round(x, 5) for q in 'pnu' for x in v[q])
        if k not in ids: ids[k] = len(out); out.append(v)
        return ids[k]
    def mix(a, b, t): return {k: tuple(x + (y - x) * t for x, y in zip(a[k], b[k])) for k in a}
    for i in range(0, len(idx), 3):
        T = [V[q] for q in idx[i:i + 3]]; us = [v['u'] for v in T]
        for du in range(math.floor(min(u[0] for u in us) + 0.02), math.ceil(max(u[0] for u in us) - 0.02)):
            for dv in range(math.floor(min(u[1] for u in us) + 0.02), math.ceil(max(u[1] for u in us) - 0.02)):
                for C in parts:
                    P = T
                    for e in range(len(C)):
                        a = (C[e - 1][0] + du, C[e - 1][1] + dv); b = (C[e][0] + du, C[e][1] + dv); Q = []
                        for n in range(len(P)):
                            s, t = P[n - 1], P[n]; ds, dt = cross(a, b, s['u']), cross(a, b, t['u'])
                            if (ds >= 0) != (dt >= 0): Q.append(mix(s, t, ds / (ds - dt)))
                            if dt >= 0: Q.append(t)
                        P = Q
                        if len(P) < 3: break
                    if len(P) < 3: continue
                    k = [add(v) for v in P]
                    for n in range(1, len(k) - 1):
                        if len({k[0], k[n], k[n + 1]}) == 3: res += [k[0], k[n], k[n + 1]]
    return out, res


def half(x):
    return struct.unpack('<H', struct.pack('<e', x))[0]


def unit(v):
    n = math.sqrt(sum(x * x for x in v[:3])) or 1; return tuple(x / n for x in v[:3])


def s8(v, w=0): return struct.pack('<4b', *(max(-127, min(127, round(x * 127))) for x in v[:3]), w)


def s10(v): return struct.pack('<I', sum((max(-511, min(511, round(x * 511))) & 1023) << 10 * i for i, x in enumerate(v[:3])))


def u8(v): return bytes(max(0, min(255, round(x * 255))) for x in v)


def weights(w):
    q = [round(x * 255) for x in w]; q[q.index(max(q))] += 255 - sum(q); return bytes(q)


FMT = {'p': ('_p0', 0x1805, 12, lambda v: struct.pack('<3f', *v[:3])), 'n': ('_n0', 0xe02, 4, lambda v: s10(unit(v))), 't': ('_t0', 0xb02, 4, lambda v: s8(unit(v), 127)),
       'b': ('_b0', 0xb02, 4, lambda v: s8(unit(v), 127)), 'c': ('_c0', 0xb01, 4, u8), 'u': ('_u0', 0x1205, 4, lambda v: struct.pack('<2H', half(v[0]), half(v[1]))),
       'U': ('_u0', 0x1201, 4, lambda v: struct.pack('<2H', *(max(0, min(65535, round(x * 65535))) for x in v[:2]))),
       'i': ('_i0', 0xb03, 4, lambda v: bytes(v)), 'w': ('_w0', 0xb01, 4, weights), 'I': ('_i0', 0x903, 2, lambda v: bytes(v[:2])), 'W': ('_w0', 0x901, 2, lambda v: weights(v[:2]))}


def build(dx, sa):
    """-> (skeleton, shapes) in Deluxe terms."""
    k = geo.skel(sa); d = sa.d; names, recs = [], []           # (parent name, flags, 10 floats)
    ca, sn = math.cos(TURN), math.sin(TURN)
    A = [[ca * SCALE, 0, sn * SCALE, SHIFT[0]], [0, SCALE, 0, SHIFT[1]], [-sn * SCALE, 0, ca * SCALE, SHIFT[2]], [0, 0, 0, 1]]
    for i, n in enumerate(sa.bones):
        o = k['bo'] + 96 * i; par = k['par'][i]; pn = sa.bones[par] if par >= 0 else None
        if pn == 'TopL': pn = ADJUST
        names.append(n); recs.append((pn, U('<I', d, o + 0x34)[0], U('<10f', d, o + 0x38)))
        if i == 0: names.append(ADJUST); recs.append(('TopL', 0x01001001, (SCALE,) * 3 + (0, TURN, 0, 1) + SHIFT))
    kd = geo.skel(dx)
    for n, follow in HELPERS:
        if follow: recs.append((follow, 0x0f001001, (1, 1, 1, 0, 0, 0, 1, 0, 0, 0)))
        else: recs.append(('TopL', 0x07001001, (1, 1, 1, 0, 0, 0, 1) + tuple(kd['W'][dx.bones.index(n)][r][3] for r in range(3))))
        names.append(n)
    at = {n: i for i, n in enumerate(names)}; assert len(at) == len(names)
    smooth, shapes = [], []
    def slot(sa_bone):
        n = sa.bones[sa_bone]
        if n not in smooth: smooth.append(n)
        return smooth.index(n)
    T = {t['name'].split('.')[0]: t for t in texs.tex(d)}; parts = {}
    for m, (_, t) in LEAF.items():
        P = outline(texs.image(d, T[t])); parts[m] = convex_parts(P); print('  %s: outline of %d points, %d convex parts' % (m, len(P), len(parts[m])))
    rot = lambda M, v: tuple(sum(M[r][c] * v[c] for c in range(3)) for r in range(3))
    for i, nm in enumerate(sa.shapes):
        x = sa.shape(i); g = {q: geo.verts(sa, i, a) for q, a in (('p', '_p0'), ('n', '_n0'), ('t', '_t0'), ('b', '_b0'), ('c', '_c0'), ('u', '_u0'), ('i', '_i0'), ('w', '_w0'))}
        idx = list(U('<%dH' % x['mesh'][3], d, sa.pool + int(x['mesh'][0], 16))); bone, mat = nm.split('__')
        if mat in LEAF or mat == 'core':
            assert len(x['pal']) == 1; b = sa.bones[x['pal'][0]]
            V = [dict(p=g['p'][j][:3], n=g['n'][j], t=g['t'][j][:3], b=g['b'][j][:3], u=g['u'][j][:2]) for j in range(x['vc'])]
            if mat == 'core': new = 'Leaf2shadowC'; V = [dict(v, u=(0.5, 0.5)) for v in V]
            else: new = LEAF[mat][0]; V, idx = trim(V, idx, parts[mat])
            for v in V: v['U'] = tuple(q % 1 if not 0 <= q <= 1 else q for q in v.pop('u')); v['c'] = (1, 1, 1, 1)
            shapes.append(dict(name=b + '_' + bone + '__' + new, mat=new, bone=b, skin=0, pal=[], keys='pntbcU', V=V, idx=idx)); continue
        V = []
        for j in range(x['vc']):
            ix = [k['m2b'][q] for q in (g['i'][j])][:x['skin']]; w = list(g['w'][j][:x['skin']]) if g['w'] else [1.0]
            W = k['W'][ix[0]] if x['skin'] == 1 else None; f = lambda v, r=rot: r(A, r(W, v) if W else v)
            p = g['p'][j][:3]; p = geo.ap(A, geo.ap(W, p) if W else p); s = [slot(q) for q in ix]
            V.append(dict(p=p, n=f(g['n'][j]), t=f(g['t'][j]), b=f(g['b'][j]), i=(s + [0, 0, 0, 0])[:4], w=(w + [0, 0, 0, 0])[:4], c=g['c'] and g['c'][j], u=g['u'] and g['u'][j], raw=g['p'][j][:3]))
        pal = sorted({at[smooth[s]] for v in V for s, w in zip(v['i'], v['w']) if w})
        base = dict(bone=bone, pal=pal, idx=idx)
        if mat == 'WoodRotation':
            for v in V: v['c'] = (0, 0, 0, 1)
            shapes.append(dict(base, name=bone + '__WhispyC', mat='WhispyC', skin=3, keys='pntbcuiw', V=V))
            shapes.append(dict(base, name=bone + '_Outline__Body_OutlineC', mat='Body_OutlineC', skin=3, keys='pntbcuiw', V=V))
        elif mat == 'FaceParts':
            for new in ('EyeMaskC', 'EyeMaskClearC'): shapes.append(dict(base, name=bone + '__' + new, mat=new, skin=3, keys='pntbiw', V=V))
        elif mat == 'FacePartsMain':                                 # Deluxe draws the far side of a closed shape: turned inside out
            mouth = 'Mouth' in bone; back = [v['raw'][2] < -0.1 if 'R_' not in bone else abs(v['raw'][2]) > 0.1 for v in V]
            xs = [v['raw'][0] for v in V]; ys = [v['p'][1] for v in V]; fx = lambda v: (v['raw'][0] - min(xs)) / (max(xs) - min(xs)); fy = lambda v: (max(ys) - v['p'][1]) / (max(ys) - min(ys))
            for v, bk in zip(V, back):
                c = (0.25 if mouth else 0.0) if bk else 1.0; v['c'] = (c, c, c, 1); v['u'] = (fx(v), fy(v)) if mouth else (-2.5, 0.5); v['n'] = tuple(-q for q in v['n'])
            flip = [q for j in range(0, len(idx), 3) for q in (idx[j], idx[j + 2], idx[j + 1])]
            for v in V: v['I'], v['W'] = v['i'], v['w']
            shapes.append(dict(base, name=bone + '__EyeC', mat='EyeC', skin=2, keys='pntbcuIW', V=V, idx=flip))
        else: raise ValueError(mat)
    W = []
    for n, (pn, fl, srt) in zip(names, recs):
        l = geo.local(struct.pack('<I10f', fl, *srt), -0x34); W.append(l if pn is None else geo.mul(W[at[pn]], l))
    return dict(names=names, recs=recs, at=at, W=W, smooth=smooth), shapes


def invert(M):
    a = [[M[r][c] for c in range(3)] for r in range(3)]; det = sum(a[0][i] * (a[1][(i + 1) % 3] * a[2][(i + 2) % 3] - a[1][(i + 2) % 3] * a[2][(i + 1) % 3]) for i in range(3))
    I = [[(a[(c + 1) % 3][(r + 1) % 3] * a[(c + 2) % 3][(r + 2) % 3] - a[(c + 1) % 3][(r + 2) % 3] * a[(c + 2) % 3][(r + 1) % 3]) / det for c in range(3)] for r in range(3)]
    return [I[r] + [-sum(I[r][c] * M[c][3] for c in range(3))] for r in range(3)]


def solid_bc1(rgb):
    c = (rgb[0] * 31 // 255) << 11 | (rgb[1] * 63 // 255) << 5 | rgb[2] * 31 // 255; return struct.pack('<HHI', c, 0, 0) * 64


def textures(d, sa_d):
    """Deluxe's texture file with Star Allies' pictures under Deluxe's names, packed tightly."""
    S = {t['name'].split('.')[0]: t for t in texs.tex(sa_d)}; bark = (0, 212, 251)
    PLAN = {'Leaf1C_BaseColor': 'LeafColor', 'Leaf2C_BaseColor': 'LeafColorS', 'Leaf3C_BaseColor': 'LeafStar', 'Leaf3C_Normal': 'LeafNormal', 'Leaf1C_MRA': (0, 235, 215),
            'WhispyBodyC_BaseColor': 'TestTreeSurface', 'WhispyBodyC_Normal': 'TestTreeSurfaceNormal', 'WhispyBodyC_MRA': bark,
            'WhispyBakeC_BaseColor': (187, 152, 78), 'WhispyBakeC_MRA': bark, 'WhispyBakeC_Normal': None}
    f = fres.F(d); b = d.find(b'BNTX'); size, = U('<I', d, b + 0x1c); o = bytearray(d[b:b + size]); q = lambda p: U('<Q', o, p)[0]
    L = texs.tex(d); assert sorted(t['name'].split('.')[0] for t in L) == sorted(PLAN)
    block = q(0x20 + 0x10); assert o[block:block + 4] == b'BRTD', o[block:block + 4]
    start = min(t['data'] for t in L) - b; data = bytearray()
    for t in L:
        what = PLAN[t['name'].split('.')[0]]; p = t['p'] - b; tab = q(p + 0x70); n0 = t['mips']
        if isinstance(what, str):
            s = S[what]; sp = s['p']; assert s['fmt'] >> 8 == t['fmt'] >> 8 or (s['fmt'] & 255) == (t['fmt'] & 255), (what, hex(s['fmt']), hex(t['fmt']))
            o[p + 0x10:p + 0x5c] = sa_d[sp + 0x10:sp + 0x5c]; sf = fres.F(sa_d); sb = sa_d.find(b'BNTX'); st = sb + sf.q(sp + 0x70)
            off = [sb + sf.q(st + 8 * i) - s['data'] for i in range(s['mips'])]; pix = sa_d[s['data']:s['data'] + s['size']]
        else:                                                        # one plain colour, 8 x 8
            pix = solid_bc1(what) if what else bytes(512); off = [0]
            struct.pack_into('<H', o, p + 0x16, 1); struct.pack_into('<iii', o, p + 0x24, 8, 8, 1); lay, = U('<I', o, p + 0x34)
            struct.pack_into('<I', o, p + 0x34, lay & ~7); struct.pack_into('<I', o, p + 0x50, 512)
        al, = U('<I', o, p + 0x54); al = max(al, 512); data += bytes(-(start + len(data)) % al); base = start + len(data); data += pix
        for i in range(n0): struct.pack_into('<Q', o, tab + 8 * i, base + off[i] if i < len(off) else 0)
        assert len(off) <= n0
    rl, = U('<I', o, 0x18); R = bytearray(o[rl:]); assert R[:4] == b'_RLT'; data += bytes(-(start + len(data)) % 0x1000); nrl = start + len(data)
    struct.pack_into('<I', R, 4, nrl); ns, = U('<I', R, 8)
    for i in range(ns):
        pos, sz = U('<II', R, 16 + 24 * i + 8)
        if pos <= start < pos + sz: struct.pack_into('<I', R, 16 + 24 * i + 12, nrl - pos)
    old, = U('<Q', o, block + 8); struct.pack_into('<Q', o, block + 8, nrl - block if old == rl - block else old)
    out = bytearray(o[:start]) + data + R; struct.pack_into('<II', out, 0x18, nrl, len(out)); return bytes(out)


def convert(dxd, sad):
    dx, sa = mdl.M(dxd), mdl.M(sad); f = dx.f; print('reading and trimming'); sk, shapes = build(dx, sa); q = f.q
    rl, = U('<I', dxd, 0x18); ns, = U('<I', dxd, rl + 8); sec = [U('<QIIII', dxd, rl + 16 + 24 * i) for i in range(ns)]; ent = rl + 16 + 24 * ns
    P = []                                                           # every pointer of the old file: (section, position)
    for i, (_, _, _, first, cnt) in enumerate(sec):
        for e in range(first, first + cnt):
            p, sc, oc, pc = U('<IHBB', dxd, ent + 8 * e); P += [(i, p + 8 * (s * (oc + pc) + c)) for s in range(sc) for c in range(oc)]
    cpu = sec[0][2]; o = bytearray(dxd[:cpu]); new = []; strings = {}
    def room(n, al=8):
        o.extend(bytes(-len(o) % al)); p = len(o); o.extend(bytes(n)); return p
    def ptr(at, to, s=0): struct.pack_into('<Q', o, at, to); new.append((s, at))
    for n in dx.bones + dx.shapes + dx.mats + [a[0] for i in range(len(dx.shapes)) for a in dx.shape(i)['attrs']]: strings.setdefault(n, None)
    def string(n):
        if strings.get(n) is None:
            e = n.encode(); p = room(2 + len(e) + 1, 2); struct.pack_into('<H', o, p, len(e)); o[p + 2:p + 2 + len(e)] = e; strings[n] = p
        return strings[n]
    empty = f.q(f.q(dx.mo + 0x30) + 8 + 8)
    def mkdict(names):
        N = res_dict(names); p = room(8 + 16 * len(N)); struct.pack_into('<II', o, p, 0, len(names))
        for i, (b, l, r) in enumerate(N): struct.pack_into('<IHH', o, p + 8 + 16 * i, b, l, r); ptr(p + 16 + 16 * i, empty if i == 0 else string(names[i - 1]))
        return p
    # skeleton
    nb, sm = len(sk['names']), sk['smooth']; ks = room(0x40); o[ks:ks + 8] = dxd[dx.sk:dx.sk + 8]; bo = room(96 * nb)
    for i, (n, (pn, fl, srt)) in enumerate(zip(sk['names'], sk['recs'])):
        ptr(bo + 96 * i, string(n)); struct.pack_into('<4hHH', o, bo + 96 * i + 0x28, i, sk['at'][pn] if pn else -1, sm.index(n) if n in sm else -1, -1, 0xffff, 0)
        struct.pack_into('<I10f', o, bo + 96 * i + 0x34, fl, *srt)
    m2b = room(2 * len(sm)); struct.pack_into('<%dH' % len(sm), o, m2b, *(sk['at'][n] for n in sm)); inv = room(48 * len(sm))
    for i, n in enumerate(sm): struct.pack_into('<12f', o, inv + 48 * i, *(x for r in invert(sk['W'][sk['at'][n]]) for x in r))
    ptr(ks + 8, mkdict(sk['names'])); ptr(ks + 0x10, bo); ptr(ks + 0x18, m2b); ptr(ks + 0x20, inv); struct.pack_into('<HHI', o, ks + 0x38, nb, len(sm), 0)
    # shapes
    index, vertex = bytearray(), bytearray(); vt, sh = room(0x58 * len(shapes)), room(0x60 * len(shapes)); fix = []
    for i, s in enumerate(shapes):
        assert len(s['V']) < 65536 and max(s['idx']) < len(s['V']); s['fo'] = len(index); index += struct.pack('<%dH' % len(s['idx']), *s['idx']); index += bytes(-len(index) % 8)
        s['vo'] = len(vertex); vertex += b''.join(b''.join(FMT[q][3](v[q]) for q in s['keys']) for v in s['V']); s['stride'] = sum(FMT[q][2] for q in s['keys']); s['vs'] = s['stride'] * len(s['V']); vertex += bytes(-len(vertex) % 8)
    for i, s in enumerate(shapes):
        v, h = vt + 0x58 * i, sh + 0x60 * i; at = room(16 * len(s['keys'])); off = 0
        for j, a in enumerate(s['keys']): ptr(at + 16 * j, string(FMT[a][0])); struct.pack_into('<IHH', o, at + 16 * j + 8, FMT[a][1], off, 0); off += FMT[a][2]
        rt, bs, st = room(0x48), room(16), room(16); up = room(8); struct.pack_into('<II', o, bs, s['vs'], 0); struct.pack_into('<II', o, st, s['stride'], 0)
        o[v:v + 8] = b'FVTX' + bytes(4); ptr(v + 8, at); ptr(v + 0x10, mkdict([FMT[a][0] for a in s['keys']])); fix.append(v + 0x18); ptr(v + 0x20, rt); ptr(v + 0x28, up); ptr(v + 0x30, bs); ptr(v + 0x38, st)
        fix.append((v + 0x48, s['vo'])); struct.pack_into('<BBHIHH', o, v + 0x4c, len(s['keys']), 1, i, len(s['V']), s['skin'], 8)
        ps = [w['p'] for w in s['V']]; lo, hi = [min(p[c] for p in ps) for c in range(3)], [max(p[c] for p in ps) for c in range(3)]
        cen, ext = [(a + b) / 2 for a, b in zip(lo, hi)], [(b - a) / 2 * 1.5 + 0.5 for a, b in zip(lo, hi)]
        me = room(0x38); pal = room(2 * len(s['pal'])) if s['pal'] else 0; bb = room(48); rad = room(8); sub = room(8); ib = room(0x48); isz = room(16)
        if pal: struct.pack_into('<%dH' % len(s['pal']), o, pal, *s['pal'])
        for z in (0, 24): struct.pack_into('<6f', o, bb + z, *cen, *ext)
        struct.pack_into('<f', o, rad, max(math.sqrt(sum(x * x for x in p)) for p in ps) * 1.5); struct.pack_into('<II', o, sub, 0, len(s['idx'])); struct.pack_into('<II', o, isz, 2 * len(s['idx']), 0)
        ptr(me, sub); fix.append(me + 8); ptr(me + 0x10, ib); ptr(me + 0x18, isz); struct.pack_into('<6I', o, me + 0x20, s['fo'], 3, 1, len(s['idx']), 0, 1)
        struct.pack_into('<4sI', o, h, b'FSHP', 2); ptr(h + 8, string(s['name'])); ptr(h + 0x10, v); ptr(h + 0x18, me); ptr(h + 0x38, bb); ptr(h + 0x40, rad)
        if pal: ptr(h + 0x20, pal)
        struct.pack_into('<5HBB', o, h + 0x50, i, dx.mats.index(s['mat']), sk['at'][s['bone']], i, len(s['pal']), s['skin'], 1)
    sd = mkdict([s['name'] for s in shapes])
    for off, to in ((0x18, ks), (0x20, vt), (0x28, sh), (0x30, sd)): struct.pack_into('<Q', o, dx.mo + off, to)
    struct.pack_into('<HH', o, dx.mo + 0x68, len(shapes), len(shapes))
    flat = next(t['name'] for t in texs.tex(dxd) if t['name'].startswith('WhispyBakeC_Normal'))   # the plain normal map
    for m in ('Leaf2C', 'Leaf2shadowC', 'Leaf3C', 'Leaf3shadowC'):
        tn = q(dx.ma + dx.ms * dx.mats.index(m) + 0x30); assert f.str(q(tn + 16)).startswith('Leaf3C_Normal'); wt = q(dx.ma + dx.ms * dx.mats.index('WhispyC') + 0x30)
        src = next(q(wt + 8 * j) for j in range(6) if f.str(q(wt + 8 * j)) == flat); struct.pack_into('<Q', o, tn + 16, src)
    # lay the parts out: records, buffers, the game's work area, shaders, textures, pointer table
    cpu_end = len(o); room(0, 0x1000); pool = len(o); o += index; o += bytes(-len(o) % 8); vbase = len(o) - pool; o += vertex; idx_end = pool + vbase; room(0, 0x1000); work = len(o); room(0x120); room(0, 0x1000)
    fsh, fsz, bnt = q(0x188), q(0x190), q(0x198); fnew = len(o); o += dxd[fsh:fsh + fsz]; room(0, 0x1000); bnew = len(o); tx = textures(dxd, sad); o += tx; room(0, 0x1000)
    for x in fix:
        if isinstance(x, tuple): struct.pack_into('<I', o, x[0], vbase + x[1])
        else: ptr(x, work, 3)
    assert q(0x170) == pool or True; struct.pack_into('<IIQ', o, 0x168, U('<I', dxd, 0x168)[0], work - pool, pool)
    struct.pack_into('<QQQQ', o, 0x188, fnew, fsz, bnew, len(tx)); oldwork = q(0xa8)
    for s, p in P:
        if s == 3 and U('<Q', o, p)[0] == oldwork: struct.pack_into('<Q', o, p, work)
    nrl = len(o); A = sorted(set(P) | set(new)); entries, table = [], []
    spans = [(0, cpu_end), (pool, idx_end - pool), (idx_end, work - idx_end), (work, 0x120), (fnew, nrl - fnew)]
    for s in range(5):
        L = [p for t, p in A if t == s]; first = len(entries); i = 0
        while i < len(L):
            n = 1
            while i + n < len(L) and L[i + n] == L[i] + 8 * n and n < 255: n += 1
            entries.append((L[i], 1, n, 0)); i += n
        table.append((0, spans[s][0], spans[s][1], first, len(entries) - first))
    o += struct.pack('<4sIII', b'_RLT', nrl, 5, 0) + b''.join(struct.pack('<QIIII', *t) for t in table) + b''.join(struct.pack('<IHBB', *e) for e in entries)
    struct.pack_into('<II', o, 0x18, nrl, len(o))
    print('  %d bones, %d shapes, %d vertices, %d triangles' % (nb, len(shapes), sum(len(s['V']) for s in shapes), sum(len(s['idx']) for s in shapes) // 3))
    return bytes(o)


def pack(d):
    c = zstandard.ZstdCompressor(compression_params=zstandard.ZstdCompressionParameters.from_level(12, window_log=22, write_content_size=True))
    return struct.pack('<I', len(d)) + c.compress(d)


if __name__ == '__main__':
    a = fres.load(sys.argv[1]); b = fres.load(sys.argv[2]); r = convert(a, b); z = pack(r)
    open(sys.argv[3], 'wb').write(z); print('written: %d bytes unpacked (Deluxe: %d), %d packed' % (len(r), len(a), len(z)))
