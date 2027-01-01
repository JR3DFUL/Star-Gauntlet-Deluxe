"""boss_cam.py <his gfx folder> <out camera.txt> <file> ... : the cameras of the scenes of his, one line per frame, for sa_cams (cam_anim.c). A line "file:scene/camera frames loops" begins each; then place, what it looks at, opening (radians), twist, before the size his script gives."""
import sys, os, struct; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import fres
U = struct.unpack_from
def curve(b, p):      # as in fmaa.py: a curve of any packing; 0 = cubic, 1 = linear, else steps
    fa, ka = U('<2Q', b, p); fl, n, to = U('<HHI', b, p + 16); st, en, sc, of = U('<4f', b, p + 24); ft, kt, ct = fl & 3, fl >> 2 & 3, fl >> 4 & 7; w = {0: 4, 1: 2}.get(ct, 1); f, z = {0: ('f', 4), 1: ('h', 2), 2: ('b', 1)}[kt]
    F = [U('<f', b, fa + 4 * i)[0] if ft == 0 else U('<h', b, fa + 2 * i)[0] / 32 if ft == 1 else b[fa + i] for i in range(n)]; K = [[x * sc for x in U('<%d%s' % (w, f), b, ka + z * w * i)] for i in range(n)]
    def at(t):
        t = max(st, min(en, t)); i = max([k for k in range(n) if F[k] <= t] or [0]); d = F[i + 1] - F[i] if i + 1 < n else 1; x = (t - F[i]) / d; k = K[i]
        return of + (k[0] + x * (k[1] + x * (k[2] + x * k[3])) if ct == 0 else k[0] + x * k[1] if ct == 1 else k[0])
    return to, at
def main(top, out, *files):
    r = []
    for f in files: r += one(os.path.join(top, *(f + '.bfres.cmp').split('/')), f)
    open(out, 'w', newline='\n').write(''.join(r)); return r
def one(src, tag):
    b = fres.load(src); s = lambda o: b[o + 2:o + 2 + U('<H', b, o)[0]].decode('latin1'); o = []; p = b.find(b'FCAM')
    while p >= 0:
        sc = b.rfind(b'FSCN', 0, p); names = [q for q in scenes(b)]; name, cam = names[len(o)]; fl, = U('<H', b, p + 0x38); fr, nc = U('<II', b, p + 0x3c); nc &= 255; cu, ba = U('<2Q', b, p + 0x18); base = list(U('<11f', b, ba)); assert fl & 0x500 == 0x400, 'camera %s: kind %x is not read yet' % (name, fl)
        C = [curve(b, cu + 48 * i) for i in range(nc)]; L = []
        for t in range(fr + 1):
            v = base[:]
            for to, at in C: v[to // 4] = at(t)
            L.append(' '.join('%.6g' % x for x in v[4:10] + [v[3], v[10]]))
        o.append('%s:%s/%s %d %d %d\n' % (tag, name, cam, fr, fl >> 2 & 1, round(base[0] * 1000)) + '\n'.join(L) + '\n'); p = b.find(b'FCAM', p + 4)
    return o
def scenes(b):
    s = lambda o: b[o + 2:o + 2 + U('<H', b, o)[0]].decode('latin1'); p = b.find(b'FSCN'); r = []
    while p >= 0:
        c, = U('<Q', b, p + 0x20); r.append((s(U('<Q', b, p + 0x10)[0]), s(U('<Q', b, c + 0x10)[0]))); p = b.find(b'FSCN', p + 4)
    return r
if __name__ == '__main__':
    for x in main(*sys.argv[1:]): l = x.split('\n'); print(l[0], '|', l[1], '|', l[-2])
