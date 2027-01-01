"""Builds the scenery files of Star Allies' Whispy stage for Deluxe: python port_stage.py <Star Allies romfs> <Deluxe romfs> <output romfs>"""
import math
import os
import re
import sys
import zlib

import cnd
from which import W
from port_meshlights import is_light      # those become lights of the room file
import fres
import multi
import port_moves
from convert_whispy import pack
from port_scenery import build

SA, DX, OUT = sys.argv[1:4]; D = W['deco']; G = SA + r'\gfx\Step\Decoration' + '\\' + D; L = r'\gfx\Step\Decoration\Log'; ONE = (0x0f001001, (1, 1, 1, 0, 0, 0, 1, 0, 0, 0))
def save(p, d):
    z = pack(d); os.makedirs(os.path.dirname(OUT + p), exist_ok=True); open(OUT + p, 'wb').write(z); print('  wrote', p, len(d), 'bytes,', len(z), 'packed')

def land():
    if not os.path.exists(G + '\\%sLand\\Land.bfres.cmp' % D):      # a room without ground pieces (the altar is one prop): the smallest piece there is, so that the file has its three models; no cell asks for them
        f, M = multi.parts(fres.load(G + '\\%sLand\\Parts.bfres.cmp' % D)); m, i = min(((m, i) for k, m in M.items() if k in W.get('pose', M) for i in range(len(m.shapes)) if not is_light(m, i)), key=lambda s: s[0].shape(s[1])['vc'])
        save(L + r'\Land\Land.bfres.cmp', build(fres.load(DX + L + r'\Land\Land.bfres.cmp'), [(p, [(p, None, *ONE), (p + '0000', p, 0x07001001, (1, 1, 1, 0, 0, 0, 1, 0, 0, 0))], [(m, i, p + '0000')]) for p in ('BLand', 'FLand', 'MLand')], ('MLand', 'LogGround02M'))); return
    f, M = multi.parts(fres.load(G + '\\%sLand\\Land.bfres.cmp' % D)); m = M['TopL']; tile = re.compile(r'Land\d{4}$'); shapes = []; used = {}
    def owner(i):
        while i >= 0 and not tile.match(m.bones[i]): assert not any(m.srt(i)[1][7:]) or not m.bones[i].startswith('_'), m.bones[i]; i = m.parent[i]
        return i
    for i, s in enumerate(m.shapes):
        x = m.shape(i); mat = m.mats[x['mat']]; b = x['bone']; t = owner(b)
        if t < 0 or is_light(m, i): continue
        if t != b and m.bones[b].startswith('Hsg'): continue                       # ladder rungs with a place of their own: not in this stage
        n = 'M' + m.bones[t]; used.setdefault(n, m.srt(t)[1][7:]); shapes.append((m, i, n))
    def bones(p, L): return [(p, None, *ONE)] + [(n, p, 0x07001001, (1, 1, 1, 0, 0, 0, 1) + tuple(v)) for n, v in L]
    small = min(shapes, key=lambda s: s[0].shape(s[1])['vc']); T = [(p, bones(p, [(p + '0000', (0, 0, 0))]), [(*small[:2], p + '0000')]) for p in ('BLand', 'FLand')] + [('MLand', bones('MLand', sorted(used.items())), sorted(shapes, key=lambda s: s[2]))]
    save(L + r'\Land\Land.bfres.cmp', build(fres.load(DX + L + r'\Land\Land.bfres.cmp'), T, ('MLand', 'LogGround02M')))

def props():
    c = cnd.read(open(SA + '\\map\\Step\\%s.cndbin' % W.get('scene', 'Etc\\Arena\\' + W['room']), 'rb').read(), False); names = sorted({v[3].split('/')[-1][:-5] for o in c['objects'] for v in o[3][0][1] if v[0] == 'FileName'})
    f, M = multi.parts(fres.load(G + '\\%sLand\\Parts.bfres.cmp' % D)); T = []; A = []
    for n in names:
        m = M[n]; a = n + '__Main'; sk, ma = (port_moves.frames(m.d, a, k) for k in ('bones', 'mats'))      # the game starts the one of this name by itself, as Star Allies does
        if sk or ma: total = math.lcm(sk or ma, ma or sk); print('  moves:', a, sk, ma, 'together', total); A.append((a, total, [(m.d, a, {b: b for b in m.bones})] if sk else [], [(m.d, a, {x: x for x in m.mats}, 0)] if ma else []))
        if len(m.bones) == 1: T.append((n, [(n, None, *m.srt(0))], [(m, i, n) for i in range(len(m.shapes)) if not is_light(m, i)])); continue
        import boss_bones; w = W.get('pose', {}).get(n); at = boss_bones.pose(SA, 'Step/Decoration/%s/%sLand/Parts' % (D, D), n, *w) if w else {}
        T.append((n, [(b, m.bones[m.parent[i]] if m.parent[i] >= 0 else None, m.srt(i)[0], at.get(b, m.srt(i)[1])) for i, b in enumerate(m.bones)], [(m, i, m.bones[m.shape(i)['bone']]) for i in range(len(m.shapes)) if not is_light(m, i)]))
    save(L + r'\Land\Parts.bfres.cmp', build(fres.load(DX + L + r'\Land\Land.bfres.cmp'), T, ('MLand', 'LogGround02M'), anims=A))

