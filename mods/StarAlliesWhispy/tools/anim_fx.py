"""anim_fx.py [out.txt fx_anim.h] : the effects Star Allies' animations start by themselves (little lists inside his motion files): animation, frame, set, bone. Names and numbers only."""
import sys, struct, re, glob, os; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres
R = __import__('places').SA + '\\gfx\\Step\\Enemy\\'
def lists(b):
    f = fres.F(b); q = lambda o: struct.unpack_from('<Q', b, o)[0]; X = {m.start() - 4 for m in re.finditer(b'XBIN4\x12', b)}; out = []; names = f.dic(q(0x40)); fs = q(0x38); n = len(X)
    st = b.find(b'FSKA', fs + 4) - fs if len(names) > 1 else 0x60                 # each animation has its own list among its user data
    for i, a in enumerate(names):
        for o in range(8, st, 8):
            u = q(fs + i * st + o)
            if not 0 < u < len(b) - 64 or u & 7: continue
            for e in range(0, 64, 8):
                if q(u + e) in X: p = q(u + e); X.discard(p); out.append((a, b[p + 4:p + 4 + struct.unpack_from('<I', b, p + 12)[0]], struct.unpack_from('<i', b, fs + i * st + 0x4c)[0]))
    return out, n, names
def decode(x):
    u = lambda o: struct.unpack_from('<I', x, o)[0]; fl = lambda o: struct.unpack_from('<f', x, o)[0]; s = lambda o: x[o + 4:o + 4 + u(o)].decode('latin1')
    def eff(p): return [(s(u(p + 4 + 32 * k)), s(u(p + 8 + 32 * k)), s(u(p + 12 + 32 * k)), [u(p + 16 + 32 * k + 4 * j) for j in range(4)], u(u(p + 32 + 32 * k))) for k in range(u(p))]
    head = [u(o) for o in (0x18,)]; root = [u(u(o)) for o in (0x1c, 0x20, 0x24)]; rows = []
    if u(u(0x1c)): rows += [('loop', *e) for e in eff(u(0x1c))]
    for k in range(u(0x28)):
        e = 0x2c + 16 * k; rows += [(u(e), *t) for t in eff(u(e + 4))]
        for o in (8, 12):
            if u(u(e + o)): rows.append((u(e), 'list %d has %d' % (o // 4, u(u(e + o)))))
    return head, root, rows
if __name__ == '__main__':
    O = open(sys.argv[1], 'w') if len(sys.argv) > 1 else None
    for p in glob.glob(R + r'Whispywoods\*.cmp') + glob.glob(R + r'Whispywoods\Weapon\*.cmp') + glob.glob(R + r'DarkStar*\*.cmp'):
        b = bytes(fres.load(p))
        if not struct.unpack_from('<Q', b, 0x38)[0]: continue
        L, n, names = lists(b)
        if not n: continue
        print('##', p.split('Enemy\\')[-1], 'lists', len(L), 'of', n, names[:3])
        for a, x, ln in L:
            try: h, r, rows = decode(x)
            except Exception as e: print(a, 'cannot read', repr(e)[:80], len(x)); continue
            print(a, ln, h, r, [t if len(t) == 2 else (t[0], t[1].split('/')[-1], *t[2:]) for t in rows])
            if O: [O.write('\t'.join(map(str, (p.split('Enemy\\')[-1], a, t[0], t[1], t[2], t[3], *t[4]))) + '\n') for t in rows if len(t) > 2]
        if O and 'Motion' in p:
            H = open(sys.argv[2], 'w'); H.write('/* made by tools/anim_fx.py: the effects his animations start by themselves: animation, frame, set, bone, and his four switches (sa 5e63c): tied to the place of the bone, its turning, its size, and once = placed when it starts and then left alone */\nstatic const struct { const char *anim; int frame; const char *set, *bone; int place, turn, size, once; } fx_anim[] = {\n')
            for a, x, ln in L:
                for t in decode(x)[2]:
                    if len(t) > 2: assert isinstance(t[0], int) and t[1] == 'Step/Enemy/Whispywoods' and t[4][0] == 1; H.write('    {"%s", %d, "%s", "%s", %d, %d, %d, %d},\n' % (a, t[0], t[2], t[3], *t[4]))
            H.write('};\n'); H.close()
