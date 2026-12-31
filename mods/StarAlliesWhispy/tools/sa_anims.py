"""sa_anims.py <out anims.txt> <path under gfx>[:material animation] ... : length and loop of every animation the scripts may ask for (path, name, frames, goes round), out of Star Allies' own motion files"""
import sys, os, struct; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
out, want = sys.argv[1], sys.argv[2:]; sys.argv = ['x']
from tools_anims import rows
from resec import secs
L = []
for p in want:
    p, _, one = p.partition(':')
    if not one: L += ['%s\t%s\t%d\t%d' % r[:4] for r in rows(p)]; continue
    d, f, o = secs(p); names, a, s, _ = o['FMAA']; q = a + s * names.index(one); one = one.removesuffix('_tp'); fl, _, fr = struct.unpack_from('<IIi', d, q + 0x60); L.append('%s\t%s\t%d\t%d' % (p, one, fr, fl >> 2 & 1))
with open(out, 'w', newline='\n') as f: f.write('\n'.join(L) + '\n')
print(len(L), 'animations')