def line(m, j):
    L = []
    while j > 0: L.append(j); j = m.parent[j]
    return L

def background():
    d = fres.load(G + '\\%sBg\\%s.bfres.cmp' % (D, W['bg'])); f, B = multi.parts(d); b = next(iter(B.values())); f, M = multi.parts(fres.load(G + '\\%sBg\\Parts.bfres.cmp' % D)); bones, shapes = [('TopL', None, *b.srt(0))], []; Sk, Ma, long = [], [], []
    other = [n for n in b.bones[1:] if not n.startswith(D + 'Bg')]
    up = set()                                                # a place without a picture that carries one with a picture stays
    for i, n in enumerate(b.bones):
        if i and n not in other:
            j = b.parent[i]
            while j > 0: up.add(b.bones[j]); j = b.parent[j]
    other = [n for n in other if n not in up]
    if other: print('  places in the background without a picture (left out):', len(other), other[:3])
    for i, n in enumerate(b.bones[1:], 1):
        if n in other: continue
        above = b.bones[b.parent[i]]; above = above if b.parent[i] == 0 or not above.startswith(D + 'Bg') else 'Sa' + above
        if not n.startswith(D + 'Bg'): bones.append((n, above, *b.srt(i))); continue
        k = re.sub(r'L\d+[a-z]?(_\d+)?$', '', n)[len(D + 'Bg'):]; m = M[k]; bones += [('Sa' + n, above, *b.srt(i)), (n + '_' + k, 'Sa' + n, *m.srt(0))]
        a = k + '__Main'; sk, ma = (port_moves.frames(m.d, a, x) if x != 'bones' or len(m.bones) > 1 else 0 for x in ('bones', 'mats')); long += [x for x in (sk, ma) if x]; at = {0: n + '_' + k}; own = ()
        if sk:                                                # bones of its own that move: they and what they hang on stay bones here
            for j in sorted({y for z in range(len(m.shapes)) if not is_light(m, z) for y in line(m, m.shape(z)['bone'])}): at[j] = at[0] + '_' + m.bones[j]; bones.append((at[j], at[m.parent[j]], *m.srt(j)))
            Sk.append((m.d, a, {m.bones[j]: x for j, x in at.items() if j}))
        if ma: own = (n + '_',); Ma.append((m.d, a, {x: own[0] + x for x in m.mats}, zlib.crc32(n.encode()) % ma))      # every piece with numbers that move has materials of its own: in Star Allies each starts at a frame of its own
        shapes += [(m, j, at.get(m.shape(j)['bone'], at[0]), *own) for j in range(len(m.shapes)) if not is_light(m, j)]
    whole = math.lcm(*long) if long else 0
    if whole: print('  moves:', len(Sk), 'with bones,', len(Ma), 'with materials,', whole, 'frames')
    save(L + r'\Bg\Bg.bfres.cmp', build(fres.load(DX + L + r'\Bg\Bg.bfres.cmp'), [('TopL', bones, shapes)], ('TopL', BGMAT), anims=[('Main', whole, Sk, Ma)] if whole else ()))

if __name__ == '__main__':
    f, M = multi.parts(fres.load(DX + L + r'\Bg\Bg.bfres.cmp')); from port_scenery import infos, U; m = M['TopL']
    BGMAT = next(x for i, x in enumerate(m.mats) for r in [m.ma + 0xa8 * i] for I in [infos(f, m.d, f.q(r + 0x10), U('<H', m.d, r + 0x9a)[0])] if I['renderPass'][1] == ['opa'] and I.get('shadingModel', (0, ['']))[1] == ['pbr'] and m.d[r + 0x9c]); print('background material pattern:', BGMAT)
    for g in (land, props, background):
        if len(sys.argv) < 5 or g.__name__ in sys.argv[4:]: print(g.__name__); g()
