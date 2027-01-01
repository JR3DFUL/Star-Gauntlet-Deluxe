"""port_casts.py <Deluxe model.bfres.cmp> [list], or port_casts.py all <romfs folder> (every model of a fight but its scenery) : Star Allies has no 'casts no shadow' mark on Whispy or his things; Deluxe's own Whispy has it on every part, and the
converted materials took it over. Points the mark of every solid material (writes depth, is no outline) at the 0 of its 'IsOutline' entry. Nothing else changes."""
import sys, struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres, zstandard, lz4.frame; U = struct.unpack_from
def run(p, only_list=False):
    raw = open(p, 'rb').read(); d = bytearray(fres.load(p)); f = fres.F(bytes(d)); mo = f.q(0x28); R = []
    for i in range(len(f.dic(f.q(0x30)))):
        o = mo + 0x78 * i; ma = next(f.q(o + k) for k in range(0x18, 0x70, 8) if d[f.q(o + k):f.q(o + k) + 4] == b'FMAT'); m = 0
        for m in range(U('<H', d, o + 0x66)[0] if 0 else 200):
            D = ma + 0xa8 * m
            if d[D:D + 4] != b'FMAT' or f.str(f.q(D + 8)) not in f.dic(f.q(o + 0x40)) + sum((f.dic(f.q(o + k)) for k in (0x38, 0x48) if U('<I', d, f.q(o + k))[0] == 0), []): break
            I = {}
            for z in range(U('<H', d, D + 0x9a)[0]): e = f.q(D + 0x10) + 24 * z; I[f.str(f.q(e))] = e
            v = lambda n: U('<i', d, f.q(I[n] + 8))[0]
            if 'IsShadowCastDisable' not in I: R.append((f.str(f.q(D + 8)), 'no entry')); continue
            was = v('IsShadowCastDisable'); solid = v('depthWriteEnabled') and not v('IsOutline')
            if was and solid and not only_list: struct.pack_into('<Q', d, I['IsShadowCastDisable'] + 8, f.q(I['IsOutline'] + 8))
            R.append((f.str(f.q(D + 8)), 'mark %d%s' % (was, ' -> 0' if was and solid else '')))
    if not only_list and any('->' in x[1] for x in R):
        c = zstandard.ZstdCompressor(level=19).compress(bytes(d)) if raw[4:8] == b'\x28\xb5\x2f\xfd' else lz4.frame.compress(bytes(d)) if raw[4:8] == b'\x04\x22\x4d\x18' else None
        open(p, 'wb').write(bytes(d) if c is None else raw[:4] + c); assert fres.load(p) == bytes(d)
    return R
if __name__ == '__main__' and sys.argv[1] == 'all':
    import os
    G = os.path.join(sys.argv[2], 'gfx', 'StarAllies'); n = t = 0
    for w, _, F in os.walk(G):
        if 'Decoration' in w[len(G):]: continue
        for x in F:
            if not x.endswith('.bfres.cmp') or 'Motion' in x or not fres.F(fres.load(os.path.join(w, x))).q(0x30): continue
            k = sum('->' in a[1] for a in run(os.path.join(w, x))); n += k > 0; t += k
    print('casts: %d materials in %d models cast shadows now' % (t, n))
elif __name__ == '__main__': print(sys.argv[1].split('gfx')[-1], run(sys.argv[1], len(sys.argv) > 2))
