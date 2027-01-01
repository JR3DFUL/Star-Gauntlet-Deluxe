"""player_faces.py <Deluxe's romfs> <output romfs> [--dream-land <rom> <dl1_portrait.dll>] [--dream-land-2 <rom> <dl2_portrait.dll>] [--adventure <rom> <adv_portrait.dll>] [--dream-land-3 <rom> <dl3_start.bin> <dl3_portrait.dll>] [--star-allies <its romfs>]
The faces of the characters from other games: in the health display and in the character select. Everything is made on this PC from the player's own files:
the original Kirbys (1992, 1993, 1995, 1997) from their games' figures, the Star Allies friends from their signs there.
In the health display each of them gets panes, pictures and animations of his own; hub.c picks them by the name "Sg" and the first word in WHO.
"""
import ctypes, os, re, struct, sys
import zstandard
from PIL import Image, ImageChops, ImageDraw
from next_pictures import SHADES, U, P, archive, files, load, packed, records, textures

PANEL = os.path.join('lyt', 'Cmn', 'HeroPanel', 'Parts.arc.cmp')
RIDERS = os.path.join('lyt', 'Cmn', 'LandiaIcon', 'Parts.arc.cmp')      # the same display while the players ride Landia
MASKS = os.path.join('lyt', 'YyCmn', 'OmenSs', 'Parts.arc.cmp')
# the characters: the name hub.c asks for (it puts "Sg" in front), which pictures, and the masks he is chosen with ([]: with none yet). One more: a line here and one in hub.c (CHARACTER)
WHO = [('Kirby1992', 'kirby1992', ['KirbyGreen']), ('Kirby1993', 'kirby1993', ['KirbyBlue']), ('Kirby1995', 'kirby1995', ['KirbyYellow']), ('Kirby1997', 'kirby1997', ['Kirby']), ('Gooey1997', 'gooey1997', ['Gooey']),
       ('WaddleDee', 'waddledee', ['Waddledee', 'CastWaddleDee']), ('KnuckleJoe', 'knuckle', ['Bonkers'])]
# The Kirbys of the Game Boy in the other colours of the menu's setting (grey, pink, blue; without a letter: green): the figure in its shades, the card in one that goes with them
# (that of 1995 a little darker, as they are two). hub.c puts the letter behind the name
TINTS = {'a': (((0xF8, 0xF8, 0xF8), (0xB0, 0xB0, 0xB0), (0x60, 0x60, 0x60), (0x18, 0x18, 0x18)), (0x80, 0x80, 0x80)),
         'b': (((0xFF, 0xF0, 0xF4), (0xF8, 0xA8, 0xC0), (0xB8, 0x50, 0x78), (0x40, 0x18, 0x28)), (0xD0, 0x70, 0x94)),
         'c': (((0xE8, 0xF4, 0xFF), (0x88, 0xB4, 0xF0), (0x38, 0x60, 0xA8), (0x10, 0x18, 0x38)), (0x58, 0x84, 0xCC))}
HURT = (0xD8, 0x30, 0x38)                               # the card's colour when he is hurt; beaten it turns grey
CARDS = {'kirby1992': ((0x5C, 0x96, 0x60), (0x3C, 0x62, 0x40)), 'kirby1993': ((0x3F, 0x8F, 0xA8), (0x29, 0x5D, 0x6D)), 'kirby1995': ((0x5A, 0x6E, 0xB4), (0x3A, 0x48, 0x78)), 'kirby1997': ((0x8E, 0x6C, 0xB8), (0x5C, 0x46, 0x78)), 'gooey1997': ((0xD8, 0x8A, 0x3C), (0x8C, 0x59, 0x27))}      # well, tired
SIGNS = {'waddledee': ('AbilityParasolImage^t', (0xF2, 0x7B, 0x3A)), 'knuckle': ('AbilityFighterImage^t', (0x3F, 0x74, 0xDC))}

for _t, (_, _c) in TINTS.items():
    for _w, _d in ('kirby1992', 1), ('kirby1995', .78):
        CARDS[_w + _t] = tuple(tuple(int(v * d * _d) for v in _c) for d in (1, .65))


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


def kirby(rom, dll, function='dl1_kirby', shades=SHADES):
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
        im.putdata([shades[c - 1] + (255,) if c else (0, 0, 0, 0) for c in out.raw[1024 * i:1024 * i + 1024]])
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


