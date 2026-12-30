"""Effect files (VFXB) of both games: sets -> emitters. Offsets are from the section's own start."""
import sys, struct, os, pickle; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import vfx
N = 0xffffffff
def sections(d, o):
    while True:
        size, ch, nx, sub, data, _, cnt = struct.unpack_from('<6IH', d, o + 4); yield d[o:o + 4].decode('latin1'), o, size, ch, nx, sub, data, cnt
        if nx == N: return
        o += nx
def cstr(b): return b.split(b'\0')[0].decode('latin1')
def emitters(d, o, lv=0):
    for m, p, size, ch, nx, sub, data, cnt in sections(d, o):
        if m != 'EMTR': continue
        end = min([p + size] + [p + x for x in (sub,) if x != N]); yield lv, p, data, end, cstr(d[p + data + 16:p + data + 112]), [s for s in sections(d, p + sub)] if sub != N else []
        if ch != N: yield from emitters(d, p + ch, lv + 1)
def sets(d):
    for m, p, size, ch, nx, sub, data, cnt in sections(d, 0x40):
        if m == 'ESTA' and ch != N:
            for m2, q, s2, c2, n2, sb, dt, k in sections(d, p + ch): yield cstr(d[q + dt + 16:q + dt + 112]), q, dt, list(emitters(d, q + c2)) if c2 != N else []
def top(d): return [(m, p, size, data, cnt) for m, p, size, ch, nx, sub, data, cnt in sections(d, 0x40)]
