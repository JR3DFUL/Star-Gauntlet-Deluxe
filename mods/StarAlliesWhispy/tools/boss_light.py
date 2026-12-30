"""boss_light.py <light file of the room (bfres)> <its light animation, for the log only> <out light.bin> : a room's own light and the one a light animation leads to, for light.c with LIGHT_ANIMS.
Zones: the room's own, the second set, and both once more (light.c reads four). In each Bg, land, chara: ambient (upper rgb, lower rgb, both times their strength), direct (rgb, strength, two angles, shadow)."""
import sys, struct, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import fres, cnd
def main(src, name, out):
    d = fres.load(src); val = lambda v: [x / 255 for x in v[3]] if v[1] == 'Color4' else struct.unpack('<f', v[3])[0] if v[1] == 'Float' else v[3]; sets = []; i = 0
    while (i := d.find(b'XBIN', i)) >= 0:
        try: s = cnd.read(d[i:], False)
        except Exception as e: s = None
        if s: sets.append((i, {x[0].lower(): {v[0]: val(v) for _, V in x[3] for v in V} for k in ('sections', 'objects') for x in s[k] if x[0]}))
        i += 4
    for o, L in sets: print(hex(o), sorted(L)[:12])
    return sets
def zone(L):
    o = []
    for g in ('bg', 'land', 'general'):
        a, r = L['@ambientlight' + g], L['@directionallight' + g]; h = a['UseHemisphereColor'][0]
        for c in ('Upper', 'Lower') if h else ('', ''): o += [x * a['Intensity' + c] for x in a['Color' + c][:3]]
        o += r['Color'][:3] + [r['Intensity'], r['RotH'], r['RotV'], r['ShadowAlpha']]
    return o
if __name__ == '__main__':
    Z = [zone(L) for _, L in main(*sys.argv[1:4]) if '@ambientlightbg' in L][:2]; assert len(Z) == 2, 'the room has one light only'
    for z in Z: print([round(x, 2) for x in z])
    open(sys.argv[3], 'wb').write(struct.pack('<156f', *(Z[0] + Z[1]) * 2))
