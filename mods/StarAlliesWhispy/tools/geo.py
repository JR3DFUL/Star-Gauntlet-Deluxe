import sys, struct, math
import fres, mdl
U = mdl.U
def mul(a, b): return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]
def local(d, o):
    fl, = U(d, 'I', o + 0x34); sx, sy, sz, rx, ry, rz, rw, tx, ty, tz = U(d, '10f', o + 0x38)
    if fl >> 12 & 7 == 1:
        cx, sxn, cy, syn, cz, szn = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
        R = [[cy * cz, sxn * syn * cz - cx * szn, cx * syn * cz + sxn * szn], [cy * szn, sxn * syn * szn + cx * cz, cx * syn * szn - sxn * cz], [-syn, sxn * cy, cx * cy]]
    else:
        x, y, z, w = rx, ry, rz, rw
        R = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    sc = (sx, sy, sz); T = (tx, ty, tz)
    return [[R[i][j] * sc[j] for j in range(3)] + [T[i]] for i in range(3)] + [[0, 0, 0, 1]]
def skel(m):
    d, f, o = m.d, m.f, m.sk; h = m.h
    bo = f.q(o + 0x10 + h); n, ns, nr = U(d, 'HHH', o + (0x38 if f.new else 0x4c))
    par = [U(d, 'h', bo + 96 * i + 0x2a)[0] for i in range(n)]; idx = [U(d, '4h', bo + 96 * i + 0x28) for i in range(n)]
    W = []
    for i in range(n):
        l = local(d, bo + 96 * i); W.append(l if par[i] < 0 else mul(W[par[i]], l))
    m2b = U(d, '%dH' % (ns + nr), f.q(o + 0x18 + h)); inv = f.q(o + 0x20 + h)
    if f.new: inv = f.q(o + 0x20) or f.q(o + 0x18) + (2 * (ns + nr) + 7) // 8 * 8
    I = [U(d, '12f', inv + 48 * i) for i in range(ns)]
    return dict(n=n, ns=ns, nr=nr, par=par, idx=idx, W=W, m2b=m2b, I=I, inv=inv, bo=bo)
def half(v):
    s, e, f = v >> 15, v >> 10 & 31, v & 1023
    return (-1) ** s * (f / 1024 * 2 ** -14 if e == 0 else (1 + f / 1024) * 2 ** (e - 15))
def verts(m, i, name):
    x = m.shape(i); d = m.d; base = m.pool + int(x['bufoff'], 16)
    a = [a for a in x['attrs'] if a[0] == name]
    if not a: return None
    _, fmt, _, off, buf, _ = a[0]
    b0 = base
    for k in range(buf): b0 += (x['sizes'][k] + 7) // 8 * 8
    st = x['strides'][buf]; out = []
    for v in range(x['vc']):
        p = b0 + v * st + off
        if fmt == 0x1805: out.append(U(d, '3f', p))
        elif fmt == 0x1505: out.append(tuple(half(q) for q in U(d, '4H', p)))
        elif fmt == 0x1205: out.append(tuple(half(q) for q in U(d, '2H', p)))
        elif fmt == 0x1201: out.append(tuple(q / 65535 for q in U(d, '2H', p)))
        elif fmt == 0x1202: out.append(tuple(max(-1, q / 32767) for q in U(d, '2h', p)))
        elif fmt == 0x901: out.append(tuple(q / 255 for q in U(d, '2B', p)))
        elif fmt == 0xb01: out.append(tuple(q / 255 for q in U(d, '4B', p)))
        elif fmt == 0xb03: out.append(U(d, '4B', p))
        elif fmt == 0x903: out.append(U(d, '2B', p))
        elif fmt == 0x203: out.append(U(d, 'B', p))
        elif fmt == 0xb02: out.append(tuple(max(-1, q / 127) for q in U(d, '4b', p)))
        elif fmt == 0xe02:
            q, = U(d, 'I', p); out.append(tuple(max(-1, ((q >> s & 1023) ^ 512) / 511 - 512 / 511) for s in (0, 10, 20)))
        elif fmt == 0x902: out.append(tuple(max(-1, q / 127) for q in U(d, '2b', p)))
        else: raise ValueError(hex(fmt))
    return out
def ap(M, p): return tuple(sum(M[i][j] * p[j] for j in range(3)) + M[i][3] for i in range(3))
if __name__ == '__main__':
    for n in ('dx', 'sa'):
        m = mdl.M(open(S + '\\' + n + '_model.bin', 'rb').read()); k = skel(m)
        print('=====', n, 'bones', k['n'], 'smooth', k['ns'], 'rigid', k['nr'], 'inv %x' % k['inv'])
        err = 0
        for i in range(k['ns']):
            I = [list(k['I'][i][4 * r:4 * r + 4]) for r in range(3)] + [[0, 0, 0, 1]]; P = mul(I, k['W'][k['m2b'][i]])
            err = max(err, max(abs(P[r][c] - (r == c)) for r in range(4) for c in range(4)))
        print('largest inverse-bind error', err)
        lo, hi = [9e9] * 3, [-9e9] * 3
        for i in range(len(m.shapes)):
            x = m.shape(i); vs = verts(m, i, '_p0'); ix = verts(m, i, '_i0')
            for j, v in enumerate(vs[::5]):
                j *= 5
                if x['skin'] == 0: v = ap(k['W'][x['bone']], v)
                elif x['skin'] == 1: v = ap(k['W'][k['m2b'][ix[j][0]]], v)
                lo = [min(a, b) for a, b in zip(lo, v)]; hi = [max(a, b) for a, b in zip(hi, v)]
        print('bounds', [round(a, 2) for a in lo], [round(a, 2) for a in hi])
        for i, b in enumerate(m.bones):
            if not b.startswith(('LeafN', 'LeafA', 'LeafB', 'LeafD', 'LeafE', 'Leaf4', 'Leaf5', 'Leaf6', 'Bush')): print('  %3d %-18s parent %-16s at %s idx %s' % (i, b, m.bones[k['par'][i]] if k['par'][i] >= 0 else '-', [round(k['W'][i][r][3], 2) for r in range(3)], k['idx'][i][2:]))



