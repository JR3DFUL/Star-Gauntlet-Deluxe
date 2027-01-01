"""boss_grades.py <SA romfs> <DX romfs> <out romfs> <out grades.txt> <animation> ... : Star Allies' colour changes of the whole picture (PostEffect.ColorGradingAnim) as colour tables for Deluxe.
There a picture goes through a formula (shader ColorGradingCalc: brightness, contrast around one half, hue, saturation and value, on linear colours), whose numbers move straight from one entry of the file to the
next (24fb1c). Deluxe has only tables of 16 x 16 x 16 colours, but goes from one table to another (kind 6): here every table is that formula, at as many frames as are needed so that the way between two of them is
right to about one step of 255; graded.c picks the two and how far it is. The game reads this file once, when it starts, and keeps it for every room: so every table and entry that is there stays as it is, these are
added under names of their own (SaLBT<number>), and every Star Allies module has to carry the same file (setup_star_allies.py).
grades.txt: name, length, tables, then for each: frame and the number of the pair it begins ("SaLB<number>")"""
import sys, os, re, struct, copy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fres, cnd, texs
from convert_whispy import pack
P, Q = r'\gfx\Step\Rendering\ColorGrading.bfres.cmp', r'\cinemoparam\Step\Rendering\ColorGrading.cndbin'
KEYS = 'Bright', 'Contrast', 'Hue', 'Saturation', 'Value', 'LensFilterIntensity'
clamp = lambda v: min(1., max(0., v))
def anims(b):
    r = {}
    for m in re.finditer(rb'XBIN', b):
        p = m.start(); s = cnd.read(b[p:p + struct.unpack_from('<I', b, p + 8)[0]], False); K = []; W = []
        for x in s['sections']:
            D = {v[0]: v[3] for _, V in x[3] for v in V}
            if x[1] == 'CorrectParam':
                if D['IsValid'][0]: K.append([struct.unpack('<f', D[k])[0] for k in KEYS])
            elif x[1] == 'WaitFrame': W.append(struct.unpack('<i', D['Frame'])[0])
        r[s['name'].split('.')[0]] = K, W
    return r
def at(K, W, t):
    """24fb1c: which two entries, and how far between them; after the last the last one"""
    for i in range(len(K) - 1):
        if t < W[i]: f = max(0., min(1., t / W[i])); return [a + (b - a) * f for a, b in zip(K[i], K[i + 1])]
        t -= W[i]
    return K[-1]
def correct(c, p):
    """ColorGradingCalc.bfsha, step by step"""
    r, g, b = [clamp((v + p[0] - .5) * (1 + p[1]) + .5) for v in c]
    x, y, k = (g, b, -1.) if g >= b else (b, g, 2 / 3); w = r
    if r >= x: k = 0. if g >= b else -1.; w = x; v = r
    else: k = -1 / 3 if g >= b else 2 / 3; v = x
    d = v - min(y, w); h = abs((w - y) / (6 * d + 1e-10) + k) + p[2]; s = d / (v + 1e-10) + p[3]; v += p[4]; o = []
    for n in (1., 2 / 3, 1 / 3):
        f = (h + n) % 1.; o.append(clamp(v * (1 + s * (clamp(abs(6 * f - 3) - 1) - 1))))
    return o
