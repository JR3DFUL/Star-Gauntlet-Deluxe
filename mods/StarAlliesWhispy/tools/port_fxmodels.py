"""port_fxmodels.py <Star Allies romfs> <Deluxe romfs> <output romfs> : the small models his effect particles are drawn with and Deluxe does not have
(Leaf, Common_StonePiece01). Deluxe keeps its own edition of both (same number of points, same layout): its file is the frame, his points and indices go in unchanged.
The leaf takes its pictures from the effect itself, so it shows his. Input and output are game data: keep them on this PC."""
import os, struct, sys
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import fres, mdl
from convert_whispy import pack
E = r'gfx\Step\Effect\EffectPrimitives'; LAY = ('vc', 'sizes', 'strides', 'attrs', 'skin')
def span(m):
    x = m.shape(0); fo, prim, fmt, cnt, first = x['mesh']; return x, m.pool + int(x['bufoff'], 16), sum(x['sizes']), m.pool + int(fo, 16), 2 * cnt
def make(sa, dx, out, his, theirs):
    a, b = fres.load(os.path.join(sa, E, his + '.bfres.cmp')), bytearray(fres.load(os.path.join(dx, theirs + '.bfres.cmp'))); x, y = span(mdl.M(a)), span(mdl.M(bytes(b)))
    assert all(x[0][k] == y[0][k] for k in LAY) and x[0]['mesh'][1:] == y[0]['mesh'][1:], (his, theirs)
    n = sum(p != q for p, q in zip(a[x[1]:x[1] + x[2]], b[y[1]:y[1] + y[2]])); i = a[x[3]:x[3] + x[4]] == b[y[3]:y[3] + y[4]]
    b[y[1]:y[1] + y[2]] = a[x[1]:x[1] + x[2]]; b[y[3]:y[3] + y[4]] = a[x[3]:x[3] + x[4]]
    p = os.path.join(out, E, his + '.bfres.cmp'); os.makedirs(os.path.dirname(p), exist_ok=True); z = pack(bytes(b)); open(p, 'wb').write(z); assert bytes(fres.load(p)) == bytes(b)
    print('%s: %d of %d point bytes differed, indices %s, %d bytes' % (his, n, x[2], 'same' if i else 'different', len(z)))
    t = [d[d.find(b'BRTD'):][:1] and d[d.find(b'BNTX'):][:struct.unpack_from('<I', d, d.find(b'BNTX') + 0x1c)[0]] for d in (a, bytes(b))]; print('   pictures: his %d bytes, Deluxe %d' % tuple(map(len, t)))
if __name__ == '__main__':
    s, d, o = sys.argv[1:4]; make(s, d, o, 'Leaf', r'gfx\Step\Effect\Leaf\WhispyLeaf'); make(s, d, o, 'Common_StonePiece01', E + r'\StonePiece01')
