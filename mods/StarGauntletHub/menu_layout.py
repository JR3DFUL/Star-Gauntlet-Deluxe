"""menu_layout.py <Deluxe's romfs> <output romfs>
The boss rush menu on Magolor's screen. The game's own window for his talks gets a second, hidden part: a menu put together from the window, bars and fonts of the
game's challenge screens, which lie in the same archive. Everything is made on this PC from the player's own files; hub.c fills it in and shows it (rush_menu.h).
"""
import os, struct, sys
import zstandard
from next_pictures import archive, files, load
from player_faces import P, U, joined, sections

BODY = os.path.join('lyt', 'Step', 'Body.arc.cmp')
ROWS, TABS = 20, 7                                              # rush_menu.h has the same numbers
CENTRE, LEFT, RIGHT = 0, 1, 2
BLUE, DARK, GOLD, WHITE, MARK = (0x1C, 0x3C, 0xB4), (0x06, 0x0E, 0x3C), (0xF0, 0x9A, 0x10), (255, 255, 255), (0xC8, 0x30, 0x10)


def strings(names):
    at, off = 4 * len(names), []
    for n in names:
        off.append(at)
        at += len(n) + 1
    b = struct.pack('<%dI' % len(off), *off) + b''.join(n + b'\0' for n in names)
    return b + bytes(-len(b) % 4)


def listed(s):
    """names of a txl1 or fnl1 section"""
    return [s[12 + x:].split(b'\0', 1)[0] for x in U('<%dI' % U('<I', s, 8)[0], s, 12)]


def named(kind, names):
    b = strings(names)
    return kind + struct.pack('<II', 12 + len(b), len(names)) + b


def materials(s):
    n = U('<I', s, 8)[0]
    at = list(U('<%dI' % n, s, 12)) + [len(s)]
    return [s[a:b] for a, b in zip(at, at[1:])]


def material_section(m):
    at, off = 12 + 4 * len(m), []
    for x in m:
        off.append(at)
        at += len(x)
    return b'mat1' + struct.pack('<II', at, len(m)) + struct.pack('<%dI' % len(off), *off) + b''.join(m)


def pane(kind, name, x, y, w, h, scale=1.0, shown=True, rest=b''):
    b = struct.pack('<BBBB24s8s3f3f2f2f', 2 | shown, 0, 255, 0, name.encode(), b'', x, y, 0, 0, 0, 0, scale, scale, w, h) + rest
    return kind + struct.pack('<I', 8 + len(b)) + b


