"""port_meshlights.py <Star Allies romfs> <mod romfs> : the lights that are built into Star Allies' scenery models (a ball with the shading model 'pointLight': its settings are radius, color, intensity) as
point lights of the room file, which Deluxe has in the same form (PointLight: Translate, Radius, Color, Intensity). Run after port_room_sa.py and port_stage.py, which leaves those balls out."""
import sys, os, struct, math; H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H]
import cnd, fres, multi; from which import W; from port_scenery import infos
U = struct.unpack_from
def is_light(m, i):
    """is this shape of the model such a ball?"""
    x = m.shape(i)['mat']; r = m.ma + 0xb8 * x; f = m.f if hasattr(m, 'f') else fres.F(m.d); return infos(f, m.d, f.q(r + 0x18), U('<H', m.d, r + 0xa6)[0]).get('shadingModel', (0, ['']))[1] == ['pointLight']
def rot(a): (a, b, c) = a; x, y, z, X, Y, Z = *map(math.cos, (a, b, c)), *map(math.sin, (a, b, c)); return [[y * z, X * Y * z - x * Z, x * Y * z + X * Z], [y * Z, X * Y * Z + x * z, x * Y * Z - X * z], [-Y, X * y, x * y]]
def quat(x, y, z, w): return [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
def mk(s, r, t): return [[r[i][j] * s[j] for j in range(3)] + [t[i]] for i in range(3)]
def mul(a, b): return [[sum(a[i][k] * b[k][j] for k in range(3)) + (a[i][3] if j == 3 else 0) for j in range(4)] for i in range(3)]
def bones(m):
    f = fres.F(m.d); eul = U('<I', m.d, m.sk + 0x48 if not f.new else m.sk + 4)[0] >> 12 & 7; L = []
    for i in range(len(m.bones)): v = m.srt(i)[1]; a = mk(v[:3], rot(v[3:6]) if eul == 1 else quat(*v[3:7]), v[7:10]); L.append(mul(L[m.parent[i]], a) if m.parent[i] >= 0 else a)
    return L
def lights(m, at):
    f = fres.F(m.d); B = None; R = []
    for i in range(len(m.shapes)):
        if not is_light(m, i): continue
        B = B or bones(m); x = m.shape(i); r = m.ma + 0xb8 * x['mat']; N = f.dic(f.q(r + 0x60)); t = f.q(r + 0x58); src = f.q(r + 0x68); v = {}
        for k, n in enumerate(N): ty, z, o = U('<BBH', m.d, t + 0x20 * k + 0x10); v[n] = U('<%df' % (z // 4), m.d, src + o)
        w = mul(at, B[x['bone']]); size = math.sqrt(sum(w[k][0] ** 2 for k in range(3))); R.append(([w[k][3] for k in range(3)], v['radius'][0], v['color'][:3], v['intensity'][0], size))
    return R
def main(S, O):
    A = S + '\\map\\Step\\Etc\\Arena\\'; G = S + '\\gfx\\Step\\Decoration\\' + W['deco'] + '\\' + W['deco']; s = cnd.read(open(A + W['room'] + '.cndbin', 'rb').read(), False); X0, Y0 = W['at']; R = []; I = [[1, 0, 0], [0, 1, 0], [0, 0, 1]]
    f, M = multi.parts(fres.load(G + 'Land\\Parts.bfres.cmp'))
    for o in s['objects']:
        V = {v[0]: v[3] for _, D in o[3] for v in D}
        if 'FileName' in V: R += lights(M[V['FileName'].split('/')[-1][:-5]], mk(U('<3f', V['Scale']), rot([math.radians(a) for a in U('<3f', V['Rotate'])]), U('<3f', V['Translate'])))
    f, M = multi.parts(fres.load(G + 'Bg\\Parts.bfres.cmp')); f, B = multi.parts(fres.load(G + 'Bg\\' + W['bg'] + '.bfres.cmp')); b = next(iter(B.values())); P = bones(b); import re
    for i, n in enumerate(b.bones):
        if n.startswith(W['deco'] + 'Bg'): R += lights(M[re.sub(r'L\d+[a-z]?(_\d+)?$', '', n)[len(W['deco'] + 'Bg'):]], mul(mk((1, 1, 1), I, W['bgpos']), P[i]))
    for n, at in W.get('lamps', ()):      # in a thing his scripts put into the room, which stands still in this fight
        for m in multi.parts(fres.load(S + '\\gfx\\' + n + '.bfres.cmp'))[1].values(): R += lights(m, mk((1, 1, 1), I, at))
    t = next(o for o in cnd.read(open(A + 'Boss19.cndbin', 'rb').read(), False)['objects'] if o[1] == 'PointLight'); out = O + r'\map\Step\Other\Arena\Boss01.cndbin'; c = cnd.read(open(out, 'rb').read(), True)
    for (x, y, z), r, col, k, size in R:
        v = {'Translate': struct.pack('<3f', x - X0, y - Y0, z), 'Radius': struct.pack('<f', r), 'Color': bytes(min(255, max(0, round(q * 255))) for q in col) + b'\xff', 'Intensity': struct.pack('<f', k)}
        c['objects'].append(['', t[1], t[2], [['Basic', [[q[0], q[1], q[2], v.get(q[0], q[3])] for q in t[3][0][1]]]]])
    open(out, 'wb').write(cnd.write(c)); print('lights out of the scenery models:', len(R), [([round(q, 1) for q in a[0]], a[1], round(a[4], 2)) for a in R[:4]])
if __name__ == '__main__': main(*sys.argv[1:3])