code = lambda v: 255 * (12.92 * v if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055)
GRID = [(r / 15, g / 15, b / 15) for r in range(0, 16, 3) for g in range(0, 16, 3) for b in range(0, 16, 3)]
def keys(K, W, close=2.):
    """the frames that get a table of their own"""
    T = sum(W[:len(K) - 1]); C = {}
    def pic(t):
        if t not in C: p = at(K, W, t); C[t] = [correct(c, p) for c in GRID]
        return C[t]
    def good(a, b):
        for t in sorted({a + (b - a) * q // 8 for q in range(1, 8)} - {a, b}):
            f = (t - a) / (b - a)
            for x, y, z in zip(pic(a), pic(b), pic(t)):
                for i in range(3):
                    if abs(code(x[i] + (y[i] - x[i]) * f) - code(z[i])) > close: return False
        return True
    r = [0]
    while r[-1] < T:
        a = r[-1]; n = 1
        while a + 2 * n <= T and good(a, a + 2 * n): n *= 2
        q = n
        while q > 1:
            q //= 2
            if a + n + q <= T and good(a, a + n + q): n += q
        r.append(min(T, a + n))
    return r
def gob(x, y): return ((x & 63) >> 5 << 8) | ((y & 7) >> 1 << 6) | ((x & 31) >> 4 << 5) | ((y & 1) << 4) | (x & 15)
def table(p):
    b = bytearray(16384)
    for r in range(16):
        for g in range(16):
            for z in range(16):
                i = ((g >> 3) * 16 + z) * 512 + gob(r * 4, g); b[i:i + 4] = bytes(int(code(v) + .5) for v in correct((r / 15, g / 15, z / 15), p)) + b'\xff'
    return bytes(b)
def added(b, new):
    """the file with more tables: new = {name: 16384 bytes}. The container is written anew (port_scenery.textures), the file round it only gets the new sizes"""
    import port_scenery
    U = struct.unpack_from; P = struct.pack_into; t0 = b.find(b'BNTX'); size, = U('<I', b, t0 + 0x1c); old = b[t0:t0 + size]; q = lambda d, o: U('<Q', d, o)[0]
    have = texs.tex(b); like = [i for i, t in enumerate(have) if (t['fmt'], t['w'], t['h'], t['size'], t['mips']) == (2822, 16, 16, 16384, 1)]; src = [(old, {t['name'] for t in have})]; todo = list(new.items())
    while todo:
        c = bytearray(old); part, todo = todo[:len(like)], todo[len(like):]
        for i, (n, pix) in zip(like, part):
            r = q(c, q(c, 0x28) + 8 * i); at = q(c, q(c, r + 0x70)); c[at:at + 16384] = pix; P('<Q', c, r + 0x60, len(c)); c += struct.pack('<H', len(n)) + n.encode() + b'\0'; c += bytes(-len(c) % 2)
        src.append((bytes(c), {n for n, _ in part}))
    tx = port_scenery.textures(old, src); tx += bytes(-len(tx) % 0x1000); rl, = U('<I', b, 0x18); R = bytearray(b[rl:]); assert R[:4] == b'_RLT' and t0 + size <= rl
    head = bytearray(b[:t0]); was = rl - t0; at = [o for o in range(0, t0 - 7, 8) if q(head, o) == t0 and q(head, o + 8) in (size, was)]; assert len(at) == 1, at
    P('<Q', head, at[0] + 8, len(tx)); n = t0 + len(tx); P('<I', R, 4, n); hit = 0
    for i in range(U('<I', R, 8)[0]):
        if U('<II', R, 24 + 24 * i) == (t0, was): P('<I', R, 28 + 24 * i, len(tx)); hit += 1
    assert hit == 1; P('<II', head, 0x18, n, n + len(R)); r = bytes(head) + tx + bytes(R)
    now = {t['name']: t for t in texs.tex(r)}; assert len(now) == len(have) + len(new)      # nothing that was there may have changed
    for t in have: m = now[t['name']]; assert r[m['data']:m['data'] + m['size']] == b[t['data']:t['data'] + t['size']] and all(m[k] == t[k] for k in ('fmt', 'w', 'h', 'mips', 'bh', 'size')), t['name']
    for k, v in new.items(): assert r[now[k]['data']:now[k]['data'] + 16384] == v, k
    return r
PLACES = 144
def main(S, D, O, out, *names):
    A = anims(fres.load(S + r'\gfx\Step\Rendering\ColorGradingAnim.bfres.cmp')); p = O + P if os.path.isfile(O + P) else D + P; q = O + Q if os.path.isfile(O + Q) else D + Q
    b = fres.load(p); c = cnd.read(open(q, 'rb').read(), True); was = copy.deepcopy(c['objects']); assert not any(x[0].startswith('SaLB') for x in was), 'already done'; new = {}
    like = next(x for x in c['objects'] if x[0] == 'Challenge'); n = 0; L = []; close = 2.
    while True:
        F = {a: keys(*A[a], close) for a in names}
        if sum(map(len, F.values())) <= PLACES: break
        close += 1
    for a in names:
        K, W = A[a]; at_ = []; N = []
        for t in F[a]: N.append('SaLBT%03d' % len(new)); new[N[-1]] = table(at(K, W, t))
        for i in range(len(N) - 1):
            o = copy.deepcopy(like); o[0] = 'SaLB%03d' % n
            for _, V in o[3]:
                for v in V:
                    if v[0] == 'Type': v[3] = (6).to_bytes(4, 'little')
                    if v[0].startswith('LutTextureName'): v[3] = '../../Graphics/Step/Rendering/ColorGrading/sourceimages/%s.tga' % N[i + (v[0][-1] == '1')]
            c['objects'].append(o); at_.append('%d %d' % (F[a][i], n)); n += 1
        K_ = at(K, W, 1e9); L.append('%s %d %d %d %s\n' % (a, F[a][-1], any(abs(v) > 1e-6 for v in K_), len(at_), ' '.join(at_)))
    assert c['objects'][:len(was)] == was; b = added(b, new)
    for x, d in ((P, pack(b)), (Q, cnd.write(c))): os.makedirs(os.path.dirname(O + x), exist_ok=True); open(O + x, 'wb').write(d)
    open(out, 'w', newline='\n').write(''.join(L)); print(len(L), 'colour changes,', {a: len(F[a]) for a in names}, 'tables, right to', close, 'of 255;', len(new), 'tables added')
if __name__ == '__main__': main(*sys.argv[1:])