class Menu:
    def __init__(s, win, detail):
        s.win, s.detail = list(sections(win)), dict((k, d) for k, d in sections(detail) if k in (b'txl1', b'fnl1', b'mat1'))
        s.parts = {d[12:36].split(b'\0')[0].decode(): (k, d) for k, d in sections(detail) if len(d) >= 84}
        o = dict(s.win)
        s.tex, s.fonts, s.mats = listed(o[b'txl1']), listed(o[b'fnl1']), materials(o[b'mat1'])
        s.dtex, s.dfonts, s.dmats = listed(s.detail[b'txl1']), listed(s.detail[b'fnl1']), materials(s.detail[b'mat1'])
        s.out = []

    def texture(s, name):
        if name not in s.tex:
            s.tex.append(name)
        return s.tex.index(name)

    def font(s, name):
        if name not in s.fonts:
            s.fonts.append(name)
        return s.fonts.index(name)

    def like(s, i, name, dark=None):
        """the challenge screen's material i under a new name, in the menu's colours"""
        m = bytearray(s.dmats[i])
        m[:28] = name.encode().ljust(28, b'\0')
        if dark:
            m[36:39] = bytes(dark)
        if m[28] & 3:
            P('<H', m, 44, s.texture(s.dtex[U('<H', m, 44)[0]]))
        s.mats.append(bytes(m))
        return len(s.mats) - 1

    def colour(s, name, rgb):
        s.mats.append(name.encode().ljust(28, b'\0') + struct.pack('<I', 0) + bytes((0, 2, 4, 8)) + bytes((0, 0, 0, 0)) + bytes(rgb) + b'\xff')
        return len(s.mats) - 1

    def picture(s, name, x, y, w, h, mat, shown=True):
        s.out.append(pane(b'pic1', name, x, y, w, h, shown=shown, rest=s.plain_picture(mat)))

    def plain_picture(s, mat):
        k, d = s.parts['P_TitleBase']                         # its corners and its place on the texture as in the game's own
        b = bytearray(d[84:])
        P('<H', b, 16, mat)
        return bytes(b)

    def window(s, name, x, y, w, h, mats):
        k, d = s.parts['W_InnerBase']
        b = bytearray(d)
        b[12:36] = name.encode().ljust(24, b'\0')
        P('<2f', b, 44, x, y)
        P('<2f', b, 76, w, h)
        content, frames = U('<2I', b, 84 + 20)
        P('<H', b, content + 16, mats[U('<H', b, content + 16)[0]])
        for i in range(b[84 + 16]):
            o = U('<I', b, frames + 4 * i)[0]
            P('<H', b, o, mats[U('<H', b, o)[0]])
        s.out.append(bytes(b))

    def text(s, name, x, y, w, h, mat, font, size, side=CENTRE, ink=(4, 2, 23)):
        k, d = s.parts['T_Explanation']
        b = bytearray(d)
        end = U('<I', b, 84 + 16)[0]                          # without the text that stands in it
        b = b[:end] + bytes(4)
        P('<I', b, 4, len(b))
        b[8], b[9] = 3, 0
        b[12:36] = name.encode().ljust(24, b'\0')
        P('<3f', b, 44, x, y, 0)
        P('<2f', b, 76, w, h)
        P('<4H', b, 84, 2, 2, mat, font)
        b[92], b[93] = side, 0
        b[104:112] = (bytes(ink) + b'\xff') * 2
        tall = U('<2f', b, 112)
        P('<2f', b, 112, size, size * tall[1] / tall[0])
        s.out.append(bytes(b))

    def open(s):
        s.out.append(b'pas1' + struct.pack('<I', 8))

    def close(s):
        s.out.append(b'pae1' + struct.pack('<I', 8))

    def build(s):
        body, big = s.font(s.dfonts[3]), s.font(s.dfonts[5])
        dmat = {m[:28].split(b'\0')[0].decode().strip(): i for i, m in enumerate(s.dmats)}
        frame, shadow = s.like(dmat['P_Frame'], 'RB_MFrame', BLUE), s.like(dmat['P_FrameShadow'], 'RB_MShadow', DARK)
        head = s.like(dmat['P_TitleBase'], 'RB_MTitle', DARK)
        inner = {dmat[n]: s.like(dmat[n], 'RB_M' + n[-3:].strip(), None) for n in ('W_InnerBaseC', 'W_InnerBaseLT', 'W_InnerBaseRT')}
        bar, tab, drop = (s.like(dmat['P_DifficultyBase'], n, c) for n, c in (('RB_MBar', GOLD), ('RB_MTab', GOLD), ('RB_MDrop', BLUE)))
        white, title = s.colour('RB_White', WHITE), s.like(dmat['T_Title'], 'RB_MHead', DARK)
        s.out.append(pane(b'pan1', 'RB_Root', 0, 0, 100, 100, shown=False))
        s.open()
        s.window('RB_Inner', 0, -46, 1294, 784, inner)
        s.picture('RB_Shadow', 0, 4, 1312, 896, shadow)
        s.picture('RB_Frame', 0, 4, 1358, 942, frame)
        s.picture('RB_Head', 0, 377, 772, 102, head)
        s.text('RB_Title', 0, 378, 736, 87, title, big, 53.76, ink=WHITE)
        for n, x in (('RB_Preset', -300), ('RB_Order', 300)):
            s.picture(n + 'Bar', x, 284, 570, 58, drop)
            s.picture(n + 'Cur', x, 284, 590, 66, bar, False)
            s.text(n, x, 285, 550, 56, white, body, 32, ink=WHITE)
        s.picture('RB_TabCur', 0, 216, 200, 54, tab)
        for i in range(TABS):
            s.text('RB_Tab%d' % i, -540 + 180 * i, 217, 220, 50, white, body, 32)
        s.picture('RB_Bar', 0, 0, 590, 50, bar, False)
        for i in range(ROWS):
            x, y = (-300, 300)[i // (ROWS // 2)], 158 - 46 * (i % (ROWS // 2))
            s.text('RB_M%02d' % i, x - 262, y, 60, 46, white, body, 32, CENTRE, MARK)
            s.text('RB_N%02d' % i, x + 25, y, 500, 46, white, body, 30, LEFT)
            s.text('RB_V%02d' % i, x + 25, y, 500, 46, white, body, 30, RIGHT, MARK)
        s.text('RB_Count', 0, -318, 1180, 50, white, body, 32)
        s.text('RB_Help', 0, -376, 1180, 50, white, body, 30, ink=WHITE)
        s.close()
        r, depth, done = [], 0, False
        for k, d in s.win:
            if k == b'txl1':
                d = named(k, s.tex)
            elif k == b'fnl1':
                d = named(k, s.fonts)
            elif k == b'mat1':
                d = material_section(s.mats)
            elif k == b'pae1':
                depth -= 1
                if not depth:                                  # the end of what the root holds
                    r += s.out
                    done = True
            elif k == b'pas1':
                depth += 1
            r.append(d)
        if not done:
            raise SystemExit("the window of Magolor's talks is built differently: is this version 1.0.0?")
        return r


def made(romfs):
    a = load(os.path.join(romfs, BODY))
    items = list(files(a))
    f = dict(items)
    win = f['blyt/MahoroaWin.bflyt']
    parts = Menu(win, f['blyt/ChallengeDetailWin.bflyt']).build()
    new = bytearray(joined(win, parts))
    P('<H', new, 16, len(parts))
    return archive(a, [(n, bytes(new) if n == 'blyt/MahoroaWin.bflyt' else d) for n, d in items])


def main():
    romfs, out = sys.argv[1:3]
    p = os.path.join(out, BODY)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    b = made(romfs)
    with open(p, 'wb') as g:
        g.write(struct.pack('<I', len(b)) + zstandard.ZstdCompressor(level=12).compress(b))
    print('the menu for Magolor\'s screen: %d KB' % (len(b) >> 10))


if __name__ == '__main__':
    main()
