"""port_gradeslot.py <Deluxe romfs> <mod romfs> <out romfs> : Star Allies' two colour tables under a name of their own.
port_grading.py wrote them over Deluxe's "Log" (tables Log_1, Log_2). The game reads that file once, when it starts, so every other fight in a Log stage got Star Allies' colours too.
Deluxe's file has tables that no entry names (TestLut1, TestLut2): the colours go there, "Log" stays Deluxe's, a new entry "StarAllies" names them, and the stage's own file (read with the stage) asks for it.
A third unnamed table (GoalGameBg1_1) takes "PVolcano", the one table of Flamberge EX's room, as the entry "StarAlliesPVolcano". Which entry a room asks for: port_room_sa.py."""
import sys, os, copy; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import cnd, fres, texs; from convert_whispy import pack; from places import SA; from port_gradetype import MAP
D, M, O = sys.argv[1:4]; rd = lambda r, p: open(r + p, 'rb').read()
def out(p, b): os.makedirs(os.path.dirname(O + p), exist_ok=True); open(O + p, 'wb').write(b); print(p, len(b))
G = '/gfx/Step/Rendering/ColorGrading.bfres.cmp'; C = '/cinemoparam/Step/Rendering/ColorGrading.cndbin'
new = bytearray(fres.load(D + G)); mod = fres.load(M + G); T = {t['name']: t for t in texs.tex(bytes(new))}; S = {t['name']: t for t in texs.tex(bytes(mod))}
c = cnd.read(rd(D, C), True); m = cnd.read(rd(M, C), True); done = [x for x in m['objects'] if x[0] == 'StarAllies']; assert not done, 'already done'
for a, b in (('Log_1', 'TestLut1'), ('Log_2', 'TestLut2')):
    s, d = S[a], T[b]; assert [s[k] for k in ('fmt', 'w', 'h', 'size')] == [d[k] for k in ('fmt', 'w', 'h', 'size')], (s, d); new[d['data']:d['data'] + d['size']] = mod[s['data']:s['data'] + s['size']]
names = [x[0] for x in c['objects']]; x = copy.deepcopy(next(x for x in m['objects'] if x[0] == 'Log')); x[0] = 'StarAllies'
for _, V in x[3]:
    for v in V:
        if v[0].startswith('LutTextureName'): v[3] = v[3].replace('Log_1', 'TestLut1').replace('Log_2', 'TestLut2')
print('names in order:', names == sorted(names), len(names)); at = next((i for i, n in enumerate(names) if n > 'StarAllies'), len(names)) if names == sorted(names) else len(names); c['objects'].insert(at, x)
# Flamberge EX's table; his numbers, the type as in port_gradetype.py
his = fres.load(SA + G.replace('/', '\\')); s, d = next(t for t in texs.tex(his) if t['name'] == 'PVolcano'), T['GoalGameBg1_1']
assert [s[k] for k in ('fmt', 'w', 'h', 'size')] == [d[k] for k in ('fmt', 'w', 'h', 'size')], (s, d); new[d['data']:d['data'] + d['size']] = his[s['data']:s['data'] + s['size']]
h = next(x for x in cnd.read(rd(SA, C.replace('/cinemoparam', '/param')), False)['objects'] if x[0] == 'PVolcano'); h = {v[0]: v[3] for _, V in h[3] for v in V}
x = copy.deepcopy(x); x[0] = 'StarAlliesPVolcano'
for _, V in x[3]:
    for v in V:
        if v[0].startswith('LutTextureName'): v[3] = v[3].replace('TestLut1', 'GoalGameBg1_1').replace('TestLut2', 'GoalGameBg1_1')
        if v[0] in ('FarZ', 'NearZ'): v[3] = h[v[0]]
        if v[0] == 'Type': v[3] = MAP[int.from_bytes(h['Type'], 'little')].to_bytes(4, 'little')
c['objects'].insert(at + 1, x)
b = cnd.write(c); assert cnd.read(b, True) == c; out(G, pack(bytes(new))); out(C, b)
