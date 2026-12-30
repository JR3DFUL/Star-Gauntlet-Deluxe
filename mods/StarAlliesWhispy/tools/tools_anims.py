"""Lengths and loops of Star Allies animations, as lines of notes/anims.txt: python tools_anims.py <path under gfx> ... ; -check compares with notes/anims.txt"""
import sys, struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres
G = __import__('places').SA + '\\gfx\\'
def rows(p):
    d = fres.load(G + p.replace('/', '\\') + '.bfres.cmp'); f = fres.F(d); q = f.q; names = f.dic(q(0x40)); s = q(0x38); out = []
    for i, n in enumerate(names):
        o = s + 0x60 * i; assert d[o:o+4] == b'FSKA'; fl, fr = struct.unpack_from('<Ii', d, o + 0x48); out.append((p, n, fr, fl >> 2 & 1, hex(fl)))
    return out
if __name__ == '__main__':
    if sys.argv[1] == '-check':
        T = [l.rstrip('\r\n').split('\t') for l in open(__import__('places').GEN + '/anims.txt')]; bad = 0; memo = {}
        for p, n, l, k in T:
            try: r = memo.setdefault(p, {x[1]: x for x in rows(p)}) if p not in memo else memo[p]
            except Exception as e: memo[p] = r = {}; print('unreadable', p, e)
            if n in r and (r[n][2] != int(l) or r[n][3] != int(k)): bad += 1; print('differs', p, n, l, k, r[n])
        print(len(T), 'lines,', bad, 'differ')
    else:
        for p in sys.argv[1:]:
            for r in rows(p): print('%s\t%s\t%d\t%d' % r[:4])
