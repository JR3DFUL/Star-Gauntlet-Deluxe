"""Builds the scenery files of Star Allies' Whispy stage for Deluxe: python port_stage.py <Star Allies romfs> <Deluxe romfs> <output romfs>"""
import os
import re
import sys

import cnd
from which import W
import fres
import multi
from convert_whispy import pack
from port_scenery import build

SA, DX, OUT = sys.argv[1:4]; D = W['deco']; G = SA + r'\gfx\Step\Decoration' + '\\' + D; L = r'\gfx\Step\Decoration\Log'; ONE = (0x0f001001, (1, 1, 1, 0, 0, 0, 1, 0, 0, 0))
def save(p, d):
    z = pack(d); os.makedirs(os.path.dirname(OUT + p), exist_ok=True); open(OUT + p, 'wb').write(z); print('  wrote', p, len(d), 'bytes,', len(z), 'packed')

def land():
    f, M = multi.parts(fres.load(G + '\\%sLand\\Land.bfres.cmp' % D)); m = M['TopL']; tile = re.compile(r'Land\d{4}$'); shapes = []; used = {}
    def owner(i):
        while i >= 0 and not tile.match(m.bones[i]): assert not any(m.srt(i)[1][7:]) or not m.bones[i].startswith('_'), m.bones[i]; i = m.parent[i]
        return i
    for i, s in enumerate(m.shapes):
        x = m.shape(i); mat = m.mats[x['mat']]; b = x['bone']; t = owner(b)
        if t < 0: continue
        if t != b and m.bones[b].startswith('Hsg'): continue                       # ladder rungs with a place of their own: not in this stage
        n = 'M' + m.bones[t]; used.setdefault(n, m.srt(t)[1][7:]); shapes.append((m, i, n))
    def bones(p, L): return [(p, None, *ONE)] + [(n, p, 0x07001001, (1, 1, 1, 0, 0, 0, 1) + tuple(v)) for n, v in L]
    small = min(shapes, key=lambda s: s[0].shape(s[1])['vc']); T = [(p, bones(p, [(p + '0000', (0, 0, 0))]), [(*small[:2], p + '0000')]) for p in ('BLand', 'FLand')] + [('MLand', bones('MLand', sorted(used.items())), sorted(shapes, key=lambda s: s[2]))]
    save(L + r'\Land\Land.bfres.cmp', build(fres.load(DX + L + r'\Land\Land.bfres.cmp'), T, ('MLand', 'LogGround02M')))

def props():
    c = cnd.read(open(SA + '\\map\\Step\\Etc\\Arena\\%s.cndbin' % W['room'], 'rb').read(), False); names = sorted({v[3].split('/')[-1][:-5] for o in c['objects'] for v in o[3][0][1] if v[0] == 'FileName'})
    f, M = multi.parts(fres.load(G + '\\%sLand\\Parts.bfres.cmp' % D)); T = [(n, [(n, None, *M[n].srt(0))], [(M[n], i, n) for i in range(len(M[n].shapes))]) for n in names]
    save(L + r'\Land\Parts.bfres.cmp', build(fres.load(DX + L + r'\Land\Land.bfres.cmp'), T, ('MLand', 'LogGround02M')))

def background():
    d = fres.load(G + '\\%sBg\\%s.bfres.cmp' % (D, W['bg'])); f, B = multi.parts(d); b = next(iter(B.values())); f, M = multi.parts(fres.load(G + '\\%sBg\\Parts.bfres.cmp' % D)); bones, shapes = [('TopL', None, *b.srt(0))], []
    for i, n in enumerate(b.bones[1:], 1):
        k = re.sub(r'L\d+$', '', n)[len(D + 'Bg'):]; m = M[k]; bones += [('Sa' + n, b.bones[b.parent[i]], *b.srt(i)), (n + '_' + k, 'Sa' + n, *m.srt(0))]
        shapes += [(m, j, n + '_' + k) for j in range(len(m.shapes))]
    save(L + r'\Bg\Bg.bfres.cmp', build(fres.load(DX + L + r'\Bg\Bg.bfres.cmp'), [('TopL', bones, shapes)], ('TopL', BGMAT)))

if __name__ == '__main__':
    f, M = multi.parts(fres.load(DX + L + r'\Bg\Bg.bfres.cmp')); from port_scenery import infos, U; m = M['TopL']
    BGMAT = next(x for i, x in enumerate(m.mats) for r in [m.ma + 0xa8 * i] for I in [infos(f, m.d, f.q(r + 0x10), U('<H', m.d, r + 0x9a)[0])] if I['renderPass'][1] == ['opa'] and I.get('shadingModel', (0, ['']))[1] == ['pbr'] and m.d[r + 0x9c]); print('background material pattern:', BGMAT)
    for g in (land, props, background):
        if len(sys.argv) < 5 or g.__name__ in sys.argv[4:]: print(g.__name__); g()
