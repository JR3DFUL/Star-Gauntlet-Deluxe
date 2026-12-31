"""Star Allies' lights of the Whispy arena, for the change when he gets angry -> fight\\light.bin (floats; the mod reads it).
Zones Default, Default1, Default6, Default5; in each Bg, land, chara: ambient (upper rgb, lower rgb, both times their strength), direct (rgb, strength, two angles, shadow)."""
import sys, struct; OUT = sys.argv[1]; sys.argv = ['x']; exec(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__)) + '/lightset.py').read().split('b = open')[0])
d = fres.load(__import__('places').SA + r'\gfx\Step\Decoration\Grass\GrassLight\LightBoss.bfres.cmp'); s = cnd.read(d[d.find(b'XBIN'):], False)
val = lambda v: [x / 255 for x in v[3]] if v[1] == 'Color4' else struct.unpack('<f', v[3])[0] if v[1] == 'Float' else v[3]
L = {x[0].lower(): {v[0]: val(v) for _, V in x[3] for v in V} for x in s['objects'] if x[0]}; out = []
for z in ('default', 'default1', 'default6', 'default5'):
    for g in ('bg', 'land', 'chara'):
        a, r = L['%sambient_%s' % (g, z)], L['%sdirect_%s' % (g, z)]; h = a['UseHemisphereColor'][0]
        for c in ('Upper', 'Lower') if h else ('', ''): out += [x * a['Intensity' + c] for x in a['Color' + c][:3]]
        out += r['Color'][:3] + [r['Intensity'], r['RotH'], r['RotV'], r['ShadowAlpha']]
for k in ('01', '02', '03'):
    for g in ('bg', 'land', 'chara'):
        for t in ('ambient', 'direct'):
            x = L['%s%s_tgr%s' % (g, t, k)]; print(k, g + t, x['LightName'], struct.unpack('<i', x['TotalFrame'])[0], x['EndSignal']) if g == 'bg' else None
open(OUT, 'wb').write(struct.pack('<%df' % len(out), *out)); print(len(out), 'numbers')
