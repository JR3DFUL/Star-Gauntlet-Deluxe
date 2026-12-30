"""Star Allies' effects that the engine draws as models by itself (numbers 2150 and up) and that Deluxe has no file for: python port_polyfx.py <SA romfs> <DX romfs> <out romfs>.
One file each, as the engine wants them: a model TopL and its animations (Main, or Start, Main, End) in the same file. The see-all visibility animations of the star files say nothing (every bone always seen) and stay out.
MoonSault, Rising and Spin are in Deluxe already, point for point the same. Output is game data: keep it on this PC."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import fres, multi, port_scenery as ps; from convert_whispy import pack
S, D, O = sys.argv[1:4]; E = r'\gfx\Step\Effect'; T = fres.load(D + r'\gfx\Step\Decoration\Log\Land\Land.bfres.cmp')
for name, src in (('Kibidango', r'\Kibidango\Kibidango'), ('PointStarYellowGet', r'\Common\PointStarYellowGet'), ('PointStarRedGet', r'\Common\PointStarRedGet'), ('PointStarGreenGet', r'\Common\PointStarGreenGet'), ('PointStarBlueGet', r'\Common\PointStarBlueGet')):
    d = fres.load(S + E + src + '.bfres.cmp'); f, parts = multi.parts(d); t = []
    for k, p in parts.items():
        bones = [(b, p.bones[p.parent[i]] if p.parent[i] >= 0 else None, *p.srt(i)) for i, b in enumerate(p.bones)]; t.append((k, bones, [(p, i, p.bones[p.shape(i)['bone']]) for i in range(len(p.shapes))]))
    r = ps.build(T, t, ('MLand', 'LogGround02M'), moves=[d]); F = O + E + r'\StarAllies'; os.makedirs(F, exist_ok=True); z = pack(r); open(F + '\\' + name + '.bfres.cmp', 'wb').write(z); i = fres.info(r); print(name, len(z), i['frames'], i['models'][0]['bones'], i['models'][0]['shapes'])
