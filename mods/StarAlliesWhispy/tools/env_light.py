"""env_light.py <Star Allies romfs> <Deluxe romfs> <out romfs> : the two pictures of the surroundings (Diffuse, Specular) of the scenery the last battle changes to (bosses.py, LIGHT2), as a file Deluxe can
open: its own light file of the room with those two pictures in place of its own. Star Allies takes both from the scenery that is on (DecoManager's light), together with the lights in the same file"""
import sys, os
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, texs, bosses
from convert_whispy import pack
def main(S, D, O):
    n = 'Step/Decoration/' + bosses.LIGHT2[os.environ['SA_BOSS']][1]; d = bytearray(fres.load(D + '/gfx/Step/Decoration/Log/Light.bfres.cmp')); s = fres.load(S + '/gfx/' + n + '.bfres.cmp')
    K = ('name', 'fmt', 'w', 'h', 'mips', 'size'); A, B = texs.tex(bytes(d)), texs.tex(s); assert [[t[k] for k in K] for t in A] == [[t[k] for k in K] for t in B] and len(A) == 2
    for t, u in zip(A, B): d[t['data']:t['data'] + t['size']] = s[u['data']:u['data'] + u['size']]
    q = O + '/gfx/StarAllies/' + n + '.bfres.cmp'; os.makedirs(os.path.dirname(q), exist_ok=True); z = pack(bytes(d)); open(q, 'wb').write(z); print('  %s: %d bytes, %d packed' % (n, len(d), len(z)))
if __name__ == '__main__': main(*sys.argv[1:4])
