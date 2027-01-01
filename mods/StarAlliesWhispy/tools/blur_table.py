"""blur_table.py <Star Allies romfs> <out blur_table.h> : the blurs of Star Allies by their names (gfx/Step/Rendering/RadialBlur): how far it pulls (SampleDist, 0 to 2: sa 1622e4) and how much of the large picture is seen (LargeImageAlpha), one number a step.
Made from the player's own files at the build; the header is not for the repo"""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.append(os.path.join(sys.path[0], '..', 'mer', 'tools'))
S, out = sys.argv[1:3]; sys.argv = ['x']; import fres, fmaa
U = struct.unpack_from; b = fres.load(os.path.join(S, 'gfx', 'Step', 'Rendering', 'RadialBlur.bfres.cmp')); f = fres.F(b); q = f.q; fmaa.b = b; T = []
for i, n in enumerate(f.dic(q(0x50))):
    t = q(0x48) + 0x78 * i; frames = U('<I', b, t + 0x68)[0]; a = q(t + 0x30); v = {}
    for k in range(U('<H', b, a + 0x32)[0]):
        u = q(a + 8) + 0x18 * k; bc, fc = U('<HH', b, u + 8); assert fc == 1; v[f.str(q(u))] = fmaa.curve(q(a + 0x18) + 0x30 * bc)[5]
    assert set(v) == {'SampleDist', 'LargeImageAlpha'} and frames <= 400, n; T.append((n, frames, [max(0, min(2, v['SampleDist'](x))) for x in range(frames)], [max(0, min(1, v['LargeImageAlpha'](x))) for x in range(frames)]))
s = ''.join('static const f32 blur_d%d[] = {%s}, blur_l%d[] = {%s};\n' % (i, ', '.join('%.4ff' % x for x in d), i, ', '.join('%.4ff' % x for x in l)) for i, (n, fr, d, l) in enumerate(T))
open(out, 'w', newline='\n').write(s + 'static const struct { const char *name; int n; const f32 *dist, *large; } BLURS[] = {%s};\n#define NBLUR %d\n' % (', '.join('{"%s", %d, blur_d%d, blur_l%d}' % (n, fr, i, i) for i, (n, fr, _, _) in enumerate(T)), len(T)))
print('blurs:', ', '.join('%s %d steps, at most %.3f' % (n, fr, max(d)) for n, fr, d, _ in T))
