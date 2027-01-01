"""wipe_model.py <Star Allies romfs> <Deluxe romfs> <out romfs> <wipe.bin> : the star that closes the picture when the ship is lost (Resident/SceneSwitchSfx/StageWipe) as a model for Deluxe, with its own shader, and
the numbers of its animations and its settings file for wipe.c: WipeOut 41 x 7, Bg 121 x 2, ColorArena 4 x 3 (the second dots' colours are not used there), the speed of the dots three times"""
import sys, os, struct
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, multi, port_scenery, fmaa, yam
from convert_whispy import pack

WIPE = 'Resident/SceneSwitchSfx/StageWipe'
ORDER = ('Star_Alpha', 'StarA_UvRotDeg', 'StarA_UvScale', 'StarB_UvRotDeg', 'StarB_UvScale', 'StarMask_UvRotDeg', 'StarMask_UvScale')
def curves(b, want):
    """one material animation: {parameter: [curve, ...]}"""
    U = struct.unpack_from; fmaa.b = b; st = lambda o: b[o + 2:o + 2 + U('<H', b, o)[0]].decode('latin1'); p = b.find(b'FMAA')
    while p >= 0:
        q = U('<9Q', b, p + 16)
        if st(q[0]) == want:
            m = U('<5Q', b, q[4]); n = U('<8H', b, q[4] + 40)[5]; R = {}
            for i in range(n): o = m[1] + 24 * i; at, k = U('<2H', b, o + 8); R[st(U('<Q', b, o)[0])] = [fmaa.curve(m[3] + 48 * (at + z))[5] for z in range(k)]
            return R
        p = b.find(b'FMAA', p + 4)
    raise SystemExit('no animation ' + want)
def main(S, D, O, to):
    d = fres.load(S + '\\gfx\\' + WIPE.replace('/', '\\') + '.bfres.cmp'); land = fres.load(D + r'\gfx\Step\Decoration\Log\Land\Land.bfres.cmp')
    _, M = multi.parts(d); (k, m), = M.items(); one = (k, [(x, m.bones[m.parent[i]] if m.parent[i] >= 0 else None, *m.srt(i)) for i, x in enumerate(m.bones)], [(m, i, m.bones[m.shape(i)['bone']]) for i in range(len(m.shapes))])
    x = port_scenery.build(land, [one], ('MLand', 'LogGround02M')); q = O + '\\gfx\\StarAllies\\' + WIPE.replace('/', '\\') + '.bfres.cmp'; os.makedirs(os.path.dirname(q), exist_ok=True); z = pack(x); open(q, 'wb').write(z)
    w, g, c = curves(d, 'WipeOut'), curves(d, 'Bg'), curves(d, 'ColorArena'); set_ = {}
    for r in yam.walk(open(S + r'\yaml\Resident\SceneSwitchSfx.bin', 'rb').read()): set_[str(r[0])] = r[-1]
    v = [w[n][0](t) for t in range(41) for n in ORDER] + [g[n][0](t) for t in range(121) for n in ('AnimTime', 'ScreenRotateDeg')] + [f(0) for n in ('BackColor', 'DotColor0', 'StarA_Color', 'StarB_Color') for f in c[n]]
    v += [set_['/StageWipe/bgInitSpeed'], set_['/StageWipe/bgNormalSpeed'], set_['/StageWipe/bgNormalInterpSpeed'] / 100]; assert len(v) == 544
    open(to, 'wb').write(struct.pack('<544f', *v)); print('  %s: %d bytes, %d packed; %d numbers' % (WIPE, len(x), len(z), len(v)))
if __name__ == '__main__': main(*sys.argv[1:5])