def kirby1997(rom, start, dll, who='dl3_kirby'):
    """The same of Kirby's Dream Land 3; who = 'dl3_gooey': its second player"""
    f = getattr(ctypes.CDLL(os.path.abspath(dll)), who)
    f.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    with open(rom, 'rb') as g, open(start, 'rb') as h:
        rom, start = g.read(), h.read()
    out, box = ctypes.create_string_buffer(4 * 4096), (ctypes.c_int * 16)()
    if not f(rom, len(rom), start, len(start), out, box):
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
        r = [card(i, c, size, tall) for i, c in zip(k[who], [CARDS[who][0], CARDS[who][1], HURT, CARDS[who][0]])]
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


# ---- the health display. Its layout (LifeGaugeStatusIcon) holds a pane for every hero, with a picture and a white flash over it. The game shows one of them by an animation with the hero's
# name (group G_Kind), and what happens to him by others (group G_Status) that change every hero's picture at once. While the players ride Landia a second layout (LandiaIcon) takes its
# place, made the same way. A new character gets all of this for himself in both, after the pattern of one of the game's heroes: a name of his own, no place of the game's is taken. There
# are four displays, one for each player, and each has its own copy of all panes.
class Display:
    def __init__(self, icon, picture, pattern, after, states):
        # picture: what the new pictures are called; the game looks for a picture by its name in all files at once, so each display needs names of its own
        self.icon, self.picture, self.pattern, self.after, self.states = icon, picture, pattern, after, states      # pattern: the hero's panes (the first holds the others) -> what the new ones are called; states: his pictures: well, tired, hurt, beaten


FOOT = Display('LifeGaugeStatusIcon', 'SgFace%s%02d^u', {'N_MahoColorN': 'N_Sg', 'P_IconColorN': 'P_Sg', 'P_WhiteFaceColorN': 'P_SgW', 'N_Damage2ScaleColorN': 'N_SgD'}, 'N_MahoColorG',
               {'InfoFaceMahoN01^u': 1, 'InfoFaceMahoN02^u': 2, 'InfoFaceMahoN03^u': 3, 'InfoFaceMahoGray01^t': 4, 'InfoFaceMahoGray02^t': 4})
RIDE = Display('LandiaIcon', 'SgRide%s%02d^u', {'N_KirbyB': 'N_Sg', 'P_IconKirbyB': 'P_Sg', 'P_WhiteFaceB': 'P_SgW', 'N_Landia01': 'N_SgD'}, 'N_Wado',
               {'LandiaIconKirbyBNormal^u': 1, 'LandiaIconKirbyBPinch^u': 2, 'LandiaIconKirbyBDamage^u': 3, 'LandiaIconKirbyDead^t': 4})


def text(d, o, n=28):
    return bytes(d[o:o + n]).split(b'\0')[0].decode()


def renamed(d, o, new, n):
    assert len(new) < n, new + ': too long'
    d[o:o + n] = new.encode().ljust(n, b'\0')


def under(parts, name):
    """Where in the layout the pane name lies with everything that hangs under it: from, to"""
    i = next(i for i, (k, s) in enumerate(parts) if k == b'pan1' and text(s, 12, 24) == name)
    e, inside = i + 1, 0
    while True:
        inside += {b'pas1': 1, b'pae1': -1}.get(parts[e][0], 0)
        e += 1
        if not inside:
            return i, e


