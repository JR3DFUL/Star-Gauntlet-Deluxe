"""Finds where Deluxe's live light set keeps each light of the room, by the values of Star Allies' zone "Default"."""
import sys, struct, math; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres, cnd
b = open(__import__('places').GEN + '/lightset.bin', 'rb').read(); n = len(b) // 4; F = struct.unpack('<%df' % n, b)
d = fres.load(__import__('places').SA + r'\gfx\Step\Decoration\Grass\GrassLight\LightBoss.bfres.cmp'); s = cnd.read(d[d.find(b'XBIN'):], False)
def val(v):
    if v[1] == 'Color4': return [x / 255 for x in v[3]]
    if v[1] == 'Float': return struct.unpack('<f', v[3])[0]
    return v[3]
L = {x[0]: {v[0]: val(v) for _, V in x[3] for v in V} for x in s['objects'] if x[0] and '_Tgr' not in x[0] and 'Default' in x[0]}
lin = lambda c: c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4
def find(t, eps=2e-3):
    return [hex(i * 4) for i in range(n - 2) if abs(F[i] - t[0]) < eps and abs(F[i + 1] - t[1]) < eps and abs(F[i + 2] - t[2]) < eps]
if __name__ == '__main__':
    print(sorted(L))
    for k in ('BgAmbient', 'BgDirect', 'landAmbient', 'landDirect', 'charaAmbient', 'charaDirect'):
        x = L[k + '_Default']; print('##', k, {a: ([round(q, 3) for q in v] if isinstance(v, list) else round(v, 3) if isinstance(v, float) else v) for a, v in x.items()})
        for c, i in (('Color', 'Intensity'), ('ColorUpper', 'IntensityUpper'), ('ColorLower', 'IntensityLower')):
            if c in x:
                C = x[c][:3]; I = x[i]
                for nm, t in (('raw*I', [q * I for q in C]), ('raw', C), ('lin*I', [lin(q) * I for q in C]), ('lin', [lin(q) for q in C])): 
                    r = find(t); 
                    if r: print('  ', c, nm, r[:8])
        if 'RotH' in x:
            for nm, (h, v) in (('hv', (x['RotH'], x['RotV'])),):
                h, v = math.radians(h), math.radians(v); y = -math.sin(v)
                for sx in (1, -1):
                    for sz in (1, -1):
                        for sy in (1, -1):
                            for w in (0, 1):
                                a, c = (math.sin(h), math.cos(h)) if w else (math.cos(h), math.sin(h)); t = (sx * a * math.cos(v), sy * y, sz * c * math.cos(v)); r = find(t)
                                if r: print('   dir', sx, sy, sz, w, r[:8])
