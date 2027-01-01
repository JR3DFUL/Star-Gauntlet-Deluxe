"""Star Allies' Whispy arena as a Deluxe room: python port_room.py <Star Allies romfs> <Deluxe romfs> <output romfs>

The arena is what the locked camera shows there: 21 tiles around the point 8 tiles in front of him (x 106); walls just outside it.
There is no wall in front of him: in Star Allies the heroes walk past his roots;
the ground 2 tiles lower than in Star Allies (Deluxe's boss rooms have 4 rows of ground)."""
import os
import struct
import sys

import cnd
from which import W as WHICH
import fres
import room
import texs
from convert_whispy import pack

U = struct.unpack_from
SA, DX, OUT = sys.argv[1:4]
G = SA + r'\gfx\Step\Decoration' + '\\' + WHICH['deco']
L = r'\gfx\Step\Decoration\Log'
(X0, Y0), (W, H) = WHICH['at'], WHICH.get('size', (32, 16))
MARGIN = 14                                                  # props this far outside the room are still kept
UP = '../'


def out(p, d):
    os.makedirs(os.path.dirname(OUT + p), exist_ok=True)
    open(OUT + p, 'wb').write(d)


def fl(*v): return struct.pack('<%df' % len(v), *v)


def value(c, name, key):
    return next(v for a in ('sections', 'objects') for x in c[a] if x[0] == name for _, V in x[3] for v in V if v[0] == key)


