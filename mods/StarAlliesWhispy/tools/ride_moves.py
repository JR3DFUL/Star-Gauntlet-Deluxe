"""ride_moves.py <Star Allies romfs> <Deluxe romfs> <out romfs> : the moves of the players on the ship of the last battle (Common/Twinklestar/<player>, the two scenes made for Kirby, and of the usual ones those that are played there: Deluxe has moves of the same names, but they are others, a hand is up to .6 elsewhere), for Deluxe's players:
gfx/Step/Chara/StarRide<player>/Motion.bfres.cmp, animations under their Star Allies names.
Both games' players have the same joints under other names (C_HipJ = CA1HipJ, L_FootJ = LL3FootJ ...), and at rest they stand alike; only the axes of some joints differ. So each joint takes the place in the model that Star Allies gives it, step by step:
(its place in the move) x (its place at rest there)^-1 x (its place at rest here). The face: Star Allies has one picture for eyes and mouth, Deluxe one for each; which belong together was measured on the pictures (FACE).
Input and output are game data: keep them on this PC."""
import sys, os, re, math, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fres, multi, fska, fmaa
from port_whispy import Img, relocations
from convert_whispy import pack
U, P = struct.unpack_from, struct.pack_into
WHO = {'Kirby': (r'\gfx\Common\Hero\Kirby\Base', r'\gfx\Common\Hero\Kirby\Normal\Motion', 'Kirby', r'\gfx\Step\Chara\Kirby\Base\Model'),
       'Metaknight': (r'\gfx\Common\Hero\Metaknight\Model', r'\gfx\Common\Hero\Metaknight\Motion', 'Metaknight', r'\gfx\Step\Chara\Metaknight\Model'),
       'Dedede': (r'\gfx\Common\Hero\Dedede\Model', r'\gfx\Common\Hero\Dedede\Motion', 'Dedede', r'\gfx\Step\Chara\Dedede\Model'),
       'BandanaWaddledee': (r'\gfx\Common\Hero\Waddledee\Model', r'\gfx\Common\Hero\Waddledee\Motion', 'Waddledee', r'\gfx\Step\Chara\BandanaWaddledee\Model')}
SHIP, USUAL = ('Hover', 'Wait01', 'RideOn', 'RideOnGround', 'RideOffGround'), ('Fall', 'DeathFall', 'DamageEtc')
SCENES = {'Kirby': ((r'\gfx\Step\Enemy\LastBoss\FirstDemoCut03\Kirby', 'FirstDemo'), (r'\gfx\Step\Demo\LastCloseContest\TwinkleStarRideCut01\Kirby', 'TwinkleStarRide'))}
def mul(a, b): return [[sum(a[i][k] * b[k][j] for k in range(3)) + (a[i][3] if j == 3 else 0) for j in range(4)] for i in range(3)]
def inv(m): r = [[m[j][i] for j in range(3)] for i in range(3)]; return [r[i] + [-sum(r[i][k] * m[k][3] for k in range(3))] for i in range(3)]      # turns and places only
def srt(v):      # scale 3, turn x y z (z last), one number unused, place 3
    (cx, sx), (cy, sy), (cz, sz) = ((math.cos(a), math.sin(a)) for a in v[3:6]); return [[cy * cz, sx * sy * cz - cx * sz, cx * sy * cz + sx * sz, v[7]], [cy * sz, sx * sy * sz + cx * cz, cx * sy * sz - sx * cz, v[8]], [-sy, sx * cy, cx * cy, v[9]]]
def angles(m, near):
    y = math.asin(max(-1, min(1, -m[2][0]))); a = [math.atan2(m[2][1], m[2][2]), y, math.atan2(m[1][0], m[0][0])] if abs(m[2][0]) < .999999 else [near[0], y, near[0] * (1 if m[2][0] < 0 else -1) + math.atan2(-m[0][1], m[1][1])]
    c = [a, [a[0] + math.pi, math.pi - a[1], a[2] + math.pi]]; c = [[x + 2 * math.pi * round((n - x) / (2 * math.pi)) for x, n in zip(v, near)] for v in c]; return min(c, key=lambda v: sum(abs(x - n) for x, n in zip(v, near)))
