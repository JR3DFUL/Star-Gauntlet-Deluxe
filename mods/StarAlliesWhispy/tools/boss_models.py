"""boss_models.py <boss> <Star Allies romfs> <Deluxe romfs> <out romfs> : every model and motion file a boss needs, as it is, under gfx/StarAllies/<its own path>.
Which files: the boss's entry in bosses.py ('skin' = characters with a skeleton: {file: (materials, motion file or None, folder)}, 'rigid' = everything else)."""
import sys, os
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, multi, mdl, port_whispy as p, port_motion, faces, port_scenery, boss_anims, port_surface      # ours first: some of them put the first tools' folder in front
from convert_whispy import pack
from bosses import BOSS
from port_meshlights import is_light

def main(boss, S, D, O):
    b = BOSS[boss]; dx = D + r'\gfx\Step\Chara\WhispyWoods'; host = fres.load(dx + r'\Model.bfres.cmp'); mo = fres.load(dx + r'\Motion.bfres.cmp'); land = fres.load(D + r'\gfx\Step\Decoration\Log\Land\Land.bfres.cmp')
    rd0 = lambda f: fres.load(S + '\\gfx\\' + f.replace('/', '\\') + '.bfres.cmp'); R = b.get('retarget', {})
    def rd(f):
        if f not in R: return rd0(f)
        import retarget; d, n = retarget.motion(rd0(f), *map(rd0, R[f])); print('  %s: %d moves of bones brought onto %s' % (f, n, R[f][1])); return d      # animations made for another skeleton
    def out(f, d):
        q = O + '\\gfx\\StarAllies\\' + f.replace('/', '\\') + '.bfres.cmp'; os.makedirs(os.path.dirname(q), exist_ok=True); z = pack(d); open(q, 'wb').write(z); print('  %s: %d bytes, %d packed' % (f, len(d), len(z)))
    p.SCALE = 1.; p.TURN = 0.; p.SHIFT = (0., 0., 0.); p.HELPERS = []; p.KEEP_ALL = ('displayFace',)
    for f, (mats, motion) in b.get('skin', {}).items():
        d = rd(f); names = mdl.M(d).mats; p.SEE_THROUGH = {m for m in names if mats.get(m) == 'see'}
        p.MATS.clear(); p.MATS.update({m: ('EyeC' if mats.get(m) == 'see' else 'WhispyC', 1., m) for m in names}); out(f, p.port(host, d))
        if motion and type(motion) is not str: r, l = boss_anims.make(mo, [rd(x) for x in motion]); motion = motion[0]; out(motion, r); continue      # animations of several files, one after the other
        if motion: r, l = boss_anims.make(mo, rd(motion)); out(motion + ('Motion' if motion == f else ''), r)      # animations out of the model's own file: beside it as <name>Motion
    for f in b.get('rigid', []):
        d = rd(f); _, M = multi.parts(d); target = []
        for k, m in M.items():
            if not m.shapes: print('  no shapes, bones only:', f, k); continue
            target.append((k, [(n, m.bones[m.parent[i]] if m.parent[i] >= 0 else None, *m.srt(i)) for i, n in enumerate(m.bones)], [(m, i, m.bones[m.shape(i)['bone']]) for i in range(len(m.shapes)) if '__Light' not in m.shapes[i] and not is_light(m, i)]))      # a shape whose material is a point light has no picture (port_star_glow.py, port_meshlights.py)
        I = fres.info(d)
        if target: out(f, port_scenery.build(land, target, ('MLand', 'LogGround02M')))
        if I['skel'] or I['mat'] or I['vis']: r, l = boss_anims.make(mo, d); out(f + 'Motion', r)
if __name__ == '__main__': main(*sys.argv[1:5])
