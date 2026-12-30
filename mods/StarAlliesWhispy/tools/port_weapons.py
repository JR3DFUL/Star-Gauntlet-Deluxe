"""Star Allies' weapons of a boss, all in one Deluxe model file, and motion files with every animation under its own Star Allies name.

    python port_weapons.py <Star Allies romfs> <Deluxe romfs> <output romfs>

Models: one per weapon, named after it (AirBall, Apple, BurstFruit, BurstFruitVine ...). Animations: <weapon>_<animation>.
Curves, geometry, pictures and shaders are copied unchanged. Input and output are game data: keep them on this PC."""
import os
import sys
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import struct

import fres
import multi
import port_scenery
from convert_whispy import pack
from port_motion import curve_bytes
from port_whispy import Img, relocations

U, P = struct.unpack_from, struct.pack_into


def motions(dxd, sources):
    """sources: [(new name, Star Allies file, its animation name)] -> a Deluxe motion file"""
    f = fres.F(dxd); q = f.q; d0 = q(0x58); w = Img(dxd[:0xf0]); o = w.o; w.string(''); names = [x[0] for x in sources]; assert len(set(names)) == len(names)
    sk = w.room(0x50 * len(names)); shared = {}; lens = {}
    for i, (nm, sad, old) in enumerate(sources):
        g = fres.F(sad); sq = g.q; have = g.dic(sq(0x40)); s0 = sq(0x38)
        def data(p, n):
            if (id(sad), p, n) not in shared: shared[id(sad), p, n] = w.put(sad[p:p + n])
            return shared[id(sad), p, n]
        s, t = s0 + 0x60 * have.index(old), sk + 0x50 * i; assert sad[s:s + 4] == b'FSKA'; frames, curves, baked = U('<3I', sad, s + 0x4c); nb = U('<H', sad, s + 0x58)[0]; lens[nm] = frames
        P('<4sI', o, t, b'FSKA', U('<I', sad, s + 0x48)[0]); w.ptr(t + 8, w.string(nm)); w.ptr(t + 0x10, w.string('')); w.ptr(t + 0x20, w.put(sad[sq(s + 0x28):][:2 * nb])); ba = w.room(0x38 * nb); w.ptr(t + 0x28, ba)
        P('<IIIH', o, t + 0x40, frames, curves, baked, nb); sb = sq(s + 0x30); total = 0
        for b in range(nb):
            r, z = sb + 0x28 * b, ba + 0x38 * b; w.ptr(z, w.string(g.str(sq(r)))); flags, info = U('<QQ', sad, r + 0x18); P('<QQ', o, z + 0x28, flags, info); nc = flags >> 48 & 0xff; w.ptr(z + 0x10, data(sq(r + 16), 0x28))
            if not nc: continue
            cu = w.room(0x30 * nc); w.ptr(z + 8, cu); total += nc
            for c in range(nc): cs = sq(r + 8) + 0x30 * c; a, k = curve_bytes(sad, cs); o[cu + 0x30 * c + 16:cu + 0x30 * c + 48] = sad[cs + 16:cs + 48]; w.ptr(cu + 0x30 * c, data(sq(cs), a)); w.ptr(cu + 0x30 * c + 8, data(sq(cs + 8), k))
        assert total == curves, (nm, total, curves)
    w.ptr(0x20, w.string(f.str(q(0x20)))); w.ptr(0x58, sk); w.ptr(0x60, w.table(names)); w.ptr(0xd0, w.put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16)); P('<I', o, 0xd8, 0x20)
    c = next(p for p in range(0xda, 0xee, 2) if U('<H', dxd, p)[0] == len(f.dic(q(0x60)))); P('<H', o, c, len(names))
    w.room(0, 8); n = len(o); P('<I', o, 0x10, U('<Q', o, 0x20)[0] + 2); P('<H', o, 0x16, 0); o += relocations(w.ptrs, [(0, n)] + [(n, 0)] * 4, n); P('<II', o, 0x18, n, len(o)); return bytes(o), lens


if __name__ == '__main__':
    SA, DX, OUT = sys.argv[1:4]
    E = SA + r'\gfx\Step\Enemy\Whispywoods'
    W = {'Cherry': E + r'\Weapon\Cherry', 'CherryGold': E + r'\Weapon\CherryGold', 'BurstFruitBig': E + r'\Weapon\BurstFruitBig', 'AirBall': E + r'\Weapon\AirBall', 'Apple': E + r'\Weapon\Apple', 'BurstFruit': E + r'\Weapon\BurstFruit', 'DarkAirBall': E + r'\Weapon\DarkAirBall', 'Tear': E + r'\Weapon\Tear',
         'DropStar': SA + r'\gfx\Step\Weapon\BossCommon\DropStar', 'DropStarMini': SA + r'\gfx\Step\Weapon\BossCommon\DropStarMini'}
    from which import BOSS
    if BOSS == 'yggy': W['Blado'] = E + r'\Weapon\Blado'      # the saw blade only Yggy drops
    target, moves = [], []
    for name, path in W.items():
        d = fres.load(path + '.bfres.cmp'); f, parts = multi.parts(d)
        for k, p in parts.items():
            new = name + ('Vine' if k == 'TopLVine' else '')
            bones = [(b, p.bones[p.parent[i]] if p.parent[i] >= 0 else None, *p.srt(i)) for i, b in enumerate(p.bones)]
            shapes = [(p, i, p.bones[p.shape(i)['bone']]) for i in range(len(p.shapes)) if p.mats[p.shape(i)['mat']] != 'LightC']
            for i in range(len(p.shapes)):
                if p.mats[p.shape(i)['mat']] == 'LightC': print('  NOT CARRIED OVER: the glow of', new)      # see-through, drawn by a shader with one pass only
            target.append((new, bones, shapes))
        moves += [(name + '_' + a, d, a) for a in fres.info(d)['frames']]
    def out(p, r):
        os.makedirs(os.path.dirname(OUT + p), exist_ok=True); z = pack(r); open(OUT + p, 'wb').write(z); print('  %s: %d bytes' % (p, len(z)))
    out(r'\gfx\Step\Weapon\Whispy\Breath\Model.bfres.cmp', port_scenery.build(fres.load(DX + r'\gfx\Step\Decoration\Log\Land\Land.bfres.cmp'), target, ('MLand', 'LogGround02M')))
    m, n = motions(fres.load(DX + r'\gfx\Step\Weapon\Whispy\Breath\Motion.bfres.cmp'), moves); out(r'\gfx\Step\Weapon\Whispy\Breath\Motion.bfres.cmp', m); print('  weapon animations', n)
    # his own animations: first under the names Deluxe's start-up code asks for, then all of them under their own
    from port_motion import USE
    dx, sa = fres.load(DX + r'\gfx\Step\Chara\WhispyWoods\Motion.bfres.cmp'), fres.load(E + r'\Motion.bfres.cmp'); own = list(fres.info(sa)['frames']); asked = fres.info(dx)['frames']
    m, n = motions(dx, [(a, sa, USE[a]) for a in asked] + [('SA_' + a, sa, a) for a in own]); out(r'\gfx\Step\Chara\WhispyWoods\Motion.bfres.cmp', m); print('  his animations', len(own))
