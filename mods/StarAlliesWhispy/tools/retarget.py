"""retarget.py : a motion file made for one skeleton, for a model with another one, as Star Allies does it when a model names an original (ModelDesc.setRetargetOriginalModelPath; bind 306eb0, 3069e4; use 3066ec, 305060):
for every bone whose move the animation sets, the turn and the scale that bring the original's place of rest onto the model's own are put on that move. Bones the animation leaves alone keep the model's own place.
motion(file, original model file, own model file) -> the file. Curves are cubics, so their mixture on all their key frames together is the same curve, not a sampled one. Input and output are game data: keep them on this PC."""
import struct, math, fres, multi
U, P = struct.unpack_from, struct.pack_into

def matrix(h, t):
    a, b = (math.sqrt(sum(x * x for x in v)) for v in (h, t))
    if not a or not b or max(abs(x - y) for x, y in zip(h, t)) < 1e-6: return None
    h = [x / a for x in h]; t = [x / b for x in t]; c = [h[1] * t[2] - h[2] * t[1], h[2] * t[0] - h[0] * t[2], h[0] * t[1] - h[1] * t[0]]; d = sum(x * y for x, y in zip(h, t)); assert d > -.99, 'opposite places of rest'
    s = 1 / math.sqrt(2 * (1 + d)); x, y, z = [v * s for v in c]; w = math.sqrt(2 * (1 + d)) / 2; k = b / a
    return [[k * v for v in r] for r in ((1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)), (2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)), (2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)))]

def rests(d):
    m = next(iter(multi.parts(d)[1].values())); return {n: tuple(m.srt(i)[1][7:10]) for i, n in enumerate(m.bones)}

def read(d, f, p):
    """a curve: key frames, and between each two the cubic (four numbers, over 0 to 1)"""
    fr, ky = f.q(p), f.q(p + 8); fl, n, to = U('<HHI', d, p + 16); a, b, sc, of, delta = U('<5f', d, p + 24); assert fl >> 4 & 7 == 0, 'a curve that is no cubic'
    t = [x / (32 if fl & 3 == 1 else 1) for x in U('<%d%s' % (n, 'fhB'[fl & 3]), d, fr)]; v = U('<%d%s' % (4 * n, 'fhb'[fl >> 2 & 3]), d, ky)
    return dict(to=to, t=t, k=[[v[4 * i + j] * sc + (of if not j else 0) for j in range(4)] for i in range(n)], a=a, b=b, delta=delta, wrap=fl & 0xff00)

def piece(c, x0, x1):
    """the cubic of a curve between two frames that lie inside one of its own pieces"""
    t = c['t']; i = 0
    while i + 2 < len(t) and x0 >= t[i + 1] - 1e-6: i += 1
    k = c['k'][i]; w = t[i + 1] - t[i]; u = (x0 - t[i]) / w; d = (x1 - x0) / w
    return [k[0] + u * (k[1] + u * (k[2] + u * k[3])), d * (k[1] + u * (2 * k[2] + 3 * u * k[3])), d * d * (k[2] + 3 * u * k[3]), d * d * d * k[3]]

def motion(md, host, own):
    H, T = rests(host), rests(own); M = {n: matrix(H[n], T[n]) for n in T if n in H}; o = bytearray(md); f = fres.F(md); q = f.q; done = 0
    def put(b):
        o.extend(bytes(-len(o) % 8)); p = len(o); o.extend(b); return p
    for k, a in enumerate(f.dic(q(0x40))):
        s = q(0x38) + 0x60 * k; sb = q(s + 0x30); more = 0
        for z in range(U('<H', md, s + 0x58)[0]):
            r = sb + 0x28 * z; m = M.get(f.str(q(r))); fl, = U('<I', md, r + 0x18); nc = md[r + 0x1e]
            if not m or not fl & 32: continue
            base = q(r + 16); p = (12 if fl & 8 else 0) + (16 if fl & 16 else 0); t = U('<3f', md, base + p); cu = q(r + 8); C = [read(md, f, cu + 0x30 * c) if 16 <= U('<I', md, cu + 0x30 * c + 20)[0] < 28 else None for c in range(nc)]; X = [c for c in C if c]
            b = bytearray(md[base:base + 0x28]); P('<3f', b, p, *[sum(x * y for x, y in zip(w, t)) for w in m]); P('<Q', o, r + 16, put(b)); done += 1
            if not X: continue
            assert all(C[len(C) - len(X):]) and len({(c['a'], c['b'], c['wrap']) for c in X}) == 1, 'curves of one move that do not go together'
            by = {(c['to'] - 16) // 4: c for c in X}; tt = sorted({round(x, 6) for c in X for x in c['t']}); assert all(abs(c['t'][0] - tt[0]) < 1e-3 and abs(c['t'][-1] - tt[-1]) < 1e-3 for c in X), (a, 'curves of different length')
            part = {j: [piece(c, x, y) for x, y in zip(tt, tt[1:])] for j, c in by.items()}
            for j in part: v = part[j][-1]; part[j].append([sum(v), 0, 0, 0])
            new = []; flags = fl
            for i in range(3):
                if not any(abs(m[i][j]) > 1e-7 for j in by): continue
                ks = [[sum(m[i][j] * (part[j][n][e] if j in by else (t[j] if not e else 0)) for j in range(3)) for e in range(4)] for n in range(len(tt))]; c = X[0]
                new.append(struct.pack('<QQHHI5fI', put(struct.pack('<%df' % len(tt), *tt)), put(struct.pack('<%df' % (4 * len(tt)), *[x for v in ks for x in v])), c['wrap'], len(tt), 16 + 4 * i, c['a'], c['b'], 1., 0., sum(m[i][j] * by[j]['delta'] for j in by), 0)); flags |= 1 << 13 + i
            keep = nc - len(X); P('<Q', o, r + 8, put(md[cu:cu + 0x30 * keep] + b''.join(new))); P('<I', o, r + 0x18, flags); o[r + 0x1e] = keep + len(new); more += len(new) - len(X)
        P('<I', o, s + 0x50, U('<I', md, s + 0x50)[0] + more)
    return bytes(o), done
