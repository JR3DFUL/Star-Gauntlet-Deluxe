"""Star Allies' items that a befriended boss lets rain down: python port_items.py <SA romfs> <DX romfs> <out romfs>. One model per item, named as below; they have no animations. Output is game data: keep it on this PC."""
import sys, os; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres, multi, port_scenery; from convert_whispy import pack
S, D, O = sys.argv[1:4]; I = S + r'\gfx\Step\Item'; X = S + r'\gfx\DemoExt\Step\Item'
W = {'StarYellow': I + r'\PointStar\TopYellowL', 'StarRed': I + r'\PointStar\TopRedL', 'Piece': I + r'\IllustPiece\Normal', 'Banana': I + r'\FoodFruit\Banana', 'Pumpkin': I + r'\FoodVegetable\Pumpkin', 'FruitCherry': I + r'\FoodFruit\Cherry',
     'WaterMelon': I + r'\FoodFruit\WaterMelon', 'Orange': X + r'\FoodFruit\Mikan', 'Melon': X + r'\FoodFruit\Melon', 'Heart': S + r'\gfx\Step\Effect\Kibidango\Kibidango', 'HeartMark': S + r'\gfx\Step\Effect\Kibidango\KibidangoIcon'}
target = []
for name, path in W.items():
    if not os.path.exists(path + '.bfres.cmp'): print('  not found:', path); continue
    f, parts = multi.parts(fres.load(path + '.bfres.cmp'))
    for k, p in parts.items():
        bones = [(b, p.bones[p.parent[i]] if p.parent[i] >= 0 else None, *p.srt(i)) for i, b in enumerate(p.bones)]
        target.append((name, bones, [(p, i, p.bones[p.shape(i)['bone']]) for i in range(len(p.shapes))]))
z = pack(port_scenery.build(fres.load(D + r'\gfx\Step\Decoration\Log\Land\Land.bfres.cmp'), target, ('MLand', 'LogGround02M')))
F = O + r'\gfx\Step\Chara\StarItems'; os.makedirs(F, exist_ok=True); open(F + r'\Model.bfres.cmp', 'wb').write(z); print('  items:', [t[0] for t in target], len(z), 'bytes')