def layout_with(D, layout, who, texture):
    """The layout with panes, materials and pictures for the characters who. texture: (character, state) -> name of the picture, state 5 is the flash"""
    parts, out = list(sections(layout)), []
    names = sorted({texture[w, i] for w in who for i in (1, 5)})
    first, number = 0, {}
    a, b = under(parts, next(iter(D.pattern)))
    block, after = parts[a:b], under(parts, D.after)[1] - 1
    icon, flash = [p for p in D.pattern if p[0] == 'P']
    assert sorted(text(x, 12, 24) for k, x in block if k in (b'pan1', b'pic1')) == sorted(D.pattern), 'other panes than expected in ' + D.icon
    for i, (k, s) in enumerate(parts):
        s = bytearray(s)
        if k == b'txl1':
            s, first = longer(s, 12, names)
        elif k == b'mat1':
            n = U('<I', s, 8)[0]
            at = list(U('<%dI' % n, s, 12)) + [len(s)]
            m = [bytearray(s[a:b]) for a, b in zip(at, at[1:])]
            old = {text(x, 0): x for x in m}
            for w in who:
                for p, state in ((icon, 1), (flash, 5)):
                    x = bytearray(old[p])
                    renamed(x, 0, D.pattern[p] + w, 28)
                    P('<H', x, 44, first + names.index(texture[w, state]))
                    if state == 5:
                        x[40:44] = b'\xff\xff\xff\xff'
                    number[w, p] = len(m)
                    m.append(x)
            o, body = 12 + 4 * len(m), b''
            s = bytearray(s[:12])
            P('<I', s, 8, len(m))
            for x in m:
                s += struct.pack('<I', o + len(body))
                body += x
            s += body
            P('<I', s, 4, len(s))
        elif k == b'grp1' and text(s, 8, 34) in ('G_Status', 'G_Kind'):
            own = [next(iter(D.pattern))] if text(s, 8, 34) == 'G_Kind' else [icon, flash]
            new = [D.pattern[p] + w for w in who for p in own]
            P('<H', s, 42, U('<H', s, 42)[0] + len(new))
            for x in new:
                s += bytes(24)
                renamed(s, len(s) - 24, x, 24)
            P('<I', s, 4, len(s))
        out.append(bytes(s))
        if i == after:
            for w in who:
                for kk, x in block:
                    x = bytearray(x)
                    if kk in (b'pan1', b'pic1'):
                        p = text(x, 12, 24)
                        renamed(x, 12, D.pattern[p] + w, 24)
                        if p == next(iter(D.pattern)):
                            x[8] &= 0xfe                                # not seen until he is asked for
                        if kk == b'pic1':
                            P('<H', x, 100, number[w, p])
                    out.append(bytes(x))
    h = bytearray(joined(layout, out))
    P('<H', h, 16, len(out))
    return bytes(h)


def animation_with(D, anim, who, texture, kind=None):
    """An animation of the display with entries for the characters who: for "well", "hurt" ... what the pattern's do, with their own pictures; for a hero's name (kind: his character, or '' for
    the game's own) which pane is seen"""
    parts = []
    for k, s in sections(anim):
        if k == b'pat1' and kind:                                       # his own name, by which the game finds it
            at, groups = U('<II', s, 12)
            name = ('Sg' + kind).encode()
            name += bytes(4 - len(name) % 4)
            s = bytearray(s[:at] + name + s[groups:])
            P('<I', s, 16, at + len(name))
            P('<I', s, 4, len(s))
        if k == b'pai1':
            n, table = U('<HI', s, 14)
            at = list(U('<%dI' % n, s, table)) + [len(s)]
            e = [bytearray(s[a:b]) for a, b in zip(at, at[1:])]
            t = U('<H', s, 12)[0]
            was = [text(s, 20 + x, 64) for x in U('<%dI' % t, s, 20)]
            names, new = [], []
            for w in who:
                for x in e:
                    p = text(x, 0)
                    if p not in D.pattern:
                        continue
                    x = bytearray(x)
                    renamed(x, 0, D.pattern[p] + w, 28)
                    for g in U('<%dI' % x[28], x, 32):
                        tag = bytes(x[g:g + 4])
                        for z in U('<%dI' % x[g + 4], x, g + 8):
                            z += g
                            for m in range(U('<H', x, z + 4)[0]):
                                v = z + U('<I', x, z + 8)[0] + 8 * m + 4
                                if tag == b'FLTP':
                                    f = texture[w, D.states[was[U('<H', x, v)[0]]]]
                                    if f not in names:
                                        names.append(f)
                                    P('<H', x, v, t + names.index(f))
                                elif tag == b'FLVI':
                                    P('<H', x, v, int(w == kind))
                    new.append(x)
            assert len(new) in (len(who), 3 * len(who)), 'other entries than expected'
            if kind:
                for x in e:                                             # none of the game's own heroes
                    for g in U('<%dI' % x[28], x, 32):
                        for z in U('<%dI' % x[g + 4], x, g + 8):
                            z += g
                            for m in range(U('<H', x, z + 4)[0]):
                                P('<H', x, z + U('<I', x, z + 8)[0] + 8 * m + 4, 0)
            s = bytearray(s[:table])
            if names:
                P('<I', s, 16, table)
                s, _ = longer(s, 20, names)
                table = len(s)
            e += new
            P('<HI', s, 14, len(e), table)
            o, body = table + 4 * len(e), b''
            for x in e:
                s += struct.pack('<I', o + len(body))
                body += x
            s += body
            P('<I', s, 4, len(s))
        parts.append(bytes(s))
    return joined(anim, parts)


