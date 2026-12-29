"""Reads names, bones, materials and animation lengths of a Switch model file (.bfres.cmp), format 5-10."""
import struct, sys, zstandard, lz4.frame
def load(p):
    b = open(p, 'rb').read()
    if b[:4] == b'FRES': return b
    n = struct.unpack_from('<I', b)[0]; m = b[4:8]
    if m == b'\x28\xb5\x2f\xfd': return zstandard.ZstdDecompressor().decompress(b[4:], max_output_size=n)
    if m == b'\x04\x22\x4d\x18': return lz4.frame.decompress(b[4:])
    raise ValueError('unknown packing %s' % b[:16].hex())
class F:
    def __init__(s, d):
        s.d = d; v = struct.unpack_from('<I', d, 8)[0]
        s.v = (v >> 16 & 0xffff, v >> 8 & 255, v & 255); s.new = s.v[0] >= 9
        s.h = 0 if s.new else 8                       # blocks have an 8 byte longer header before version 9
    def q(s, o): return struct.unpack_from('<Q', s.d, o)[0]
    def s(s, p):
        n = struct.unpack_from('<H', s.d, p)[0]; return s.d[p + 2:p + 2 + n].decode('utf-8', 'replace')
    def dic(s, p):
        if not p: return []
        n = struct.unpack_from('<I', s.d, p + 4)[0]
        assert n < 20000, 'dict %x' % p
        return [s.s(s.q(p + 8 + 16 * (k + 1) + 8)) for k in range(n)]
def F_s(self, p):
    n = struct.unpack_from('<H', self.d, p)[0]; return self.d[p + 2:p + 2 + n].decode('utf-8', 'replace')
F.str = F_s
F.dic = lambda self, p: [] if not p else [self.str(self.q(p + 8 + 16 * (k + 1) + 8)) for k in range(struct.unpack_from('<I', self.d, p + 4)[0])]
def info(d):
    f = F(d); r = {'ver': '%d.%d.%d' % f.v, 'size': len(d)}
    a = 0x38 + (32 if f.new else 0)
    for i, k in enumerate(('skel', 'mat', 'vis', 'shape', 'scene')): r[k] = f.dic(f.q(a + 16 * i + 8))
    sk = f.q(a); r['frames'] = {}
    st = d.find(b'FSKA', sk + 4) - sk if len(r['skel']) > 1 else 0
    for i, n in enumerate(r['skel']):
        o = sk + i * st
        if d[o:o + 4] != b'FSKA': r['frames'][n] = '?'; continue
        r['frames'][n] = struct.unpack_from('<i', d, o + (0x40 if f.new else 0x4c))[0]
        r['animbones'] = r.get('animbones', set())
    r['models'] = []
    mo, names = f.q(0x28), f.dic(f.q(0x30))
    ms = d.find(b'FMDL', mo + 4) - mo if len(names) > 1 else 0
    for i, n in enumerate(names):
        o = mo + i * ms
        assert d[o:o + 4] == b'FMDL', hex(o)
        sko = f.q(o + 0x18 + f.h); m = {'name': n, 'shapes': f.dic(f.q(o + 0x30 + f.h)), 'mats': f.dic(f.q(o + 0x40 + f.h)), 'bones': f.dic(f.q(sko + 0x8 + f.h))}
        r['models'].append(m)
    return r
if __name__ == '__main__':
    lim = int(sys.argv[1])
    for p in sys.argv[2:]:
        print('\n### ' + '\\'.join(p.split('\\')[-3:]))
        try: r = info(load(p))
        except Exception as e: print('  cannot read:', type(e).__name__, e); continue
        print('  version', r['ver'], 'size', r['size'])
        if r['frames']: print('  skeletal anims (%d):' % len(r['skel']), ', '.join('%s=%s' % x for x in r['frames'].items()))
        for k in ('mat', 'vis', 'shape', 'scene'):
            if r[k]: print('  %s anims (%d):' % (k, len(r[k])), ', '.join(r[k][:lim]))
        for m in r['models']:
            for k in ('bones', 'mats', 'shapes'): print('  model %s %s (%d):' % (m['name'], k, len(m[k])), ', '.join(m[k][:lim]))

