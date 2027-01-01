"""halftone_models.py <Star Allies romfs> <Deluxe romfs> <out romfs> : the plate behind a boss's entrance (Common/Sfx/HalftonePlate/BossDemoBg) with its ten colour animations, and in the same file
three more models of its geometry that are never seen: 'Lines' and 'Solid' carry the two blend and depth settings of the original's lines and silhouettes (sa 52060: test 'less', without / with writing the depths;
the lines over the picture by their alpha, the silhouettes flat: the original paints them over with one colour, 1629c4), 'Dots' the picture of the dots with its sampler (sa bad4: repeating, linear)."""
import sys, os, struct
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, multi, port_scenery, boss_anims
from convert_whispy import pack

PLATE = 'Common/Sfx/HalftonePlate/BossDemoBg'
def main(S, D, O):
    rd = lambda f: fres.load(S + '\\gfx\\' + f.replace('/', '\\') + '.bfres.cmp'); d = rd(PLATE); land = fres.load(D + r'\gfx\Step\Decoration\Log\Land\Land.bfres.cmp'); mo = fres.load(D + r'\gfx\Step\Chara\WhispyWoods\Motion.bfres.cmp')
    _, M = multi.parts(d); (k, m), = M.items(); dots = rd('Common/Rendering/Halftone'); b = dots.find(b'BNTX'); dots = dots[b:b + struct.unpack_from('<I', dots, b + 0x1c)[0]]
    one = lambda n: (n, [(x, m.bones[m.parent[i]] if m.parent[i] >= 0 else None, *m.srt(i)) for i, x in enumerate(m.bones)], [(m, i, m.bones[m.shape(i)['bone']]) for i in range(len(m.shapes))])
    over = {'blendEnabled': [1], 'colorBlendFunction': ['add'], 'sourceColorBlendFactor': ['sourceAlpha'], 'destinationColorBlendFactor': ['oneMinusSourceAlpha'], 'depthTestEnabled': [1], 'depthComparisonFunction': ['less']}
    sampler = struct.pack('<6BHfff', 0, 0, 0, 0, 0, 1, 42, 0, 13, 0) + bytes(12)
    other = {'Lines': ({**over, 'depthWriteEnabled': [0]}, None), 'Solid': ({**over, 'blendEnabled': [0], 'sourceColorBlendFactor': ['one'], 'destinationColorBlendFactor': ['zero'], 'depthWriteEnabled': [1]}, None), 'Dots': ({}, (dots, 'dot', sampler))}
    def out(f, x): q = O + '\\gfx\\StarAllies\\' + f.replace('/', '\\') + '.bfres.cmp'; os.makedirs(os.path.dirname(q), exist_ok=True); z = pack(x); open(q, 'wb').write(z); print('  %s: %d bytes, %d packed' % (f, len(x), len(z)))
    out(PLATE, port_scenery.build(land, [one(k), one('Lines'), one('Solid'), one('Dots')], ('MLand', 'LogGround02M'), other=other)); out(PLATE + 'Motion', boss_anims.make(mo, d)[0])
if __name__ == '__main__': main(*sys.argv[1:4])
