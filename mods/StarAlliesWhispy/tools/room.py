"""Deluxe room files (map/Step/**.bin): read(b) <-> write(room)."""
import struct
U = struct.unpack_from

def _grid(b, o, f): w, h = U('<2I', b, o); return w, h, list(U('<%d%s' % (w * h, f), b, o + 8))
def _s(b, o): n, = U('<I', b, o); return b[o + 4:o + 4 + n].decode()

def read(b):
    h = U('<11I', b, 0x10); r = {'head': b[4:8], 'tail': U('<I', b, 0xc)[0], 'version': h[1], 'boss': list(U('<9i', b, h[2])), 'a': U('<I', b, h[3])[0], 'b': U('<I', b, h[4])[0]}
    w, g, r['solid'] = _grid(b, U('<I', b, h[4] + 4)[0], 'I'); r['size'] = (w, g); d = U('<6I', b, h[6]); r['sets'] = d[:2]; r['layers'] = [_grid(b, p, 'I')[2] for p in d[2:5]]; r['c'] = U('<I', b, d[5])[0]; r['d'] = U('<I', b, h[7])[0]
    r['bgm'] = _s(b, U('<I', b, h[8])[0]); r['view'] = U('<18I', b, h[8] + 4); q = U('<3I', b, h[9]); r['e'] = _grid(b, q[0], 'H')[2]; n, = U('<I', b, q[1]); r['points'] = [list(U('<16I', b, q[1] + 4 + 64 * i)) for i in range(n)]
    p = U('<17I', b, q[2]); r['lists'] = [U('<2I', b, x) for x in p[1:]]; r['f'] = U('<I', b, h[10])[0]; return r

def write(r):
    w, h = r['size']; o = bytearray(0x40); at = lambda: len(o); u = lambda *v: o.extend(struct.pack('<%dI' % len(v), *(x & 0xffffffff for x in v))); H = [0, r['version']]
    def grid(v, f): u(w, h); assert len(v) == w * h; o.extend(struct.pack('<%d%s' % (w * h, f), *v)); o.extend(bytes(-len(o) % 4))
    H.append(at()); u(*r['boss']); H.append(at()); u(r['a']); H.append(at()); u(r['b'], at() + 8); grid(r['solid'], 'I'); H.append(at()); n = at() + 68; u(0, *[n] * 16); H.append(at()); g = 8 + 4 * w * h; f = at() + 24
    u(*r['sets'], f, f + g, f + 2 * g, f + 3 * g); [grid(l, 'I') for l in r['layers']]; u(r['c']); H.append(at()); u(r['d']); H.append(at()); text = at(); u(0, *r['view']); H.append(at()); k = at(); u(0, 0, 0)
    a = at(); grid(r['e'], 'H'); b = at(); u(len(r['points'])); [u(*p) for p in r['points']]; c = at(); struct.pack_into('<3I', o, k, a, b, c); n = at() + 68; u(0, *[n + 12 * i for i in range(16)]); [u(*x, at() + 12) for x in r['lists']]
    H.append(at()); u(r['f']); struct.pack_into('<I', o, text, at()); e = r['bgm'].encode(); u(len(e)); o.extend(e + b'\0'); size = at(); o.extend(bytes(-len(o) % 4)); H[0] = at(); o[0:4] = b'XBIN'; o[4:8] = r['head']; struct.pack_into('<2I', o, 8, size, r['tail']); struct.pack_into('<12I', o, 0x10, *H, 0x12345678)
    o.extend(b'RLOC' + bytes(8)); return bytes(o)
