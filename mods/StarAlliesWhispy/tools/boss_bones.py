"""boss_bones.py <boss> <Star Allies romfs> <out file> : where the bones of a boss's things are in every frame of their animations, for the scripts that ask (G3D.NodeRef) and for what hangs on bones.
Per bone and frame: scale 3, rotation 4 (x y z w), move 3, against its parent. Output is game data: keep it on this PC."""
import sys, os, struct, math
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, multi
from bosses import BOSS
U = struct.unpack_from
def quat(x, y, z):      # angles about x, then y, then z
    cx, sx, cy, sy, cz, sz = math.cos(x / 2), math.sin(x / 2), math.cos(y / 2), math.sin(y / 2), math.cos(z / 2), math.sin(z / 2)
    return (sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz - sx * sy * cz, cx * cy * cz + sx * sy * sz)
class Curve:
    def __init__(s, d, f, p):
        fr, ky = f.q(p), f.q(p + 8); fl, n, s.to = U('<HHI', d, p + 16); s.a, s.b, sc, of, s.delta = U('<5f', d, p + 24); s.pre, s.post = fl >> 8 & 15, fl >> 12 & 15; s.kind = fl >> 4 & 7
        ft, kt = fl & 3, fl >> 2 & 3; s.t = [x / (32 if ft == 1 else 1) for x in U('<%d%s' % (n, 'fhB'[ft]), d, fr)]; w = {0: 4, 1: 2, 2: 1}[s.kind]; v = U('<%d%s' % (n * w, 'fhb'[kt]), d, ky)
        s.k = [[v[i * w + j] * sc + (of if j == 0 else 0) for j in range(w)] for i in range(n)]
    def at(s, x):
        a, b = s.a, s.b
        if b > a:
            if x < a: x = a if s.pre == 0 else b - (a - x) % (b - a)
            elif x > b: x = b if s.post == 0 else a + (x - a) % (b - a)
        t = s.t; i = 0
        if s.kind == 2: i = min(max(int(x - t[0]), 0), len(s.k) - 1); j = min(i + 1, len(s.k) - 1); return s.k[i][0] + (s.k[j][0] - s.k[i][0]) * (x - t[0] - i if j > i else 0)
        while i + 2 < len(t) and x >= t[i + 1]: i += 1
        u = (x - t[i]) / (t[i + 1] - t[i]) if len(t) > 1 and t[i + 1] > t[i] else 0; k = s.k[i]
        return k[0] + u * (k[1] + (u * (k[2] + u * k[3]) if len(k) > 2 else 0))
def pose(S, path, model, anim, frame):
    """one model's bones as an animation of the same file has them in one frame (-1: the last): {bone: (scale 3, angles 3 and 1, move 3)}"""
    BOSS['_'] = dict(bones={path: (path, (anim,))}); M = main('_', S, None); _, _, names, _, rest, an, _ = next(x for x in M if x[1] == model); n = len(names); a = next((x for x in an if x[0] == anim), None); k = frame if frame >= 0 else a[1]; r = {}
    for i, b in enumerate(names):
        v = U('<10f', a[3], (k * n + i) * 40); x, y, z, w = v[3:7]; r[b] = (*v[:3], math.atan2(2 * (w * x + y * z), 1 - 2 * (x * x + y * y)), math.asin(max(-1, min(1, 2 * (w * y - z * x)))), math.atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z)), 1, *v[7:])
    return r
