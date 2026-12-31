import sys, struct, collections
import fres
U = lambda d, fmt, o: struct.unpack_from('<' + fmt, d, o)
class M:
    def __init__(s, d):
        s.d = d; f = s.f = fres.F(d); h = s.h = f.h; s.mo = mo = f.q(0x28)
        s.sk = f.q(mo + 0x18 + h); s.vt = f.q(mo + 0x20 + h); s.sh = f.q(mo + 0x28 + h); s.ma = f.q(mo + 0x38 + h)
        s.shapes = f.dic(f.q(mo + 0x30 + h)); s.mats = f.dic(f.q(mo + (0x48 if f.new else 0x48))); s.bones = f.dic(f.q(s.sk + 8 + h))
        s.ss = 0x60 if f.new else 0x70; s.vs = 0x58 if f.new else 0x60; s.ms = 0xa8 if f.new else 0xb8
        s.pool = f.q(f.q(0x90 + (0x20 if f.new else 0)) + 8) if f.q(0x90 + (0x20 if f.new else 0)) else 0
    def shape(s, i):
        o = s.sh + i * s.ss; h = s.h; f = s.f
        c = o + 0x50 + (0xc if s.h else 0)
        ix, mat, bone, vtx, nskin, skin, nmesh = U(s.d, 'HHHHHBB', c)
        mesh = f.q(o + 0x18 + h); fo, prim, fmt, cnt, first = U(s.d, '5I', mesh + 0x20)
        sb = f.q(o + 0x20 + h); pal = list(U(s.d, '%dH' % nskin, sb)) if sb and nskin else []
        v = f.q(o + 0x10 + h); a = f.q(v + 8 + h); hh = h
        bo, na, nb, vi, vc, sc = U(s.d, 'IBBHIH', v + 0x48 + h)
        at = [(f.str(f.q(a + 16 * k)),) + U(s.d, 'HHHBB', a + 16 * k + 8) for k in range(na)]
        szs = f.q(v + 0x30 + h); sts = f.q(v + 0x38 + h)
        return dict(name=s.shapes[i], mat=mat, bone=bone, pal=pal, skin=skin, nmesh=nmesh, mesh=(hex(fo), prim, fmt, cnt, first), vc=vc, attrs=at, bufoff=hex(bo), sizes=[U(s.d, 'I', szs + 16 * k)[0] for k in range(nb)], strides=[U(s.d, 'I', sts + 16 * k)[0] for k in range(nb)])
if __name__ == '__main__':
    for n in ('dx', 'sa'):
        d = open(S + '\\' + n + '_model.bin', 'rb').read(); m = M(d)
        print('=====', n, 'mats', m.mats, 'pool %x' % m.pool)
        seen = set()
        for i in range(len(m.shapes)):
            x = m.shape(i); k = (x['mat'], x['skin'])
            if k in seen and n == 'dx': continue
            seen.add(k)
            print(x['name'], 'mat', x['mat'], m.mats[x['mat']], 'bone', m.bones[x['bone']], 'skin', x['skin'], 'pal', len(x['pal']), 'v', x['vc'], 'mesh', x['mesh'], 'x%d' % x['nmesh'], x['bufoff'], x['sizes'], x['strides'])
            if len(seen) < 30 and n == 'dx' or i in (0, 5): print('     ', [(a[0], hex(a[1]), a[3], a[4]) for a in x['attrs']])
        print('vertices', sum(m.shape(i)['vc'] for i in range(len(m.shapes))))