def the_room():
    sb = open(SA + '\\map\\Step\\Etc\\Arena\\%s.dat' % WHICH['room'], 'rb').read()
    p = r'\map\Step\Other\Arena\Boss01'
    r = room.read(open(DX + p + '.bin', 'rb').read())
    g = U('<I', sb, 0x20)[0] + 4; w, h = U('<2I', sb, g); k = U('<I', sb, U('<I', sb, 0x28)[0] + 8)[0] + 8      # the grid of solid ground, and the middle layer of ground pieces
    assert WHICH['room'] != 'Boss01' or (w, h, g, k) == (127, 22, 0x1648, 0x4268)
    solid, tile = [], []
    for y in range(H):
        for x in range(W):
            i = (Y0 + y) * w + min(X0 + x, w - 1)
            a, _, kind, _ = sb[g + 8 + 4 * i:][:4]
            n, = U('<H', sb, k + 4 * i)
            wall = x < 4 or x >= W - 4
            solid.append(1 if wall and not kind else kind | a << 8)
            tile.append(0xff00ffff if n == 0xffff else 0xff110000 | n)
    none = [0xff00ffff] * (W * H)
    r.update(size=(W, H), solid=solid, layers=[none, tile, none], e=[0xffff] * (W * H))
    r['boss'] = [1, 1, 0, 0, -1, 0, WHICH['boss'][0] - 16 * X0, WHICH['boss'][1] - 16 * Y0, 0]
    r['points'] = [[5, WHICH['start'][0] - 16 * X0, WHICH['start'][1] - 16 * Y0] + [0] * 13]
    d = room.write(r)
    out(p + '.bin', d)
    assert room.read(d)['layers'][1] == tile

    s = cnd.read(open(SA + '\\map\\Step\\%s.cndbin' % WHICH.get('scene', 'Etc\\Arena\\' + WHICH['room']), 'rb').read(), False)
    c = cnd.read(open(DX + p + '.cndbin', 'rb').read(), True)

    def put(n, k, v): value(c, n, k)[3] = v
    objs = []
    for o in s['objects']:
        V = {v[0]: v for v in o[3][0][1]}
        if o[1] in ('PointLight', 'TubeLight'):      # both kinds are the same in the two games (Deluxe's DarknessRadiusFactor is not read by its code)
            x, y, z = U('<3f', V['Translate'][3]); V['Translate'][3] = fl(x - X0, y - Y0, z); objs.append([o[0], o[1], o[2], [['Basic', o[3][0][1]]]]); continue
        if 'FileName' not in V: continue      # fires: effects, not models (boss table: 'fires')
        x, y, z = U('<3f', V['Translate'][3])
        if not X0 - MARGIN <= x <= X0 + W + MARGIN:
            continue
        V['Translate'][3] = fl(x - X0, y - Y0, z)
        V['FileName'][3] = UP * 3 + 'Graphics/Step/Decoration/Log/Land/NW4F/Parts/' + V['FileName'][3].split('/')[-1]
        objs.append([o[0], o[1], o[2], [['Basic', o[3][0][1]]]])
    c['objects'] = objs
    put('@BgPosition', 'Translate', fl(WHICH['bgpos'][0] - X0, WHICH['bgpos'][1] - Y0, WHICH['bgpos'][2]))
    # Star Allies: place = its place in the room file + (1 - rate) * camera, and the rate is 1 there: the background stands still in the world.
    # Deluxe adds the camera's centre to Translate and takes rate * (camera's way) off again: with the rates 0 the whole background hangs on the camera.
    # Rate 1 both ways is "stands still"; fight/bg_place.h reads it as exactly that (Deluxe's own sum would leave half the view's size in it, which changes with the zoom)
    put('@BgPosition', 'BgRotate', fl(0, 0, 0))
    put('@BgPosition', 'CameraMoveRateH', fl(1, 0, 0))
    put('@BgPosition', 'CameraMoveRateV', fl(0, 1, 0))
    put('@VolumetricFogParam', 'Enabled', bytes(4))
    # the patches of light between the leaves: "Komorebi" there, "ShadowFilter" here
    pat = {v[0]: v[3] for x in cnd.read(open(SA + r'\param\Step\Rendering\Komorebi.cndbin', 'rb').read(), False)['objects'] for _, V in x[3] for v in V}
    if not pat:
        pat = {v[0]: v[3] for x in cnd.read(open(SA + r'\param\Step\Rendering\Komorebi.cndbin', 'rb').read(), False)['sections'] for _, V in x[3] for v in V}
    cx, cy, cz = U('<3f', value(s, '@Komorebi', 'KomorebiCenter')[3])
    sx, sy, sz = U('<3f', value(s, '@Komorebi', 'KomorebiSize')[3])
    for k, v in (('Left', cx - X0 - sx / 2), ('Right', cx - X0 + sx / 2), ('Top', cy - Y0 + sy / 2), ('Bottom', cy - Y0 - sy / 2), ('Near', cz + sz / 2), ('Far', cz - sz / 2)):
        put('@ShadowFilterParam', k, fl(v))
    put('@ShadowFilterParam', 'Enabled', value(s, '@Komorebi', 'KomorebiUse')[3])
    # light as if through water: Deluxe asks the room for it, not the scenery (dx b52178); the kinds: port_water.py
    for _, V in next(x for x in s['sections'] if x[0] == '@Caustics')[3]:
        for v in V:
            put('@Caustics', v[0], fl(U('<f', v[3])[0] - Y0) if v[0] == 'CausticsHeightThreshold' else v[3])
    put('@ShadowFilterParam', 'ProjRotDegH', pat['ProjRotH'])
    put('@ShadowFilterParam', 'ProjRotDegV', pat['ProjRotV'])
    for g, V in next(x for x in c['sections'] if x[0] == '@ShadowFilterParam')[3]:
        if g.startswith('Pattern'):
            for v in V:
                v[3] = pat['Pattern' + v[0] + g[-1]]
    out(p + '.cndbin', cnd.write(c))
    print('  room %d x %d, boss at %s, start at %s, %d props, %d kinds of ground piece' % (W, H, [v / 16 for v in r['boss'][6:8]], [v / 16 for v in r['points'][0][1:3]], len(objs), len(set(tile)) - 1))

    # settings of the whole scenery set
    q = r'\cinemoparam\Step\Decoration\Log\LandProp.cndbin'
    c = cnd.read(open(DX + q, 'rb').read(), True)
    n = 0
    for x in s['sections']:
        if x[0] in ('@DecoLand', '@HeightFog', '@PlaneReflection'):
            for v in x[3][0][1]:
                try:
                    value(c, x[0], v[0])[3] = v[3]
                    n += 1
                except StopIteration:
                    pass
    value(c, '@Dof', 'DofParam')[3] = 'None'
    # the room's own colour table, under the name that port_gradeslot.py gives it; no name there = no table (sa 1d39c0)
    value(c, '@ColorGrading', 'ColorGradingParam')[3] = {'Grass_01': 'StarAllies', 'PVolcano': 'StarAlliesPVolcano'}.get(value(s, '@ColorGrading', 'ColorGradingParam')[3], 'None')
    out(q, cnd.write(c))
    print('  settings taken over:', n)