def scene(path): return path.split('/')[-2] + ':'      # as in boss_anims.py
def one(j, rest, B, aeul, x):
    if j not in B: return struct.pack('<10f', *rest[j])
    fl, sc, ro, tr, C, still = B[j]; v = [0] + sc + tr + [0] + ro
    for c in C: v[c.to // 4] = c.at(x)
    r = v[8:12]; r = rest[j][3:7] if still else quat(*r[:3]) if aeul == 1 else r; l = math.sqrt(sum(y * y for y in r)) or 1; return struct.pack('<10f', *v[1:4], *[y / l for y in r], *v[4:7])
SAID = {}
def kept(names, parent, S):
    """a skeleton of hundreds of bones: only those his scripts can name, and what they hang on"""
    if S not in SAID: SAID[S] = open(S + '\\mint\\Step.bin', 'rb').read()
    r = set()
    for i, n in enumerate(names):
        if n[-5:-1] == '_Cj_' or n.startswith('FirstDemoEffectL') or b'\0' + n.encode() + b'\0' in SAID[S]:
            while i >= 0 and i not in r: r.add(i); i = parent[i]
    return r
def small(names, rest, B, few, frames, aeul):
    """per bone a word (0: as at rest, else its place here, plus 1 if it moves), then the bones one after the other"""
    head = bytearray(4 * len(names)); d = bytearray()
    for j in few:
        if j not in B: continue
        q = [one(j, rest, B, aeul, x) for x in range(frames + 1 if B[j][4] else 1)]; q = q[:1] if all(x == q[0] for x in q) else q; struct.pack_into('<I', head, 4 * j, len(head) + len(d) | (len(q) > 1)); d += b''.join(q)
    return bytes(head + d)
def main(boss, S, out):
    rd0 = lambda f: fres.load(S + '\\gfx\\' + f.replace('/', '\\') + '.bfres.cmp'); b = BOSS[boss]; M = []; R = b.get('retarget', {})
    def rd(f):
        if f not in R: return rd0(f)
        import retarget; return retarget.motion(rd0(f), *map(rd0, R[f]))[0]
    for path, (motion, want) in b['bones'].items():
        f, P = multi.parts(rd(path))
        for entry, m in P.items():
            d = m.d; sk, = U('<I', d, m.sk + 0x48 if not f.new else m.sk + 4); mode, eul = sk >> 8 & 3, sk >> 12 & 7; names = m.bones; rest = []
            for i in range(len(names)):
                fl, v = m.srt(i); q = quat(*v[3:6]) if eul == 1 else v[3:7]; rest.append((*v[:3], *q, *v[7:]))
            anims = []; few = kept(names, m.parent, S) if len(names) > 200 else None
            for mf in [motion] if type(motion) is str else motion:
                pre = scene(mf) if mf[0] == '*' else ''; md = rd(mf.lstrip('*')); g = fres.F(md); q = g.q; have = g.dic(q(0x40)); s0 = q(0x38)
                for k, a in enumerate(have):
                    if want and not any(a.startswith(x) for x in want): continue
                    s = s0 + 0x60 * k; assert md[s:s + 4] == b'FSKA'; afl, = U('<I', md, s + 0x48); frames, = U('<I', md, s + 0x4c); nb, = U('<H', md, s + 0x58); aeul = afl >> 12 & 7; loop = afl >> 2 & 1; sb = q(s + 0x30); B = {}
                    for z in range(nb):
                        r = sb + 0x28 * z; n = g.str(q(r)); fl, = U('<I', md, r + 0x18); nc, = U('<B', md, r + 0x1e); base = q(r + 16); p = base; j = names.index(n) if n in names else None
                        if j is None: continue
                        sc, ro, tr = list(rest[j][:3]), None, list(rest[j][7:])      # what the animation does not say stays as the skeleton has it
                        if fl & 8: sc = list(U('<3f', md, p)); p += 12
                        if fl & 16: ro = list(U('<4f', md, p)); p += 16
                        if fl & 32: tr = list(U('<3f', md, p)); p += 12
                        B[j] = (fl, sc, ro if ro else ([0, 0, 0, 1]), tr, [Curve(md, g, q(r + 8) + 0x30 * c) for c in range(nc)], ro is None and not any(fl >> x & 1 for x in (9, 10, 11, 12)))
                    if few is not None: anims.append((pre + a, frames, loop | 256, small(names, rest, B, few, frames, aeul))); continue
                    data = bytearray()
                    for x in range(frames + 1):
                        for j in range(len(names)):
                            if j not in B: data += struct.pack('<10f', *rest[j]); continue
                            fl, sc, ro, tr, C, still = B[j]; v = [0] + sc + tr + [0] + ro      # as the animation keeps it: 4 scale, 16 move, 32 rotation
                            for c in C: v[c.to // 4] = c.at(x)
                            r = v[8:12]; r = rest[j][3:7] if still else quat(*r[:3]) if aeul == 1 else r; l = math.sqrt(sum(y * y for y in r)) or 1; data += struct.pack('<10f', *v[1:4], *[y / l for y in r], *v[4:7])
                    anims.append((pre + a, frames, loop, bytes(data)))
            print(path, entry, len(names), 'bones, scale mode', mode, 'angles', eul, 'segments', sum(m.srt(i)[0] >> 23 & 1 for i in range(len(names))), len(anims), 'animations', sum(len(a[3]) for a in anims), 'bytes'); M.append((path, entry, names, [p & 0xffff | (m.srt(i)[0] >> 23 & 1) << 16 for i, p in enumerate(m.parent)], rest, anims, [s.split('__')[0] for s in m.shapes]))
    if out is None: return M
    head = bytearray(struct.pack('<4sI', b'SABN', len(M))); size = 8 + sum(136 + len(x[2]) * 76 + len(x[5]) * 60 for x in M); blob = bytearray()
    for path, entry, names, par, rest, anims, _ in M:
        head += struct.pack('<96s32sII', path.encode(), entry.encode(), len(names), len(anims))
        for n, p, r in zip(names, par, rest): head += struct.pack('<32si10f', n.encode()[:31], p, *r)
        for a, fr, lp, data in anims: head += struct.pack('<48sIII', a.encode()[:47], fr, lp, size + len(blob)); blob += data
    assert len(head) == size; os.makedirs(os.path.dirname(out), exist_ok=True); names = b''.join(struct.pack('<I', len(x[6])) + b''.join(n.encode()[:31].ljust(32, b'\0') for n in x[6]) for x in M); tail = names + struct.pack('<I4s', len(head) + len(blob), b'SAMS'); open(out, 'wb').write(head + blob + tail); print(len(head) + len(blob), 'bytes')
if __name__ == '__main__': main(*sys.argv[1:4])