def skeleton(p): m = next(iter(multi.parts(fres.load(p + '.bfres.cmp'))[1].values())); return m.bones, m.parent, [list(m.srt(i)[1]) for i in range(len(m.bones))]
def world(par, loc):
    W = []
    for i, l in enumerate(loc): W.append(l if par[i] < 0 else mul(W[par[i]], l))
    return W
def plain(n): return re.sub(r'^([CLR])[A-Z]{1,2}\d', r'\1_', n)
if __name__ == '__main__' and sys.argv[1:2] == ['fit']:
    S, D = sys.argv[2:4]
    for w, (sm, smo, tw, dm) in WHO.items():
        A, B = skeleton(S + sm), skeleton(D + dm); a, b = (world(x[1], [srt(v) for v in x[2]]) for x in (A, B)); h = {n: i for i, n in enumerate(A[0])}; print(w, len(A[0]), len(B[0]), 'scales not 1:', sum(max(abs(x - 1) for x in v[:3]) > 1e-3 for v in A[2] + B[2]))
        J = [(n, plain(n)) for n in B[0] if n[-1] == 'J']; hit = [(math.dist([r[3] for r in a[h[p]]], [r[3] for r in b[B[0].index(n)]]), n, p) for n, p in J if p in h]; hit.sort(reverse=True)
        print('  joints here', len(J), 'found there', len(hit), 'farthest', [('%.3f' % d, n) for d, n, _ in hit[:6]]); print('  not found here', [n for n, p in J if p not in h][:24]); print('  left over there', [n for n in h if n[-1] == 'J' and n not in {p for _, p in J}][:24])
