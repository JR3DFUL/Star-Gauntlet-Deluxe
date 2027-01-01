"""The pictures of the "up next" display in the rest rooms for bosses of other games.

    python next_pictures.py <Deluxe romfs> <output romfs> [--dream-land <rom> <dl1_portrait.dll>] [--star-allies <Star Allies romfs>]

Deluxe shows a picture of 458 x 156 there, a figure cut out large, reaching to the right edge, and picks it by the boss's name. This adds pictures and their
names to Deluxe's own file. Dream Land: a real moment of the original, the boss in his stage. Star Allies: the picture of its own display before the next boss.
All of it is made from the player's own games; the result is game data: it stays on this PC.
"""
import ctypes
import os
import struct
import sys

import zstandard

HERE = os.path.dirname(os.path.abspath(__file__))
for p in (os.path.join(HERE, '..', 'StarAlliesWhispy', 'tools'), 'C:/Games/StarAllies/tools'):
    if os.path.isfile(os.path.join(p, 'port_whispy.py')):
        sys.path.insert(0, p)
        break
import fres                                                 # noqa: E402
from port_whispy import Img                                 # noqa: E402

U, P = struct.unpack_from, struct.pack_into
W, H = 458, 156
SHADES = [(0xE0, 0xF8, 0xD0), (0x88, 0xC0, 0x70), (0x34, 0x68, 0x56), (0x08, 0x18, 0x20)]      # as in the fights
# names: Sg-<number of the boss's mod in start_hub.py>-<number of the boss in it>
DREAM_LAND = ['3-%d' % i for i in range(8)]
DREAM_LAND_2 = ['4-' + n for n in '0123456789abcde']
ADVENTURE = ['5-' + '0123456789abcdefghijklmnopqrstuvwxyz'[i] for i in range(22)]
DREAM_LAND_3 = ['k-' + n for n in '0123456789ab']
KIRBY_64 = ['l-' + n for n in '0123456789abcdefghijklmno']
# each boss's own picture in Star Allies' display (a file there names two: his own and the one of the boss after him)
STAR_ALLIES = {'1-0': 'StageSs1-4^o', '2-0': 'StageSs4-2^u', '6-0': 'StageSs4-10^u', '7-0': 'StageSs3-6^u', '8-0': 'StageSsBknight^u', '9-0': 'StageSs3-5^u', 'a-0': 'StageSs3-3^u', 'b-0': 'StageSs4-14^u', 'c-0': 'StageSs4-12^u', 'd-0': 'StageSs4-8^u', 'e-0': 'StageSsHiness^u',
               'f-0': 'StageSs2-5^u', 'g-0': 'StageSs1-5^u', 'h-0': 'StageSs3-1^u', 'i-0': 'StageSsLastBoss^u', 'j-0': 'StageSsLastBossEx^u'}
FILE = os.path.join('lyt', 'Step', 'Parts.arc.cmp')


# ---- archives
def load(p):
    with open(p, 'rb') as f:
        r = f.read()
    return zstandard.ZstdDecompressor().decompress(r[4:], max_output_size=U('<I', r, 0)[0]) if r[4:8] == b'\x28\xb5\x2f\xfd' else fres.load(p)


def files(d):
    base, n = U('<I', d, 12)[0], U('<H', d, 0x1a)[0]
    names, r = 0x20 + 16 * n + 8, []
    for k in range(n):
        h, a, s, t = U('<4I', d, 0x20 + 16 * k)
        o = names + 4 * (a & 0xffffff)
        r.append((d[o:d.index(b'\0', o)].decode(), bytes(d[base + s:base + t])))
    return r


