"""Reads Star Allies' script archives (Mint): objects, classes, variables, functions, constants, code words. Facts for our own port; keep the output on this PC."""
import struct, os
U = struct.unpack_from; ROOT = r'C:\Games\StarAllies\dump\romfs\mint'
class Obj:
    def __init__(s, b, p):
        s.b, s.p, s.size = b, p, U('<I', b, p + 8)[0]; s.nm, s.sd, s.xr, s.cl = U('<4I', b, p + 16); s.name = s.str(s.nm)
    def u(s, o, n=1): r = U('<%dI' % n, s.b, s.p + o); return r if n > 1 else r[0]
    def str(s, o): n = s.u(o); return s.b[s.p + o + 4:s.p + o + 4 + n].decode('ascii', 'replace')
    def sdata(s): return s.b[s.p + s.sd + 4:s.p + s.sd + 4 + s.u(s.sd)]
    def xref(s): n = s.u(s.xr); return list(U('<%dI' % n, s.b, s.p + s.xr + 4)) if n else []
    def list(s, o): n = s.u(o); return list(U('<%dI' % n, s.b, s.p + o + 4)) if 0 < n < 5000 else []
def load(which=('Step', 'Default')):
    out = {}
    for w in which:
        b = open(ROOT + '\\' + w + '.bin', 'rb').read(); i = 16
        while (i := b.find(b'XBIN4\x12', i)) >= 0:
            o = Obj(b, i); out[o.name] = o; i += 16
    return out

def members(o, c):
    n = o.str(o.u(c)); M = [(o.str(o.u(e)), o.u(e + 4), o.u(e + 8)) for e in o.list(o.u(c + 12))]; return n, [], M
def hashes(O=None): return {int(l[:8], 16): l[9:] for l in open(r'C:\Games\StarAllies\notes\names.txt', encoding='latin1').read().split('\n') if len(l) > 9}

def funcs(o):
    """[(class, function, [code words])] with exact ends"""
    out = []
    for c in o.list(o.cl):
        n, V, M = members(o, c); q = sorted({a for _, _, a in M} | {o.u(c + 16), o.u(c + 20)} | set(o.list(o.u(c + 12))))
        for x, h, a in M:
            e = min([z for z in q if z > a] or [o.nm]); w = [o.u(z) for z in range(a, e, 4)]
            while w and w[-1] == 0: w.pop()
            out.append((n, x, w))
    return out
def val(D, v):
    if v + 4 > len(D): return '?'
    i, = struct.unpack_from('<i', D, v); f, = struct.unpack_from('<f', D, v); t = D[v:D.find(b'\0', v)]
    if len(t) > 3 and all(32 <= c < 127 for c in t): return repr(t.decode())
    return str(i) if abs(i) < 100000 else '%gf' % round(f, 5)
REF = {0x15, 0x4b, 0x4c, 0x51, 0x55, 0x57, 0x53, 0x54, 0x4f, 0x12, 0x14, 0x16, 0x13, 0x11}
def listing(o, H):
    X, D = o.xref(), o.sdata(); L = []
    for c, f, w in funcs(o):
        L.append('## %s :: %s' % (c.split('Chara.')[-1], f))
        for i, x in enumerate(w):
            op, z, a, b, v = x & 255, x >> 8 & 255, x >> 16 & 255, x >> 24, x >> 16; t = ''
            if op in (3, 4): t = val(D, v)
            elif v < len(X): t = (H.get(X[v]) or '#%08x' % X[v]) + (' ?' if op not in REF else '')
            L.append('%4d  %02x  z%-3d x%-3d y%-3d  %s' % (i, op, z, a, b, t))
    return '\n'.join(L)