SAME = {'LHandP': 'L_HandJ', 'LHandH': 'L_HandJ', 'RHandP': 'R_HandJ', 'RHandH': 'R_HandJ', 'LLegP': 'L_FootJ', 'RLegP': 'R_FootJ', 'LToeP': 'L_ToeJ', 'LFootH': 'L_ToeJ', 'RToeP': 'R_ToeJ', 'RFootH': 'R_ToeJ', 'CA5HeadJ': 'C_FaceJ', 'LWing1J': 'L_Wing1J', 'LWing2J': 'L_Wing2J', 'RWing1J': 'R_Wing1J', 'RWing2J': 'R_Wing2J'}
FACE = {0: (1, 1), 1: (2, 1), 2: (3, 1), 3: (6, 1), 4: (6, 4), 6: (5, 5)}; EYE = {0: 0, 1: 2, 2: 3, 3: 0}; DEE = {0: 0, 1: 3, 2: 2, 3: 1, 4: 1, 5: 4}      # Meta Knight's eyes, Waddle Dee's face; and Kirby's face there -> eyes, mouth here (sizes of the shapes in the pictures: 129 to 214, 89 to 147, 97 to 163, 127 to 207, always the same factor; the mouths are as large there as here)
def there(d, name):
    """a move of Star Allies: length, loop, {joint: its ten numbers at a step}"""
    f = fres.F(d); q = f.q; s = q(0x38) + 0x60 * f.dic(q(0x40)).index(name); fl, fr = U('<II', d, s + 0x48); fmaa.b = d; B = {}
    for i in range(U('<H', d, s + 0x58)[0]):
        r = q(s + 0x30) + 0x28 * i; bits, = U('<Q', d, r + 0x18); base = q(r + 16); v = [1, 1, 1, 0, 0, 0, 1, 0, 0, 0]
        for bit, a, n in ((8, 0, 3), (16, 3, 4), (32, 7, 3)):
            if bits & bit: v[a:a + n] = U('<%df' % n, d, base); base += 4 * n
        C = [(U('<I', d, q(r + 8) + 0x30 * c + 20)[0] // 4 - 1 - (0 if U('<I', d, q(r + 8) + 0x30 * c + 20)[0] < 16 else 0), fmaa.curve(q(r + 8) + 0x30 * c)) for c in range(bits >> 48 & 255)]; B[f.str(q(r))] = (v, C)
    PLACE = {4: 0, 8: 1, 12: 2, 16: 7, 20: 8, 24: 9, 32: 3, 36: 4, 40: 5, 44: 6}
    def at(n, t):
        if n not in B: return None
        v, C = B[n]; v = list(v)
        for _, c in C: v[PLACE[c[1]]] = c[5](t)
        return v
    return fr, fl, at
def faces_there(d, name):
    """{sampler: [(step, picture)]} of a face that changes in whole steps"""
    f = fres.F(d); q = f.q; have = f.dic(q(0x50)) if q(0x50) else []; R = {}
    if name not in have: return R
    t = q(0x48) + 0x78 * have.index(name); _, nm, _, fr, _, _, _, _, nt = U('<IHHIIHHHH', d, t + 0x60); T = [f.str(q(q(t + 0x40) + 8 * k)) for k in range(nt)]
    for m in range(nm):
        a = q(t + 0x30) + 0x40 * m
        for k in range(U('<H', d, a + 0x34)[0]):
            u = q(a + 0x10) + 16 * k; ci, co = U('<HH', d, u + 8)
            if ci == 0xffff: R[f.str(q(u))] = [(0, T[U('<i', d, q(a + 0x20) + 8 * co + 4)[0]])]; continue
            p = q(a + 0x18) + 0x30 * ci; fl, n = U('<HH', d, p + 16); of, = U('<i', d, p + 36); assert fl >> 4 & 7 == 4 and not fl >> 12 & 3, 'a face that is no row of steps'
            F = [x / (32 if fl & 3 == 1 else 1) for x in U('<%d%s' % (n, 'fhB'[fl & 3]), d, q(p))]; K = U('<%d%s' % (n, 'ihb'[fl >> 2 & 3]), d, q(p + 8)); r = []
            for x, k_ in zip(F, K):
                if not r or r[-1][1] != T[k_ + of]: r.append((int(x), T[k_ + of]))
            R[f.str(q(u))] = r
    return R
def make(S, D, w):
    sm, smo, tw, dm = WHO[w]; A, B = skeleton(S + sm), skeleton(D + dm); h = {n: i for i, n in enumerate(A[0])}; ra, rb = (world(x[1], [srt(v) for v in x[2]]) for x in (A, B)); names = B[0]; par = B[1]
    pair = {i: h[k] for i, n in enumerate(names) for k in [SAME.get(n, plain(n))] if k in h and n[-1] in 'JPH' and n[0] in 'CLR'}; K = {i: mul(inv(ra[j]), rb[i]) for i, j in pair.items()}
    src = [(fres.load(S + r'\gfx\Common\Twinklestar\%s.bfres.cmp' % tw), a) for a in SHIP] + [(fres.load(S + smo + '.bfres.cmp'), a) for a in USUAL] + [(fres.load(S + p + '.bfres.cmp'), a) for p, a in SCENES.get(w, ())]; mo = D + os.path.dirname(dm) + ('\\..\\Normal' if w == 'Kirby' else '') + r'\Motion.bfres.cmp'; host = fres.load(mo); M = []
    for d, a in src:
        fr, fl, at = there(d, a); rows = []; near = [list(v[3:6]) for v in B[2]]
        for t in range(fr + 1):
            W = world(A[1], [srt(at(n, t) or A[2][i]) for i, n in enumerate(A[0])]); R = []; row = []
            for i, n in enumerate(names):
                if i in pair: m = mul(W[pair[i]], K[i]); l = mul(inv(R[par[i]]), m) if par[i] >= 0 else m; near[i] = angles(l, near[i]); v = near[i] + [l[0][3], l[1][3], l[2][3]]; R.append(mul(R[par[i]], l) if par[i] >= 0 else l)
                else: v = B[2][i][3:6] + B[2][i][7:10]; l = srt(B[2][i]); R.append(mul(R[par[i]], l) if par[i] >= 0 else l)
                row.append(v)
            rows.append(row)
        M.append((a, fr, fl, rows, (d, a)))
    return names, par, B, A, K, pair, M, host
def write(names, B, M, host, face):
    f = fres.F(host); q = f.q; W = Img(host[:0xf0]); o = W.o; W.string(''); L = [m[0] for m in M]; sk = W.room(0x50 * len(M)); most = 0
    for z, (nm, fr, fl, rows, _) in enumerate(M):
        t = sk + 0x50 * z; nb = len(names); ba = W.room(0x38 * nb); done = 0
        for i, n in enumerate(names):
            r = ba + 0x38 * i; W.ptr(r, W.string(n)); ch = []; first = rows[0][i]; s = list(B[2][i][:3])
            for k in range(6):
                v = [x[i][k] for x in rows]
                if max(v) - min(v) > 2e-5: ch.append((k, v))
            bits = 0x700060303000038 | sum((0x200 if k < 3 else 0x2000) << k % 3 for k, _ in ch) | len(ch) << 48
            if s != [1, 1, 1]: bits &= ~0x3000000
            P('<QQ', o, r + 0x28, bits, done); W.ptr(r + 0x10, W.put(struct.pack('<10f', *s, *first[:3], 1, *first[3:])))
            if ch:
                cu = W.room(0x30 * len(ch)); W.ptr(r + 8, cu)
                for c, (k, v) in enumerate(ch):
                    e = cu + 0x30 * c; P('<HHI5f', o, e + 16, 0x10, fr + 1, (32 if k < 3 else 16) + 4 * (k % 3), 0, fr, 1, 0, 0); W.ptr(e, W.put(struct.pack('<%df' % (fr + 1), *range(fr + 1)))); W.ptr(e + 8, W.put(b''.join(struct.pack('<2f', v[x], v[min(x + 1, fr)] - v[x]) for x in range(fr + 1))))
            done += len(ch)
        P('<4sI', o, t, b'FSKA', 0x1100 | fl & 4); W.ptr(t + 8, W.string(nm)); W.ptr(t + 0x10, W.string('')); W.ptr(t + 0x20, W.put(b'\xff\xff' * nb)); W.ptr(t + 0x28, ba); P('<IIIH', o, t + 0x40, fr, done, 0, nb); most = max(most, done)
    W.ptr(0x20, W.string(f.str(q(0x20)))); W.ptr(0x58, sk); W.ptr(0x60, W.table(L)); P('<QQQQ', o, 0x68, 0, 0, 0, 0)
    c = next(p for p in range(0xda, 0xee, 2) if U('<H', host, p)[0] == len(f.dic(q(0x60)))); P('<H', o, c, len(L))
    if face:
        mat, R = face; W.room(0, 8); t0 = W.room(0x70 * len(R))
        for z, (nm, fr, fl, F) in enumerate(R):      # F: {sampler: [(step, picture)]}
            t = t0 + 0x70 * z; T = sorted({x for v in F.values() for _, x in v}); md = W.room(0x40); W.ptr(md, W.string(mat)); p = W.room(0x10 * len(F)); W.ptr(md + 0x10, p); C = [s for s in F if len(F[s]) > 1]; Q = [s for s in F if len(F[s]) == 1]
            for k, (s, v) in enumerate(F.items()): W.ptr(p + 0x10 * k, W.string(s)); P('<HHbBH', o, p + 0x10 * k + 8, C.index(s) if s in C else 0xffff, 0xffff if s in C else Q.index(s), -1, 0, 0)
            if C:
                cu = W.room(0x30 * len(C)); W.ptr(md + 0x18, cu)
                for k, s in enumerate(C): v = F[s]; e = cu + 0x30 * k; P('<HHI2ffif', o, e + 16, 0x40, len(v), 0, 0, fr, 1, 0, 0); W.ptr(e, W.put(struct.pack('<%df' % len(v), *(x for x, _ in v)))); W.ptr(e + 8, W.put(struct.pack('<%di' % len(v), *(T.index(x) for _, x in v))))
            if Q: W.ptr(md + 0x20, W.put(b''.join(struct.pack('<Ii', 0, T.index(F[s][0][1])) for s in Q)))
            P('<4sI', o, t, b'FMAA', fl); W.ptr(t + 8, W.string(nm)); W.ptr(t + 0x10, W.string('')); W.ptr(t + 0x20, W.put(b'\xff\xff')); W.ptr(t + 0x28, md); P('<II8H', o, t + 0x58, fr, 0, 0, 1, len(C), 0, len(F), 0, len(T), 0)
            P('<9H', o, md + 0x28, 0xffff, 0, 0xffff, 0xffff, 0xffff, 0, len(F), len(Q), len(C)); W.ptr(t + 0x30, W.room(8 * len(T))); W.ptr(t + 0x38, W.names(T)); W.ptr(t + 0x50, W.put(b'\xff' * 8 * len(T)))
        W.ptr(0x68, t0); W.ptr(0x70, W.table([r[0] for r in R])); P('<H', o, 0xe4, len(R))
    else: P('<H', o, 0xe4, 0)
    W.ptr(0xd0, W.put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16)); P('<I', o, 0xd8, 0x20); W.room(0, 8); n = len(o); P('<I', o, 0x10, U('<Q', o, 0x20)[0] + 2); P('<H', o, 0x16, 0); o += relocations(W.ptrs, [(0, n)] + [(n, 0)] * 4, n); P('<II', o, 0x18, n, len(o)); return bytes(o), most
def face_of(w, d, a, host):
    """the face of a move there, in the words of the player here"""
    F = faces_there(d, a + '_tp')
    if w == 'Dedede': return None
    v = F.get('_a0', [(0, 'KirbyFace.00' if w == 'Kirby' else 'Eye.00' if w == 'Metaknight' else 'Dee.00')])
    if w != 'Kirby': n, T = (('_a0', 'Eye.%02d'), EYE) if w == 'Metaknight' else (('_a1', 'Dee.%02d'), DEE); return {n[0]: [(t, n[1] % T[int(x[-2:])]) for t, x in v]}
    e = [(t, FACE[int(x[-2:])]) for t, x in v]; row = lambda k, s: [(t, s % x[k]) for i, (t, x) in enumerate(e) if not i or e[i - 1][1][k] != x[k]]
    return {'_a1': row(0, 'KirbyEye.%02d'), '_a2': row(1, 'KirbyMouth.%02d'), '_n0': row(0, 'KirbyEye_Normal.%02d')}
if __name__ == '__main__' and sys.argv[1:2] != ['fit']:
    S, D, O = sys.argv[1:4]
    for w in WHO:
        names, par, B, A, K, pair, M, host = make(S, D, w); hf = fres.F(host); h = hf.q; i = hf.dic(h(0x70)).index('Fall_tp') if 'Fall_tp' in hf.dic(h(0x70)) else -1; mat = hf.str(h(h(h(0x68) + 0x70 * i + 0x28))) if i >= 0 and U('<H', host, h(0x68) + 0x70 * i + 0x62)[0] else None
        R = [(m[0] + '_tp', m[1], m[2] & 4, face_of(w, *m[4], host)) for m in M] if mat and w != 'Dedede' else []; r, most = write(names, B, M, host, (mat, R) if R else None); p = O + r'\gfx\Step\Chara\StarRide%s\Motion.bfres.cmp' % w; os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'wb').write(pack(r)); worst = (0, '')
        # read back: does every joint stand where Star Allies puts it?
        hs = U('<Q', r, 0x58)[0]
        for z, m in enumerate(M):
            _, _, at = there(m[4][0], m[4][1]); t = hs + 0x50 * z; X = []; ba, = U('<Q', r, t + 0x28); q = fres.F(r)
            for i in range(len(names)):
                e = ba + 0x38 * i; v = list(U('<10f', r, U('<Q', r, e + 16)[0])); c0, = U('<Q', r, e + 8); C = [(U('<I', r, c0 + 0x30 * c + 20)[0], *U('<QQ', r, c0 + 0x30 * c)) for c in range(U('<Q', r, e + 0x28)[0] >> 48 & 255)]; X.append((v, C))
            for s in range(0, m[1] + 1, 7):
                L = []
                for v, C in X:
                    v = list(v)
                    for to, _, k in C: v[{16: 7, 20: 8, 24: 9, 32: 3, 36: 4, 40: 5}[to]] = U('<f', r, k + 8 * s)[0]
                    L.append(srt(v))
                W = world(par, L); G = world(A[1], [srt(at(n, s) or A[2][i]) for i, n in enumerate(A[0])])
                for i, j in pair.items(): g = mul(G[j], K[i]); e = max(abs(x - y) for a, b in zip(W[i], g) for x, y in zip(a, b)); worst = max(worst, (e, '%s %s step %d' % (m[0], names[i], s)))
        print('%-17s %d moves, %d joints by their places, %d curves at most, %d bytes, farthest from the original %.6f (%s), face of %s' % (w, len(M), len(pair), most, len(r), *worst, mat))