def archive(d, items):
    key, base = U('<I', d, 0x1c)[0], U('<I', d, 12)[0]

    def hashed(n):
        h = 0
        for c in n.encode():
            h = (h * key + c) & 0xffffffff
        return h
    items = sorted(items, key=lambda x: hashed(x[0]))
    names, nodes, data = bytearray(), bytearray(), bytearray()
    for n, b in items:
        data += bytes(-len(data) % (0x1000 if b[:4] == b'BNTX' else 0x20))
        nodes += struct.pack('<4I', hashed(n), 0x1000000 | len(names) // 4, len(data), len(data) + len(b))
        names += n.encode() + bytes(4 - len(n.encode()) % 4)
        data += b
    start = 0x20 + len(nodes) + 8 + len(names)
    start = max(start + -start % 0x1000, base)
    o = bytearray(d[:0x14]) + b'SFAT' + struct.pack('<HHI', 12, len(items), key) + nodes + b'SFNT' + struct.pack('<HH', 8, 0) + names
    o += bytes(start - len(o)) + data
    P('<II', o, 8, len(o), start)
    return bytes(o)


# ---- textures
def records(b):
    a = U('<Q', b, 0x28)[0]
    for i in range(U('<I', b, 0x24)[0]):
        r = U('<Q', b, a + 8 * i)[0]
        s = U('<Q', b, r + 0x60)[0]
        yield b[s + 2:s + 2 + U('<H', b, s)[0]].decode(), r


def textures(b, new, like, instead={}):
    """The texture file b with more textures. new: [(name, data)], each with the size and kind of the texture `like`;
    instead: {name: data} for the ones that are already there"""
    q = lambda o: U('<Q', b, o)[0]
    old = list(records(b))
    pattern = dict(old)[like]
    todo = [(n, r, instead.get(n)) for n, r in old] + [(n, pattern, x) for n, x in new]
    w = Img(b[:0x198])
    w.o[0x28:0x48] = bytes(32)
    arr = w.room(8 * len(todo))
    w.ptr(0x28, arr)
    w.ptr(0x38, w.table([x[0] for x in todo]))
    w.ptr(0x40, 0x58)
    data, mips = bytearray(16), []
    for i, (n, r, own) in enumerate(todo):
        count = U('<H', b, r + 0x16)[0]
        size, al = U('<II', b, r + 0x50)
        p = w.put(b[r:r + 0xa0], 16)
        w.ptr(arr + 8 * i, p)
        P('<Q', w.o, p + 0x78, 0)
        P('<Q', w.o, p + 0x90, 0)
        t, mt = w.room(8 * count), q(r + 0x70)
        first = q(mt)
        data += bytes(-(len(data) - 16) % max(al, 0x200))
        at = len(data)
        assert own is None or len(own) == size
        data += b[first:first + size] if own is None else own
        mips += [(t + 8 * k, at + q(mt + 8 * k) - first) for k in range(count)]
        for o, x in ((0x60, w.string(n)), (0x68, 0x20), (0x70, t), (0x80, w.room(0x100, 16)), (0x88, w.room(0x100, 16))):
            w.ptr(p + o, x)
        P('<II', w.o, p + 4, 0, 0x2f0)
    name = w.string(b[U('<I', b, 0x10)[0]:].split(b'\0', 1)[0].decode())
    P('<I', w.o, 0x10, name + 2)
    P('<H', w.o, 0x16, 0)
    P('<I', w.o, 0x24, len(todo))
    cpu = len(w.o)
    w.o += bytes((-cpu - 16) % 0x1000)
    D = len(w.o)
    data += bytes(-(len(data) - 16) % 0x1000)
    P('<4sIQ', data, 0, b'BRTD', 0, len(data))
    w.o += data
    low, hi = list(w.ptrs), [0x30]
    w.ptr(0x30, D)
    for t, x in mips:
        w.ptr(t, D + x)
        hi.append(t)
    n, e, tab = len(w.o), [], []
    for A, (lo, sz) in ((sorted(low), (0, cpu)), (sorted(hi), (D, n - D))):
        first, i = len(e), 0
        while i < len(A):
            k = 1
            while i + k < len(A) and A[i + k] == A[i] + 8 * k and k < 255:
                k += 1
            e.append((A[i], k))
            i += k
        tab.append((lo, sz, first, len(e) - first))
    w.o += struct.pack('<4sIII', b'_RLT', n, 2, 0) + b''.join(struct.pack('<QIIII', 0, *x) for x in tab) + b''.join(struct.pack('<IHBB', x, 1, k, 0) for x, k in e)
    P('<II', w.o, 0x18, n, len(w.o))
    return bytes(w.o)


# ---- BC7, its sixth kind of block: one line through the colours (red, green, blue, cover), 16 steps
STEPS = [0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64]


def block(px):
    u = list(dict.fromkeys(px))
    a, b = max(((p, q) for p in u for q in u), key=lambda x: sum((i - j) ** 2 for i, j in zip(*x)))
    ends = []
    for c in (a, b):
        best = min((0, 1), key=lambda s: sum(abs((min(127, max(0, (v - s + 1) >> 1)) << 1 | s) - v) for v in c) + (255 if s == 0 and c[3] == 255 else 0) + (255 if s == 1 and c[3] == 0 else 0))
        ends.append(([min(127, max(0, (v - best + 1) >> 1)) for v in c], best))
    line = [[((64 - s) * (ends[0][0][k] << 1 | ends[0][1]) + s * (ends[1][0][k] << 1 | ends[1][1]) + 32) >> 6 for k in range(4)] for s in STEPS]
    near = {p: min(range(16), key=lambda i: sum((line[i][k] - p[k]) ** 2 for k in range(4))) for p in u}
    ix = [near[p] for p in px]
    if ix[0] > 7:
        ends.reverse()
        ix = [15 - i for i in ix]
    v, at = 1 << 6, 7
    for k in range(4):
        for e in ends:
            v |= e[0][k] << at
            at += 7
    for e in ends:
        v |= e[1] << at
        at += 1
    for i, x in enumerate(ix):
        v |= x << at
        at += 4 if i else 3
    return v.to_bytes(16, 'little')


def packed(px, size, bh, W=W, H=H):
    """px: W x H (r, g, b, cover) -> the texture's data, in the order the game wants"""
    bw, rows, cache = (W + 3) // 4, (H + 3) // 4, {}
    pitch, tall, out = (bw * 16 + 63) // 64, 8 << bh, bytearray(size)
    for y in range(rows):
        for x in range(bw):
            t = tuple(px[min(H - 1, 4 * y + j) * W + min(W - 1, 4 * x + i)] for j in range(4) for i in range(4))
            if t not in cache:
                cache[t] = block(t)
            X, yy = x * 16, y % 8
            o = (y // tall * pitch + X // 64) * 512 * (1 << bh) + y % tall // 8 * 512 + X % 64 // 32 * 256 + yy // 2 * 64 + X % 32 // 16 * 32 + yy % 2 * 16
            out[o:o + 16] = cache[t]
    return bytes(out)


# ---- the pictures
def shade(x, y):
    """How much of a picture with a stage is seen: it fades out on the left, where Deluxe has the word NEXT"""
    return 0 if x == W - 1 or y == H - 1 else min(255, max(0, (x - 40) * 255 // 110))


def scene(c, box):
    """The part of the original's picture (160 x 128) around the boss, every pixel 3 to 5 times as large, with him right of the middle"""
    x0, y0, x1, y1 = box
    tall = y1 - y0
    k = 5 if tall <= 24 else 4 if tall <= 34 else 3
    if x1 - x0 > 300 // k:
        k = 3
    w, h = -(-W // k), -(-H // k)
    left = min(160 - w, max(0, (x0 + x1) // 2 - 300 // k))
    top = min(128 - h, max(0, (y0 + y1) // 2 - h // 2 - (2 if tall < h - 8 else 0)))
    return [SHADES[c[(top + y // k) * 160 + left + x // k] - 1] + (shade(x, y),) for y in range(H) for x in range(W)]


def dream_land(rom, dll, names=DREAM_LAND, function='dl1_portrait'):
    f = getattr(ctypes.CDLL(os.path.abspath(dll)), function)
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    with open(rom, 'rb') as g:
        rom = g.read()
    for i, n in enumerate(names):
        out, box = ctypes.create_string_buffer(160 * 128), (ctypes.c_int * 4)()
        if f(rom, len(rom), i, out, box):
            yield n, scene(out.raw, list(box))


def adventure(rom, dll):
    """Kirby's Adventure: 256 x 175 pixels, 0xAARRGGBB in the console's colours, the first 8 columns blank; the boss as large as his box allows, a little to the right of the word NEXT"""
    f = ctypes.CDLL(os.path.abspath(dll)).adv_portrait
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    with open(rom, 'rb') as g:
        rom = g.read()
    for i, n in enumerate(ADVENTURE):
        out, box = ctypes.create_string_buffer(256 * 175 * 4), (ctypes.c_int * 4)()
        if not f(rom, len(rom), i, out, box):
            continue
        x0, y0, x1, y1 = box
        k = next((k for k in (4, 3, 2) if x1 - x0 <= 300 // k and y1 - y0 <= H // k - 4), 2)
        w, h = -(-W // k), -(-H // k)
        left, top = min(256 - w, max(8, (x0 + x1) // 2 - 300 // k)), min(175 - h, max(0, (y0 + y1) // 2 - h // 2))
        px = []
        for y in range(H):
            for x in range(W):
                o = ((top + y // k) * 256 + left + x // k) * 4
                px.append((out.raw[o + 2], out.raw[o + 1], out.raw[o], shade(x, y)))
        yield n, px


def dream_land_3(rom, start, dll):
    """Kirby's Dream Land 3: 256 points wide, 0xAARRGGBB; the boss as large as his box allows, a little to the right of the word NEXT"""
    f = ctypes.CDLL(os.path.abspath(dll)).dl3_portrait
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    with open(rom, 'rb') as g, open(start, 'rb') as s:
        rom, start = g.read(), s.read()
    for i, n in enumerate(DREAM_LAND_3):
        out, box = ctypes.create_string_buffer(256 * 224 * 4), (ctypes.c_int * 4)()
        lines = f(rom, len(rom), start, len(start), i, out, box)
        if not lines:
            continue
        x0, y0, x1, y1 = box
        k = next((k for k in (4, 3, 2) if x1 - x0 <= 300 // k and y1 - y0 <= H // k - 4), 2)
        w, h = -(-W // k), -(-H // k)
        left, top = min(256 - w, max(0, (x0 + x1) // 2 - 300 // k)), min(lines - h, max(0, (y0 + y1) // 2 - h // 2))
        raw = out.raw
        px = []
        for y in range(H):
            for x in range(W):
                o = ((top + y // k) * 256 + left + x // k) * 4
                px.append((raw[o + 2], raw[o + 1], raw[o], shade(x, y)))
        yield n, px


def kirby_64(rom, dll):
    """Kirby 64: the finished picture comes out of the dll, the boss at two thirds of the width"""
    f = ctypes.CDLL(os.path.abspath(dll)).k64_portrait
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_int]
    with open(rom, 'rb') as g:
        rom = g.read()
    for i, n in enumerate(KIRBY_64):
        out = ctypes.create_string_buffer(W * H * 4)
        if f(rom, len(rom), i, out, W, H):
            raw = out.raw
            yield n, [(raw[o], raw[o + 1], raw[o + 2], shade(o // 4 % W, o // 4 // W)) for o in range(0, W * H * 4, 4)]


def star_allies(romfs):
    import re
    import texs
    from PIL import Image
    F = dict(files(load(os.path.join(romfs, 'lyt', 'Arena', 'Parts', 'Step.arc.cmp'))))
    T = {}
    for v in F.values():
        if v[:4] == b'BNTX':
            for n, r in records(v):
                w, h = U('<II', v, r + 0x24)
                T[n] = (v, dict(name=n, fmt=U('<I', v, r + 0x1c)[0], w=w, h=h, bh=U('<I', v, r + 0x34)[0] & 7, data=U('<Q', v, U('<Q', v, r + 0x70)[0])[0]))
    for key, shown in STAR_ALLIES.items():
        im = texs.image(*T[shown]).convert('RGB')
        w, h = im.size
        t = w * H // W
        im = im.resize((W, H), Image.LANCZOS, (0, (h - t) // 2, w, (h - t) // 2 + t))
        raw = im.tobytes()
        px = [tuple(raw[i:i + 3]) for i in range(0, len(raw), 3)]
        # his whole stage, faded out on the left where Deluxe has the word NEXT
        yield key, [px[y * W + x] + (shade(x, y),) for y in range(H) for x in range(W)]


def picked(like, name, texture):
    """The little file that puts a picture into the display (like = Deluxe's own for a boss with a long name)"""
    o = bytearray(like)
    a, t = o.index(b'ExMahoroaBattle2'), o.index(b'ArenaBossPic13Ex^u')
    assert len(name) < 20 and len(texture) < 20
    o[a:a + 20] = name.encode().ljust(20, b'\0')
    o[t:t + 20] = texture.encode().ljust(20, b'\0')
    return bytes(o)


def main():
    a = sys.argv[1:]
    dx, out = a[:2]
    made = []
    if '--dream-land-2' in a:                        # its rom and dl2_portrait.dll
        k = a.index('--dream-land-2')
        made += dream_land(a[k + 1], a[k + 2], DREAM_LAND_2, 'dl2_portrait')
    if '--dream-land' in a:
        k = a.index('--dream-land')
        made += dream_land(a[k + 1], a[k + 2])
    if '--adventure' in a:
        k = a.index('--adventure')
        made += adventure(a[k + 1], a[k + 2])
    if '--dream-land-3' in a:                        # its rom, the state made from it and dl3_portrait.dll
        k = a.index('--dream-land-3')
        made += dream_land_3(*a[k + 1:k + 4])
    if '--kirby-64' in a:                            # its rom and k64_portrait.dll
        k = a.index('--kirby-64')
        made += kirby_64(*a[k + 1:k + 3])
    if '--star-allies' in a:
        made += star_allies(a[a.index('--star-allies') + 1])
    d = load(os.path.join(dx, FILE))
    F = files(d)
    tex = next(b for n, b in F if b[:4] == b'BNTX')
    r = dict(records(tex))['ArenaBossPic01^u']
    size, bh = U('<I', tex, r + 0x50)[0], U('<I', tex, r + 0x34)[0] & 7
    new = [('SgNext%02d^u' % i, packed(px, size, bh)) for i, (n, px) in enumerate(made)]
    like = dict(F)['anim/ArenaRestAreaBossPic_ExMahoroaBattle2.bflan']
    F = [(n, textures(b, new, 'ArenaBossPic01^u') if b[:4] == b'BNTX' else b) for n, b in F]
    F += [('anim/ArenaRestAreaBossPic_%s.bflan' % ('Sg-' + n), picked(like, 'Sg-' + n, new[i][0])) for i, (n, px) in enumerate(made)]
    b = archive(d, F)
    os.makedirs(os.path.dirname(os.path.join(out, FILE)), exist_ok=True)
    with open(os.path.join(out, FILE), 'wb') as f:
        f.write(struct.pack('<I', len(b)) + zstandard.ZstdCompressor(level=12).compress(b))
    with open(os.path.join(out, 'next_pictures.txt'), 'w') as f:
        f.write(' '.join('Sg-' + n for n, px in made))
    print('%d pictures: %s' % (len(made), ' '.join(n for n, px in made)))


if __name__ == '__main__':
    main()
