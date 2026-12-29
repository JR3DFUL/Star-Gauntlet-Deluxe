"""The light around Star Allies' drop stars. In both games it is a small shape whose material is a point light, not a picture. Deluxe's own spit star has the
same material, so this takes that file, sets the values of Star Allies' DropStar (radius, strength, colour, place) and makes the star's body empty.

    python port_star_glow.py <Star Allies romfs> <Deluxe romfs> <output romfs>        -> gfx/Step/Weapon/StarGlow/Model.bfres.cmp

Input and output are game data: keep them on this PC."""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fres, multi
from port_motion import pack
U = struct.unpack_from
SA, DX, OUT = sys.argv[1:4]
s = fres.load(SA + r'\gfx\Step\Weapon\BossCommon\DropStar.bfres.cmp'); sf, sp = multi.parts(s); sm = sp['TopL']; a = sm.ma + 0xb8 * sm.mats.index('LightC')
assert sf.dic(sf.q(a + 0x60)) == ['radius', 'intensity', 'color'] and U('<H', s, a + 0xae)[0] == 20
want = s[sf.q(a + 0x68):][:20]; place = sm.srt(sm.bones.index('Light'))[1][7:10]
d = bytearray(fres.load(DX + r'\gfx\Step\Weapon\Normal\Star.bfres.cmp')); df, dp = multi.parts(bytes(d)); m = dp['TopL']; b = m.ma + 0xa8 * m.mats.index('Light1')
assert df.dic(df.q(b + 0x58)) == ['Radius', 'Intensity', 'Color'] and U('<H', d, b + 0xa2)[0] == 20
was = U('<5f', d, df.q(b + 0x60)); d[df.q(b + 0x60):df.q(b + 0x60) + 20] = want
i = m.shapes.index('ShineM__StarC'); off, prim, fmt, cnt, first = m.shape(i)['mesh']; assert (prim, fmt, first) == (3, 1, 0); p = m.pool + int(off, 16); assert max(U('<%dH' % cnt, d, p)) < m.shape(i)['vc']; d[p:p + 2 * cnt] = bytes(2 * cnt)
k = m.bones.index('Light'); at = m.bo + 96 * k + (df.q and 0); old = struct.pack('<3f', *m.srt(k)[1][7:10]); q = bytes(d).find(old, at, at + 96); assert q > 0; struct.pack_into('<3f', d, q, *place)
c = bytes(d); f2, p2 = multi.parts(c); assert p2['TopL'].srt(k)[1][7:10] == place
o = OUT + r'\gfx\Step\Weapon\StarGlow'; os.makedirs(o, exist_ok=True); z = pack(c); open(o + r'\Model.bfres.cmp', 'wb').write(z)
print('  star light: radius, strength, colour', [round(v, 3) for v in U('<5f', want)], 'instead of', [round(v, 3) for v in was], 'at', place, len(z), 'bytes')