def panel_with(D, F, who, texture):
    """All files of a display with the characters who"""
    r = []
    for n, b in F:
        if n == 'blyt/%s.bflyt' % D.icon:
            b = layout_with(D, b, who, texture)
        elif n.startswith('anim/%s_' % D.icon):
            own = b
            b = animation_with(D, b, who, texture)
            if n == 'anim/%s_KirbyPink.bflan' % D.icon:
                r += [('anim/%s_Sg%s.bflan' % (D.icon, w), animation_with(D, own, who, texture, w)) for w in who]
        r.append((n, b))
    return r


def shown_as(anim, name, texture):
    """The animation of the character choice that shows a picture, once more by another name and with another picture"""
    parts = []
    for k, s in sections(anim):
        if k == b'pat1':
            at, groups = U('<II', s, 12)
            n = name.encode()
            n += bytes(4 - len(n) % 4)
            s = bytearray(s[:at] + n + s[groups:])
            P('<I', s, 16, at + len(n))
            P('<I', s, 4, len(s))
        if k == b'pai1':
            count, table = U('<HI', s, 14)
            assert U('<H', s, 12)[0] == 1 and U('<I', s, 20)[0] == 4, 'another animation than expected'
            t = struct.pack('<I', 4) + texture.encode() + bytes(1)
            t += bytes(-len(t) % 4)
            at, new = U('<%dI' % count, s, table), 20 + len(t)
            rest = table + 4 * count
            s = bytearray(s[:20]) + t + struct.pack('<%dI' % count, *(x - rest + new + 4 * count for x in at)) + s[rest:]
            P('<I', s, 16, new)
            P('<I', s, 4, len(s))
        parts.append(bytes(s))
    return joined(anim, parts)


# ---- the picture on Landia: the game's own with its Kirby, and in his place the character's round card, behind Landia's head. Where he sits is where the pictures of the four colours differ
STATE = ('Normal', 'Pinch', 'Damage')
RIDER = (90, 110, 63)                                   # middle and size of the card: as wide as the game's Kirby there


def landia(b):
    """The game's pictures well, tired, hurt, without their rider"""
    import texs
    have, r = dict(records(b)), []

    def picture(name):
        o = have['LandiaIcon%s^u' % name]
        w, h = U('<II', b, o + 0x24)
        return texs.image(b, dict(name=name, fmt=U('<I', b, o + 0x1c)[0], w=w, h=h, bh=U('<I', b, o + 0x34)[0] & 7, data=U('<Q', b, U('<Q', b, o + 0x70)[0])[0])).convert('RGBA')
    P4 = [[picture('Kirby' + c + s) for c in ('', 'B', 'G', 'Y')] for s in STATE]
    w, h = P4[0][0].size
    low = [0] * w                                                       # how far down he is seen, for each column
    for own, *others in P4:
        for q in others:
            d = ImageChops.multiply(ImageChops.difference(own.convert('RGB'), q.convert('RGB')).convert('L').point(lambda v: 255 * (v > 14)), own.getchannel('A').point(lambda v: 255 * (v > 128)))
            for x in range(w):
                box = d.crop((x, 0, x + 1, h)).getbbox()
                low[x] = max(low[x], box[3] if box else 0)
    for own, *_ in P4:
        cut = Image.new('L', own.size, 255)
        for x in range(w):
            y = sorted(low[max(0, x - 2):x + 3])[2]                     # a single odd point does not count
            if y:
                cut.paste(0, (x, 0, x + 1, y))
        own.putalpha(ImageChops.multiply(own.getchannel('A'), cut))
        r.append(own)
    return r


