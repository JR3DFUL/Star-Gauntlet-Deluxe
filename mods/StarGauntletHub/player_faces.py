"""player_faces.py <Deluxe's romfs> <output romfs> [--dream-land <rom> <dl1_portrait.dll>] [--dream-land-2 <rom> <dl2_portrait.dll>] [--star-allies <its romfs>]
The faces of the characters from other games: in the health display and in the character select. Everything is made on this PC from the player's own files:
the original Kirby (1992) and that of Dream Land 2 (1995) from their games' figures, the Star Allies friends from their signs there.
In the health display they stand in for the four faces of the Magolor Epilogue's hero, which a boss run never shows; hub.c picks them.
"""
import ctypes, os, re, struct, sys
import zstandard
from PIL import Image, ImageDraw
from next_pictures import SHADES, U, P, archive, files, load, packed, records, textures

PANEL = os.path.join('lyt', 'Cmn', 'HeroPanel', 'Parts.arc.cmp')
MASKS = os.path.join('lyt', 'YyCmn', 'OmenSs', 'Parts.arc.cmp')
# who takes which of the four places (hub.c has the same order), and the masks he is chosen with
WHO = [('N', 'kirby1992', ['KirbyGreen']), ('Y', 'waddledee', ['Waddledee', 'CastWaddleDee']), ('B', 'knuckle', ['Bonkers']), ('G', 'kirby1995', ['KirbyYellow'])]
KIRBY_CARD = [(0x5C, 0x96, 0x60), (0x3C, 0x62, 0x40), (0xD8, 0x30, 0x38), (0x5C, 0x96, 0x60)]      # the card's colour: well, tired, hurt, beaten (which turns grey)
KIRBY2_CARD = [(0x5A, 0x6E, 0xB4), (0x3A, 0x48, 0x78), (0xD8, 0x30, 0x38), (0x5A, 0x6E, 0xB4)]
SIGNS = {'waddledee': ('AbilityParasolImage^t', (0xF2, 0x7B, 0x3A)), 'knuckle': ('AbilityFighterImage^t', (0x3F, 0x74, 0xDC))}


def disc(size, r):
    a = Image.new('L', (4 * size, 4 * size), 0)
    ImageDraw.Draw(a).ellipse([2 * size - 4 * r, 2 * size - 4 * r, 2 * size + 4 * r, 2 * size + 4 * r], fill=255)
    return a.resize((size, size), Image.LANCZOS)


