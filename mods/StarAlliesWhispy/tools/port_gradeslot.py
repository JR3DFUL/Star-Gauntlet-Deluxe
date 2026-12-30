"""port_gradeslot.py <Deluxe romfs> <mod romfs> <out romfs> : Star Allies' two colour tables under a name of their own.
port_grading.py wrote them over Deluxe's "Log" (tables Log_1, Log_2). The game reads that file once, when it starts, so every other fight in a Log stage got Star Allies' colours too.
Deluxe's file has tables that no entry names (TestLut1, TestLut2): the colours go there, "Log" stays Deluxe's, a new entry "StarAllies" names them, and the stage's own file (read with the stage) asks for it."""
import sys, os, copy; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import cnd, fres, texs; from convert_whispy import pack
D, M, O = sys.argv[1:4]; rd = lambda r, p: open(r + p, 'rb').read()
def out(p, b): os.makedirs(os.path.dirname(O + p), exist_ok=True); open(O + p, 'wb').write(b); print(p, len(b))
G = '/gfx/Step/Rendering/ColorGrading.bfres.cmp'; C = '/cinemoparam/Step/Rendering/ColorGrading.cndbin'; L = '/cinemoparam/Step/Decoration/Log/LandProp.cndbin'
new = bytearray(fres.load(D + G)); mod = fres.load(M + G); T = {t['name']: t for t in texs.tex(bytes(new))}; S = {t['name']: t for t in texs.tex(bytes(mod))}
c = cnd.read(rd(D, C), True); m = cnd.read(rd(M, C), True); done = [x for x in m['objects'] if x[0] == 'StarAllies']; assert not done, 'already done'
for a, b in (('Log_1', 'TestLut1'), ('Log_2', 'TestLut2')):
    s, d = S[a], T[b]; assert [s[k] for k in ('fmt', 'w', 'h', 'size')] == [d[k] for k in ('fmt', 'w', 'h', 'size')], (s, d); new[d['data']:d['data'] + d['size']] = mod[s['data']:s['data'] + s['size']]
names = [x[0] for x in c['objects']]; x = copy.deepcopy(next(x for x in m['objects'] if x[0] == 'Log')); x[0] = 'StarAllies'
for _, V in x[3]:
    for v in V:
        if v[0].startswith('LutTextureName'): v[3] = v[3].replace('Log_1', 'TestLut1').replace('Log_2', 'TestLut2')
print('names in order:', names == sorted(names), len(names)); at = next((i for i, n in enumerate(names) if n > 'StarAllies'), len(names)) if names == sorted(names) else len(names); c['objects'].insert(at, x)
p = cnd.read(rd(M, L), True)
for s in p['sections']:
    if s[0] == '@ColorGrading':
        for _, V in s[3]:
            for v in V:
                if v[0] == 'ColorGradingParam': v[3] = 'StarAllies'
b = cnd.write(c); assert cnd.read(b, True) == c; out(G, pack(bytes(new))); out(C, b); out(L, cnd.write(p))
