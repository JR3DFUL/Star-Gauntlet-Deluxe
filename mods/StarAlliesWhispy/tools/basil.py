"""Reads Deluxe's script archives (basil): objects, functions, code words with names. Facts for our own port; output stays on this PC."""
import glob
import struct
import sys

U = struct.unpack_from
ROOT = r'C:\Games\KirbyRedream\build\dump\romfs\basil'
T = []
for i in range(256):
    c = i
    for _ in range(8): c = c >> 1 ^ (0x82f63b78 if c & 1 else 0)
    T.append(c)


def crc(s):
    c = 0xffffffff
    for x in s.encode(): c = T[(c ^ x) & 255] ^ c >> 8
    return c


class Obj:
    """One script object. Offsets are from its own start."""
    def __init__(s, b):
        s.b = b; w = U('<20I', b, 0); s.name = s.text(w[4]); s.sd, s.xr, s.cl = w[6], w[7], w[8]
        n = s.u(s.sd); s.data = b[s.sd + 4:s.sd + 4 + n]; n = s.u(s.xr); s.xref = list(U('<%dI' % n, b, s.xr + 4)) if n else []
    def u(s, o): return U('<I', s.b, o)[0]
    def text(s, o): return s.b[o + 4:o + 4 + s.u(o)].decode('ascii', 'replace')
    def list(s, o): return list(U('<%dI' % s.u(o), s.b, o + 4)) if o and 0 < s.u(o) < 5000 else []
    def classes(s):
        """[(name, [(function text, code offset, code end)], [words of the class record])]"""
        out = []
        for c in s.list(s.cl):
            rec = U('<9I', s.b, c); fl = next((x for x in rec[2:] if 0 < x < len(s.b) and s.isfuncs(x)), 0); F = [(s.text(s.u(f)), s.u(f + 16), s.u(f + 4)) for f in s.list(fl)]
            out.append((s.text(rec[0]), F, rec))
        return out
    def isfuncs(s, o):
        L = s.list(o)
        try: return bool(L) and all(0 < f < len(s.b) and '(' in s.text(s.u(f)) for f in L)
        except Exception: return False
    def code(s, at, stops):
        e = min([x for x in stops if x > at]); return [s.u(z) for z in range(at, e, 4)]


def load(names=None):
    out = {}
    for p in glob.glob(ROOT + r'\*.bin') if names is None else [ROOT + '\\%s.bin' % n for n in names]:
        d = open(p, 'rb').read(); i = 0x10
        while (i := d.find(b'XBIN4\x12\x02\x00', i)) >= 0:
            size, = U('<I', d, i + 8)
            try: o = Obj(d[i:i + size + 4]); out[o.name] = o
            except Exception: pass
            i += 16
    return out


def hashes(O):
    H = {}
    for o in O.values():
        H[crc(o.name)] = o.name
        try: C = o.classes()
        except Exception: continue
        for n, F, _ in C:
            H[crc(n)] = n
            for f, _, _ in F: x = n + '.' + f.split(' ', 1)[1]; H[crc(x)] = x
    return H


def listing(o, H):
    out = []
    for n, F, rec in o.classes():
        out.append('class ' + n); stops = [a - 0 for _, a, _ in F] + [z for z in rec[2:] if z] + [o.u(16)] + [f for _, _, r in [(0, 0, 0)] for f in []]
        fl = next(x for x in rec[2:] if 0 < x < len(o.b) and o.isfuncs(x)) if F else 0; stops += o.list(fl)
        for f, a, h in F:
            out.append('  ' + f)
            for k, w in enumerate(o.code(a, stops)):
                op, z, v = w & 255, w >> 8 & 255, w >> 16; t = ''
                if op == 0x0b and v + 4 <= len(o.data): r = o.data[v:v + 4]; t = 'r%d = %d / %.4g' % (z, U('<i', r)[0], U('<f', r)[0])
                elif op in (0x10, 0x11, 0x12, 0x13, 0x0e, 0x0f, 0x0c, 0x0d) and v < len(o.xref): t = 'r%d.. %s' % (z, H.get(o.xref[v], '#%08x' % o.xref[v]))
                out.append('    %3d %02x %02x %02x %02x  %s' % (k, op, z, v & 255, v >> 8, t))
    return out


if __name__ == '__main__':
    O = load(); H = hashes(O); print(len(O), 'objects', len(H), 'names')
    for x in sys.argv[2:]:
        for k in sorted(O):
            if x in k: open(sys.argv[1], 'a').write('\n'.join(listing(O[k], H)) + '\n\n')