def own_light(d):
    """The room's own light table. A light file can hold more of them (for light animations and for the ending), in any order: the room's own is called Light.cnd"""
    i = d.find(b'XBIN')
    while i >= 0:
        try:
            t = cnd.read(d[i:], False)
        except Exception:
            t = None
        if t and t['name'] == 'Light.cnd':
            return t
        i = d.find(b'XBIN', i + 4)
    raise SystemExit('no Light.cnd in the light file of ' + WHICH['room'])


def light():
    """The light set Star Allies uses at the arena (its zone "Default") and its two light pictures."""
    dx = bytearray(fres.load(DX + L + r'\Light.bfres.cmp'))
    sa = fres.load(G + '\\%sLight\\%s.bfres.cmp' % (WHICH['deco'], WHICH['light']))
    s = own_light(sa)
    at = dx.find(b'XBIN')
    c = cnd.read(bytes(dx[at:]), True)
    src = {x[0]: x for a in ('sections', 'objects') for x in s[a]}
    zone = {'@AmbientLightBg': 'BgAmbient_Default', '@DirectionalLightBg': 'BgDirect_Default', '@AmbientLightLand': 'landAmbient_Default',
            '@DirectionalLightLand': 'landDirect_Default', '@AmbientLightGeneral': 'charaAmbient_Default', '@DirectionalLightGeneral': 'charaDirect_Default'}
    n = 0
    for x in c['sections']:
        y = src.get(zone.get(x[0], x[0]) if WHICH['zones'] else x[0])
        if y:
            V = {v[0]: v for v in y[3][0][1]}
            for _, D in x[3]:
                for v in D:
                    if v[0] in V:
                        assert v[1] == V[v[0]][1]
                        v[3] = V[v[0]][3]
                        n += 1
        if x[0] == '@ColorShade':
            next(v for _, D in x[3] for v in D if v[0] == 'ColorShadeIsEnabled')[3] = bytes(4)
        if x[0] == '@ShadowCommon':      # how hard a shadow is close to what casts it: no setting there but a number in the program (sa 49064, 1ba4e8)
            next(v for _, D in x[3] for v in D if v[0] == 'ShadowSharpness')[3] = struct.pack('<f', 400)
    new = cnd.write(c)
    b = dx.find(b'BNTX')
    f = fres.F(bytes(dx))
    e = f.q(0xb8)
    assert len(new) <= b - at
    dx[at:b] = new + bytes(b - at - len(new))
    struct.pack_into('<Q', dx, e + 8, len(new))
    K = ('name', 'fmt', 'w', 'h', 'mips', 'size')
    for t, u in zip(texs.tex(bytes(dx)), texs.tex(sa)):
        assert [t[k] for k in K] == [u[k] for k in K]
        dx[t['data']:t['data'] + t['size']] = sa[u['data']:u['data'] + u['size']]
    out(L + r'\Light.bfres.cmp', pack(bytes(dx)))
    print('  light settings taken over:', n)


if __name__ == '__main__':
    the_room()
    light()
