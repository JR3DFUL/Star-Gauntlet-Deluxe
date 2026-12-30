"""sa_curves.py <out folder> : three movements of Star Allies as lists of numbers for the mod's source: Whispy's dark glow, the blur, the size of the burst fruit"""
import sys; O = sys.argv[1] + '/'; sys.argv = ['x']
import places, fres, fmaa, fska
S = places.SA + '\\gfx\\Step\\'
fmaa.b = fres.load(S + r'Enemy\Whispywoods\Motion.bfres.cmp'); a, z = fmaa.curve(0x156598), fmaa.curve(0x157218); f = lambda c, n: ', '.join('%.4ff' % max(0, min(1, c[5](t))) for t in range(n + 1))
open(O + 'aura_curve.h', 'w', newline='\n').write('/* Star Allies: gfx/Step/Enemy/Whispywoods/Motion, material animations Angry and DarkAuraDisappear, value DarkAuraSwitch of LeafBig, LeafSmall, LeafStar, core and WoodRotation */\nstatic const f32 aura_on[101] = {%s};\nstatic const f32 aura_off[%d] = {%s};\n' % (f(a, 100), int(z[3]) + 1, f(z, int(z[3]))))
fmaa.b = fres.load(S + r'Rendering\RadialBlur.bfres.cmp'); c = fmaa.curve(0xec0)
open(O + 'blur_curve.h', 'w', newline='\n').write('#define BLUR_N 150\nstatic const f32 blur_curve[BLUR_N] = {%s};\n' % ', '.join('%.4ff' % c[5](t) for t in range(150)))
fr, B = fska.read(S + r'Enemy\Whispywoods\Weapon\BurstFruit.bfres.cmp')['PreExplosion']; c = [x for x in B['ScaleL'][2] if x[1] == 4][0]
open(O + 'fruit_curve.h', 'w', newline='\n').write('/* Star Allies: gfx/Step/Enemy/Whispywoods/Weapon/BurstFruit(Big), animation PreExplosion, size of bone ScaleL; his script turns it into the warning colour */\nstatic const f32 fruit_scale[96] = {%s};\n' % ', '.join('%.5ff' % c[5](t) for t in range(96)))