def rides(who, base, k, s):
    """well, tired, hurt, beaten, white: the character on Landia"""
    x, y, r = RIDER
    size, out = 2 * r + 4, []
    for i, b in enumerate(base):
        if who in k:
            fig, colour = k[who][i], (CARDS[who] + (HURT,))[i]
            fig = fig.resize((fig.width * 4, fig.height * 4), Image.NEAREST)
            at = ((size - fig.width) // 2, 74 - fig.height)             # he stands so that Landia hides his feet only
        else:
            colour = (SIGNS[who][1], tuple(int(v * 0.62) for v in SIGNS[who][1]), HURT)[i]
            fig = Image.new('RGBA', (66, 66), (255, 255, 255, 0))
            fig.putalpha(s[who].resize((66, 66), Image.LANCZOS))
            at = ((size - 66) // 2, 8)
        o = Image.new('RGBA', (size, size), colour + (255,))
        o.alpha_composite(fig, at)
        c = Image.new('RGBA', (size, size), (255, 255, 255, 255))
        c.paste(o, (0, 0), disc(size, r - 4))
        c.putalpha(disc(size, r))
        im = Image.new('RGBA', b.size, (0, 0, 0, 0))
        im.alpha_composite(c, (x - size // 2, y - size // 2))
        im.alpha_composite(b)
        out.append(im)
    return out + [grey(out[0]), white(out[0])]


def main():
    a = sys.argv[1:]
    dx, out = a[:2]
    k = {}
    for option, name, function in (('--dream-land', 'kirby1992', 'dl1_kirby'), ('--dream-land-2', 'kirby1995', 'dl2_kirby'), ('--adventure', 'kirby1993', None)):
        if option in a:
            rom, dll = a[a.index(option) + 1:a.index(option) + 3]
            p = kirby(rom, dll, function) if function else kirby1993(rom, dll)
            if p:
                k[name] = p
                for t, (shades, _) in TINTS.items() if function else ():
                    k[name + t] = kirby(rom, dll, function, shades)
    if '--dream-land-3' in a:
        for name, who in (('kirby1997', 'dl3_kirby'), ('gooey1997', 'dl3_gooey')):
            p = kirby1997(*a[a.index('--dream-land-3') + 1:a.index('--dream-land-3') + 4], who)
            if p:
                k[name] = p
    s = signs(a[a.index('--star-allies') + 1]) if '--star-allies' in a else {}
    who = [w for w in WHO if w[1] in k or w[1] in s]
    who += [(n + t, w + t, []) for n, w, _ in who for t in TINTS if w + t in k]
    if not who:
        return
    for file, D, like in ((PANEL, FOOT, 'InfoFaceMahoN01^u'), (RIDERS, RIDE, 'LandiaIconKirbyBNormal^u'), (MASKS, None, 'OmenImg_KirbyGreen^u')):
        d = load(os.path.join(dx, file))
        F = files(d)
        tex = next(b for n, b in F if b[:4] == b'BNTX')
        new, instead = {}, {}
        if D:
            texture, same, base = {}, {}, landia(tex) if D is RIDE else None
            for name, pictures, masks in who:
                for i, im in enumerate(rides(pictures, base, k, s) if base else faces(pictures, 256, 188, k, s), 1):
                    x = data(im, tex, like)
                    texture[name, i] = same.setdefault(x, D.picture % (name, i))      # the white flash has the same shape for all of them: kept once
                    new[texture[name, i]] = x
            F = panel_with(D, F, [w[0] for w in who], texture)
        else:
            for name, pictures, masks in who:
                if masks:
                    f = data(faces(pictures, 128, 112, k, s)[0], tex, like)
                    instead.update({'OmenImg_%s^u' % m: f for m in masks})
                    for t in TINTS if name + 'a' in [w[0] for w in who] else ():
                        x = 'OmenImg_Sg%s^u' % (name + t)
                        new[x] = data(faces(pictures + t, 128, 112, k, s)[0], tex, like)
                        F.append(('anim/YyCmnOmenSs_Sg%s.bflan' % (name + t), shown_as(dict(F)['anim/YyCmnOmenSs_%s.bflan' % masks[0]], 'Sg' + name + t, x)))
        have = [n for n, r in records(tex)]
        assert all(n in have for n in instead), 'other pictures than expected in %s' % file
        b = archive(d, [(n, textures(b, list(new.items()), like, instead) if b[:4] == b'BNTX' else b) for n, b in F])
        os.makedirs(os.path.dirname(os.path.join(out, file)), exist_ok=True)
        with open(os.path.join(out, file), 'wb') as f:
            f.write(struct.pack('<I', len(b)) + zstandard.ZstdCompressor(level=12).compress(b))
    print('faces: ' + ' '.join(w[1] for w in who))


if __name__ == '__main__':
    main()