def card(im, colour, size, tall):
    """A figure on a round card with a white rim, like the game's own faces: nearly as large as the card, the circle cuts what sticks out"""
    k = max(1, round(tall / 18.8))                          # whole steps: every pixel of the original the same size
    fig = im.resize((im.width * k, im.height * k), Image.NEAREST)
    o = Image.new('RGBA', (size, size), colour + (255,))
    low = size // 2 + 8 * k                                 # they all stand on the same ground
    o.alpha_composite(fig, ((size - fig.width) // 2, low - fig.height))
    r = Image.new('RGBA', (size, size), (255, 255, 255, 255))
    r.paste(o, (0, 0), disc(size, tall / 2 - size / 32))
    r.putalpha(disc(size, tall / 2))
    return r


def grey(im):
    a, l = im.getchannel('A'), im.convert('L').point(lambda v: 40 + v * 140 // 255)
    return Image.merge('RGBA', (l, l, l, a))


def white(im):
    return Image.merge('RGBA', (Image.new('L', im.size, 255),) * 3 + (im.getchannel('A'),))


def kirby(rom, dll, function='dl1_kirby'):
    """well, tired, hurt, beaten"""
    f = getattr(ctypes.CDLL(os.path.abspath(dll)), function)
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    with open(rom, 'rb') as g:
        rom = g.read()
    out, box = ctypes.create_string_buffer(4 * 1024), (ctypes.c_int * 16)()
    if not f(rom, len(rom), out, box):
        return None
    r = []
    for i in range(4):
        im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        im.putdata([SHADES[c - 1] + (255,) if c else (0, 0, 0, 0) for c in out.raw[1024 * i:1024 * i + 1024]])
        r.append(im.crop(box[4 * i:4 * i + 4]))
    return r


def kirby1993(rom, dll):
    """The same of Kirby's Adventure, in the console's colours"""
    f = ctypes.CDLL(os.path.abspath(dll)).adv_kirby
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    with open(rom, 'rb') as g:
        rom = g.read()
    out, box = ctypes.create_string_buffer(4 * 4096), (ctypes.c_int * 16)()
    if not f(rom, len(rom), out, box):
        return None
    return [Image.frombytes('RGBA', (32, 32), out.raw[4096 * i:4096 * i + 4096], 'raw', 'BGRA').crop(box[4 * i:4 * i + 4]) for i in range(4)]


def signs(romfs):
    import texs
    r = {}
    for n, b in files(load(os.path.join(romfs, 'lyt', 'Cmn', 'AbilityIcon', 'Parts.arc.cmp'))):
        if b[:4] == b'BNTX':
            for t, o in records(b):
                for who, (name, colour) in SIGNS.items():
                    if t == name:
                        w, h = U('<II', b, o + 0x24)
                        im = texs.image(b, dict(name=t, fmt=U('<I', b, o + 0x1c)[0], w=w, h=h, bh=U('<I', b, o + 0x34)[0] & 7, data=U('<Q', b, U('<Q', b, o + 0x70)[0])[0]))
                        r[who] = im.convert('RGB').getchannel('G')      # the second part of these textures is how much of the sign is there
    return r


def plate(sign, colour, size, tall):
    """The sign in white on a round plate with a white rim"""
    big = 4 * size
    o, a = Image.new('RGB', (big, big), (255, 255, 255)), Image.new('L', (big, big), 0)
    m, r = big / 2, 2 * tall
    ImageDraw.Draw(a).ellipse((m - r, m - r, m + r, m + r), fill=255)
    r -= big / 32
    ImageDraw.Draw(o).ellipse((m - r, m - r, m + r, m + r), fill=colour)
    o, a = o.resize((size, size), Image.LANCZOS), a.resize((size, size), Image.LANCZOS)
    s = round(tall * 0.92)
    o.paste((255, 255, 255), ((size - s) // 2, (size - s) // 2), sign.resize((s, s), Image.LANCZOS))
    o.putalpha(a)
    return o


def faces(who, size, tall, k, s):
    """well, tired, hurt, beaten, white"""
    if who in k:
        r = [card(i, c, size, tall) for i, c in zip(k[who], KIRBY2_CARD if who == 'kirby1995' else KIRBY_CARD)]
    else:
        g, c = s[who], SIGNS[who][1]
        r = [plate(g, tuple(int(v * d) for v in c), size, tall) for d in (1, 0.62)] + [plate(g, (0xD8, 0x30, 0x38), size, tall), plate(g, c, size, tall)]
    r[3] = grey(r[3])
    return r + [white(r[0])]


def data(im, b, like):
    r = dict(records(b))[like]
    px = [tuple(q) for q in struct.iter_unpack("4B", im.tobytes())]
    return packed(px, U('<I', b, r + 0x50)[0], U('<I', b, r + 0x34)[0] & 7, im.width, im.height)


def sections(d):
    o = U('<H', d, 6)[0]
    for _ in range(U('<H', d, 16)[0]):
        s = U('<I', d, o + 4)[0]
        yield d[o:o + 4], bytes(d[o:o + s])
        o += s


def joined(d, parts):
    h = bytearray(d[:U('<H', d, 6)[0]])
    body = b''.join(parts)
    P('<I', h, 12, len(h) + len(body))
    return bytes(h) + body


def longer(s, head, names):
    """A section that begins with a list of texture names (head bytes before it), with more names -> (section, bytes added, first new number)"""
    count_at = 8 if head == 12 else 12
    n = U('<I', s, 8)[0] if head == 12 else U('<H', s, 12)[0]
    old = [s[head + x:].split(b'\0', 1)[0] for x in U('<%dI' % n, s, head)]
    end = len(s) if head == 12 else U('<I', s, 16)[0]
    allnames, at, off = old + [x.encode() for x in names], 4 * (n + len(names)), []
    for x in allnames:
        off.append(at)
        at += len(x) + 1
    t = struct.pack('<%dI' % len(off), *off) + b''.join(x + b'\0' for x in allnames)
    t += bytes(-len(t) % 4)
    o = bytearray(s[:head] + t + s[end:])
    P('<I' if head == 12 else '<H', o, count_at, len(allnames))
    if head != 12:
        P('<I', o, 16, head + len(t))
    P('<I', o, 4, len(o))
    return o, n


def display(layout, places):
    """The layout of the face: the white flash of each place gets its own shape"""
    parts, first = [], 0
    for k, s in sections(layout):
        if k == b'txl1':
            s, first = longer(s, 12, ['SgFace%s05^u' % p for p in places])
        parts.append([k, bytearray(s)])
    for k, s in parts:
        if k == b'mat1':
            for q in U('<%dI' % U('<I', s, 8)[0], s, 12):
                name = bytes(s[q:q + 28]).split(b'\0')[0].decode()
                for i, p in enumerate(places):
                    if name == 'P_WhiteFaceColor' + p:
                        P('<H', s, q + 44, first + i)
                        s[q + 40:q + 44] = b'\xff\xff\xff\xff'
    return joined(layout, [bytes(s) for k, s in parts])


def beaten(anim, places):
    """The animation "beaten": each place its own grey picture instead of one for all"""
    parts = []
    for k, s in sections(anim):
        if k == b'pai1':
            was = len(s)
            s, first = longer(s, 20, ['SgFace%s04^u' % p for p in places])
            n, at = U('<H', s, 14)[0], U('<I', s, 16)[0]
            for i in range(n):
                e = U('<I', s, at + 4 * i)[0] + len(s) - was        # the entries lie further back now
                P('<I', s, at + 4 * i, e)
                name = bytes(s[e:e + 28]).split(b'\0')[0].decode()
                if name[:-1] != 'P_IconColor' or name[-1] not in places:
                    continue
                for g in U('<%dI' % s[e + 28], s, e + 32):
                    if s[e + g:e + g + 4] == b'FLTP':
                        for z in U('<%dI' % s[e + g + 4], s, e + g + 8):
                            h = e + g + z
                            for m in range(U('<H', s, h + 4)[0]):
                                P('<H', s, h + U('<I', s, h + 8)[0] + 8 * m + 4, first + places.index(name[-1]))
        parts.append(bytes(s))
    return joined(anim, parts)


def main():
    a = sys.argv[1:]
    dx, out = a[:2]
    k = {}
    for option, name, function in (('--dream-land', 'kirby1992', 'dl1_kirby'), ('--dream-land-2', 'kirby1995', 'dl2_kirby')):
        if option in a:
            p = kirby(a[a.index(option) + 1], a[a.index(option) + 2], function)
            if p:
                k[name] = p
    s = signs(a[a.index('--star-allies') + 1]) if '--star-allies' in a else {}
    who = [w for w in WHO if w[1] in k or w[1] in s]
    if not who:
        return
    places = [w[0] for w in who]
    for file in (PANEL, MASKS):
        d = load(os.path.join(dx, file))
        F = files(d)
        tex = next(b for n, b in F if b[:4] == b'BNTX')
        new, instead = [], {}
        for place, name, masks in who:
            if file == PANEL:
                f = faces(name, 256, 188, k, s)
                like = 'InfoFaceMahoN01^u'
                for i in range(3):
                    instead['InfoFaceMaho%s%02d^u' % (place, i + 1)] = data(f[i], tex, like)
                new += [('SgFace%s%02d^u' % (place, i + 1), data(f[i], tex, like)) for i in (3, 4)]
            else:
                like = 'OmenImg_KirbyGreen^u'
                f = data(faces(name, 128, 112, k, s)[0], tex, like)
                instead.update({'OmenImg_%s^u' % m: f for m in masks})
        have = [n for n, r in records(tex)]
        assert all(n in have for n in instead), 'other pictures than expected in %s' % file
        r = []
        for n, b in F:
            if b[:4] == b'BNTX':
                b = textures(b, new, like, instead)
            elif n == 'blyt/LifeGaugeStatusIcon.bflyt':
                b = display(b, places)
            elif n == 'anim/LifeGaugeStatusIcon_Dead.bflan':
                b = beaten(b, places)
            r.append((n, b))
        b = archive(d, r)
        os.makedirs(os.path.dirname(os.path.join(out, file)), exist_ok=True)
        with open(os.path.join(out, file), 'wb') as f:
            f.write(struct.pack('<I', len(b)) + zstandard.ZstdCompressor(level=12).compress(b))
    print('faces: ' + ' '.join(w[1] for w in who))


if __name__ == '__main__':
    main()
