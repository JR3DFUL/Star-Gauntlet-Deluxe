"""Shader containers (BNSH): stages, sizes and what each stage is bound to (names and slots). Never prints code."""
import struct, sys, hashlib; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fsha
Q = lambda b, o, n=1: struct.unpack_from('<%dQ' % n, b, o); I = lambda b, o, n=1: struct.unpack_from('<%dI' % n, b, o); st = fsha.st
def dic(b, o): return [st(b, Q(b, o + 8 + 16 * (i + 1) + 8)[0]) for i in range(I(b, o + 4)[0])] if o else []
def refl(b, o):
    if not o: return {}
    q = Q(b, o, 5); r = I(b, o + 40, 14); return dict(zip(('in', 'out', 'smp', 'cb', 'ua'), [dic(b, x) for x in q])), r
def variations(b):
    g = 0x60; va, = Q(b, g + 0x20); n, = I(b, g + 0x1c); out = []
    for i in range(n):
        p = Q(b, va + 64 * i + 16)[0]; w = Q(b, p, 32); s = []
        for k in (1, 5):
            t = w[k]; c, d, = Q(b, t + 8, 2); cs, ks = I(b, t + 24, 2); s.append((c, ks, d, cs))
        rr = Q(b, w[15], 6); out.append(dict(prog=p, vs=s[0], fs=s[1], rv=rr[0], rf=rr[4], refl=w[15]))
    return out
def h(b, s): return hashlib.md5(b[s[2]:s[2] + s[3]]).hexdigest()[:12]
def cbuf(code):
    """constant buffer places a stage reads: {bank: set of byte offsets}, LDC ones included; and its size in instructions"""
    r = {}; n = 0
    for o in range(0x50, len(code) - 7, 8):
        if (o - 0x50) % 32 == 0: continue
        w, = struct.unpack_from('<Q', code, o); n += 1; t = w >> 56
        if w >> 52 == 0xef9: r.setdefault(w >> 36 & 31, set()).add(('L', w >> 20 & 0xffff))
        elif 0x48 <= t <= 0x4f or 0x32 <= t <= 0x35 and 0 or 0x51 <= t <= 0x53: r.setdefault(w >> 34 & 31, set()).add(('', (w >> 20 & 0x3fff) * 4))
    return r, n
def slots(b, o):
    """names -> slot numbers of one stage"""
    q, r = refl(b, o); w = I(b, o + 40, 24); off, base = w[4], w[:4]; T = {}; names = q['in'] + q['out'] + q['smp'] + q['cb'] + q['ua']
    return q, w
def bind(b, o):
    """{(kind, name): slot} of one stage"""
    if not o: return {}
    q, r = refl(b, o); w = I(b, o + 40, 4); s, = Q(b, o + 56); T = {}; st0 = dict(zip(('in', 'out', 'smp', 'cb', 'ua'), (0,) + w))
    for k in q:
        for i, n in enumerate(q[k]): T[k, n] = struct.unpack_from('<i', b, s + 4 * (st0[k] + i))[0]
    return T
