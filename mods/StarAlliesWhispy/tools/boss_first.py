"""boss_first.py <boss> <Star Allies romfs> <out file> : what a material's numbers and colours are before a script changes them (scripts ask for them), out of the models themselves.
Records: model file 96, material 32, value 32, three numbers. Output is game data: keep it on this PC."""
import sys, os, struct
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, multi
from bosses import BOSS
U = struct.unpack_from
def main(boss, S, out):
    o = bytearray(); b = BOSS[boss]
    for path in dict.fromkeys(list(b['skin']) + b['rigid'] + (['Common/Hero/ElementColor'] if boss.startswith('void') else [])):      # the last: colours of the elements, for the ship's shots (Hero.ColorManager 1fc4a0)
        f, P = multi.parts(fres.load(S + '\\gfx\\' + path.replace('/', '\\') + '.bfres.cmp')); seen = set()
        for m in P.values():
            d = m.d
            for i, mat in enumerate(m.mats):
                r = m.ma + 0xb8 * i
                if not f.q(r + 0x60): continue
                N = f.dic(f.q(r + 0x60)); t = f.q(r + 0x58); src = f.q(r + 0x68)
                for k, n in enumerate(N):
                    ty, z, at = U('<BBH', d, t + 0x20 * k + 0x10)
                    if (mat, n) in seen or n == 'colorAnimColor': continue
                    seen.add((mat, n)); v = list(U('<%df' % min(3, z // 4), d, src + at)); o += struct.pack('<96s32s32s3f', path.encode(), mat.encode(), n.encode(), *(v + [0, 0, 0])[:3])
    open(out, 'wb').write(o); print(len(o) // 172, 'values')
if __name__ == '__main__': main(*sys.argv[1:4])
