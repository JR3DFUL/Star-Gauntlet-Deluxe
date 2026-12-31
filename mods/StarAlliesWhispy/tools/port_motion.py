"""Ports Star Allies Whispy's skeletal animations to Deluxe's format 9.1.0, under the names Deluxe's Whispy fight asks for.

    python port_motion.py <Deluxe Motion.bfres.cmp> <Star Allies Motion.bfres.cmp> <output Motion.bfres.cmp>

Every curve is copied unchanged. The name list below only stands in until his Star Allies attacks are rebuilt in code.
Input and output are game data: keep them on this PC, never commit them.
"""
import struct
import sys

import fres
from convert_whispy import pack
from port_whispy import Img, relocations

U, P = struct.unpack_from, struct.pack_into
USE = {'Wait': 'Wait_L', 'WaitBig': 'Wait_R', 'WaitNoFace': 'WaitFaceHide', 'ShakeNoFace': 'WaitFaceHide', 'Appear': 'Appear', 'Menace': 'WaitSmile', 'Speech': 'Wait_L',
       'Grow': 'Growth', 'PreGrow': 'Growth', 'GrowOLD': 'Growth', 'Damage': 'Damage', 'DamageL': 'DamageBig', 'DamageBigL': 'DamageBig', 'Death': 'Death', 'DeathWait': 'DeathWait',
       'ShootStart': 'AirBallShortStart', 'ShootStartWait': 'AirBallShortLoop', 'ShootLoop': 'AirBallShortLoop', 'ShootEnd': 'AirBallShortLoop',
       'BigShoot': 'AirBall_L', 'BigShootStart': 'AirBallShortStart', 'BigShootStartWait': 'AirBallShortLoop', 'BigShootLoop': 'AirBall_L', 'BigShootEnd': 'AirBall_R',
       'FallApple': 'AppleFestivalStart', 'FallEnemyStart': 'AppleFallStart', 'FallEnemyWait': 'AppleFallLoop', 'FallEnemy': 'AppleFallLoop',
       'BigFallEnemyStart': 'AppleFestivalStart', 'BigFallEnemyWait': 'AppleFestival', 'BigFallEnemy': 'AppleFestival',
       'VacuumBigStart': 'VacuumStart', 'VacuumBig': 'VacuumLoop', 'VacuumBigEnd': 'VacuumEnd', 'Anemic': 'VacuumWornOutStart', 'AnemicEnd': 'VacuumWornOutEnd',
       'Catch': 'VacuumViteStart', 'Chewing': 'VacuumViteLoop', 'Vomit': 'VacuumSpit'}


def curve_bytes(d, c):
    """(frame table, key table) sizes of a curve record."""
    fl, n = U('<HH', d, c + 16); fsz = {0: 4, 1: 2, 2: 1}[fl & 3]; ksz = {0: 4, 1: 2, 2: 1}[fl >> 2 & 3]; el = {0: 4, 1: 2, 2: 1, 4: 1, 5: 1, 6: 1}[fl >> 4 & 7]
    return fsz * n, ksz * el * n


def port(dxd, sad):
    f, g = fres.F(dxd), fres.F(sad); q, sq = f.q, g.q; names = f.dic(q(0x60)); have = g.dic(sq(0x40)); s0 = sq(0x38); d0 = q(0x58)
    assert not set(names) - set(USE), 'no stand-in for %s' % sorted(set(names) - set(USE)); assert not set(USE.values()) - set(have), 'missing: %s' % sorted(set(USE.values()) - set(have))
    w = Img(dxd[:0xf0]); o = w.o; w.string(''); sk = w.room(0x50 * len(names)); shared = {}
    def data(p, n):                                           # frame and key tables are shared between animations as in the original
        if (p, n) not in shared: shared[p, n] = w.put(sad[p:p + n])
        return shared[p, n]
    for i, nm in enumerate(names):
        s, t = s0 + 0x60 * have.index(USE[nm]), sk + 0x50 * i; assert sad[s:s + 4] == b'FSKA'; frames, curves, baked = U('<3I', sad, s + 0x4c); nb = U('<H', sad, s + 0x58)[0]
        P('<4sI', o, t, b'FSKA', U('<I', sad, s + 0x48)[0]); w.ptr(t + 8, w.string(nm)); w.ptr(t + 0x10, w.string('')); w.ptr(t + 0x20, w.put(sad[sq(s + 0x28):][:2 * nb])); ba = w.room(0x38 * nb); w.ptr(t + 0x28, ba)
        P('<IIIH', o, t + 0x40, frames, curves, baked, nb); sb = sq(s + 0x30); total = 0
        for b in range(nb):
            r, z = sb + 0x28 * b, ba + 0x38 * b; w.ptr(z, w.string(g.str(sq(r)))); flags, info = U('<QQ', sad, r + 0x18); P('<QQ', o, z + 0x28, flags, info); nc = flags >> 48 & 0xff; w.ptr(z + 0x10, data(sq(r + 16), 0x28))
            if not nc: assert not sq(r + 8); continue
            cu = w.room(0x30 * nc); w.ptr(z + 8, cu); total += nc
            for c in range(nc): cs = sq(r + 8) + 0x30 * c; a, k = curve_bytes(sad, cs); o[cu + 0x30 * c + 16:cu + 0x30 * c + 48] = sad[cs + 16:cs + 48]; w.ptr(cu + 0x30 * c, data(sq(cs), a)); w.ptr(cu + 0x30 * c + 8, data(sq(cs + 8), k))
        assert total == curves, (nm, total, curves)
    w.ptr(0x20, w.string(f.str(q(0x20)))); w.ptr(0x58, sk); w.ptr(0x60, w.table(names)); w.ptr(0xd0, w.put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16)); P('<I', o, 0xd8, 0x20)
    w.room(0, 8); n = len(o); P('<I', o, 0x10, U('<Q', o, 0x20)[0] + 2); P('<H', o, 0x16, 0); o += relocations(w.ptrs, [(0, n)] + [(n, 0)] * 4, n); P('<II', o, 0x18, n, len(o)); return bytes(o)


if __name__ == '__main__':
    a, b = fres.load(sys.argv[1]), fres.load(sys.argv[2]); r = port(a, b); z = pack(r); open(sys.argv[3], 'wb').write(z); print('written: %d animations, %d bytes unpacked (Deluxe: %d), %d packed' % (len(USE), len(r), len(a), len(z)))
