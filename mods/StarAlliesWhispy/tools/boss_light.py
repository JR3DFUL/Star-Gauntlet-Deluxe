"""boss_light.py <light file of the room (bfres)> <its light animation, for the log only> <out light.bin> : a room's own light and the one a light animation leads to, for light.c with LIGHT_ANIMS.
Zones: the room's own, the one LightAnim01 leads to, the one LightAnim02 leads to (the room's own again, or a third), and the second once more (light.c reads four). In each Bg, land, chara: ambient (upper rgb, lower rgb, both times their strength), direct (rgb, strength, two angles, shadow)."""
import sys, struct, os, re; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import fres, cnd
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
def names(d, sets):
    """which light an animation leads to: LightAnim01.cnd names its second light set, or says that it is the room's own"""
    ends = [m for m, _ in sets[1:]] + [len(d)]; own = {}
    for (o, _), e in zip(sets, ends):
        m = re.search(rb'[A-Za-z0-9_]+\.cnd\0', d[o:e])
        if m: own[m.group()[:-5].decode()] = o
    return own
if __name__ == '__main__':
    src, name, out = sys.argv[1:4]; sets = main(src, name, out); d = fres.load(src); by = dict(sets); lights = [(o, L) for o, L in sets if '@ambientlightbg' in L]
    room = zone(next((L for _, L in lights if '@cubemap' in L), lights[0][1])); Z = [room]; own = names(d, sets)
    for k in (1, 2):
        a = by[own['LightAnim%02d' % k]]['@light2'] if 'LightAnim%02d' % k in own else None
        Z.append(zone(by[own[a['LightSetName']]]) if a and not a['UseDefaultLight'][0] and a['LightSetName'] in own else room)
    assert Z[1] != Z[0], 'the room has one light only'; Z.append(Z[1])
    for z in Z: print([round(x, 2) for x in z])
    open(out, 'wb').write(struct.pack('<156f', *sum(Z, [])))
