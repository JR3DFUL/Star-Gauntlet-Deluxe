"""port_water.py <Star Allies romfs> <Deluxe romfs> <out romfs> : the kinds of light that moves over a room as if through water ("caustics").
Both games have the same list (which two pictures, how large, how strong, how fast) and the same sum in their light program; a room names an entry and a height (port_room_sa.py).
Star Allies has one kind more, "Rainbow", of the room with the ice block, and two pictures for it. Both are added here under their own names; Deluxe's own kind and pictures stay as they are.
The game reads both files once, when it starts, from the first mod that has them: every fight carries the same two."""
import copy, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cnd, fres, texs
from convert_whispy import pack
from port_scenery import textures
S, D, O = sys.argv[1:4]; U = struct.unpack_from
C, G = '/Step/Rendering/Caustics.cndbin', '/gfx/System/Frat/Shader/Caustics.bfres.cmp'


def out(p, b):
    os.makedirs(os.path.dirname(O + p), exist_ok=True)
    open(O + p, 'wb').write(b)
    print('  ', p, len(b))


sa = cnd.read(open(S + '/param' + C, 'rb').read(), False); c = cnd.read(open(D + '/cinemoparam' + C, 'rb').read(), True)
have = [x[0] for x in c['objects']]; want = set()
for x in sa['objects']:
    if x[0] in have: continue
    his = {v[0]: v for _, V in x[3] for v in V}; y = copy.deepcopy(c['objects'][0]); y[0] = x[0]
    for _, V in y[3]:
        for v in V:
            h = his.pop(v[0]); assert h[1] == v[1], v[0]; v[3] = h[3]
            if v[0].startswith(('PatternTex', 'IndirectTex')): v[3] = h[3].replace('.ftxb', ''); want.add(v[3])
    assert not his, his; c['objects'].append(y); print('   taken over:', x[0])
b = cnd.write(c); assert cnd.read(b, True) == c; out('/cinemoparam' + C, b)

# the pictures: Deluxe's file is a header, one container of pictures and the list of its pointers
d, s = bytes(fres.load(D + G)), bytes(fres.load(S + '/gfx/Step/Rendering/Caustics.bfres.cmp'))
box = lambda x: x[x.find(b'BNTX'):][:U('<I', x, x.find(b'BNTX') + 0x1c)[0]]; data = lambda x: {t['name']: x[t['data']:t['data'] + t['size']] for t in texs.tex(x)}
own, his = data(d), data(s); more = want - set(own)
assert all(own[n] == his[n] for n in want & set(own)), 'a picture of the same name differs'
at, old, R = d.find(b'BNTX'), len(box(d)), U('<I', d, 0x18)[0]; t = textures(box(d), [(box(d), set(own)), (box(s), more)])
o = bytearray(d[:at] + t); o += bytes(-len(o) % 0x1000); n = len(o); o += d[R:]
hits = [p for p in range(0, at, 8) if U('<Q', d, p)[0] == old]; assert len(hits) == 1 and U('<I', d, 0x1c)[0] == len(d), hits
struct.pack_into('<Q', o, hits[0], len(t)); struct.pack_into('<II', o, 0x18, n, len(o)); struct.pack_into('<I', o, n + 4, n)
last = n + 16 + 24 * 4; a, z = U('<II', o, last + 8); assert (a, a + z) == (at, R), (a, z); struct.pack_into('<I', o, last + 12, n - a)
new = data(bytes(o)); assert all(new[k] == own[k] for k in own) and all(new[k] == his[k] for k in more); out(G, pack(bytes(o))); print('   pictures added:', len(more))
