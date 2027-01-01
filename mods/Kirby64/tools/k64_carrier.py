"""Makes the screens on which the rooms of Kirby 64 are shown: twelve empty flat models, each with a picture of its own that the DLL (src_dx/k64_screen.c) writes while the game runs.

    python k64_carrier.py <Deluxe romfs> <colour table of dx_table2.py> <output romfs> <colour table for the DLL>

-> gfx/Step/Weapon/PixScreen/Model.bfres.cmp and the table: for each of the 65536 colours of 5, 6 and 5 bits the red, green and blue byte that look like it on Deluxe's screen.
Four for what lies behind Deluxe's players (they cover); for what lies in front of them four that add their light and four that
multiply what is there already, because the shader has no cover of its own for each point (see src_dx/k64_screen.h). Own geometry and empty pictures; material and shader
come out of the player's own Deluxe file (see DreamLand/tools/dx_carrier.py), so the output is game data: keep it on this PC, never commit it."""
import os
import struct
import sys

H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, '..', '..', 'DreamLand', 'tools'))
import dx_carrier as dx                                                         # noqa: E402

W, HIGH, COPIES = 900, 516, 4                                                   # three times 300 x 172, the part of the original's picture above its own panel
OUT = r'\gfx\Step\Weapon\PixScreen\Model.bfres.cmp'
BEHIND = {'blendEnabled': 0, 'depthWriteEnabled': 1, 'sourceColorBlendFactor': 'one', 'destinationColorBlendFactor': 'zero'}
ADD = {'blendEnabled': 1, 'depthWriteEnabled': 0, 'sourceColorBlendFactor': 'one', 'destinationColorBlendFactor': 'one', 'renderOrder': 2}
MULTIPLY = {'blendEnabled': 1, 'depthWriteEnabled': 0, 'sourceColorBlendFactor': 'zero', 'destinationColorBlendFactor': 'sourceColor', 'renderOrder': 1}
KINDS = [BEHIND] * COPIES + [ADD] * COPIES + [MULTIPLY] * COPIES


def empty(w, h):
    """a picture of w x h points of four bytes (red, green, blue as sRGB, cover), nothing in it: (w, h, bytes, block height exponent, format, channels)"""
    pitch, rows = (w * 4 + 63) // 64, (h + 127) // 128
    return w, h, bytes(pitch * rows * 8192), 4, 0x0b06, bytes((2, 3, 4, 5))


def table(name):
    """the brightnesses of dx_table2.py as sRGB bytes"""
    t = struct.unpack('<196608f', open(name, 'rb').read())
    b = lambda v: 0 if v <= 0 else 255 if v >= 1 else int((v * 12.92 if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055) * 255 + .5)
    return b''.join(struct.pack('<4B', b(t[3 * i]), b(t[3 * i + 1]), b(t[3 * i + 2]), 0) for i in range(65536))


if __name__ == '__main__':
    romfs, colours, out, own = sys.argv[1:5]
    source, mat = dx.KINDS['flat'][:2]
    models = [('Scr' + chr(65 + i), 1, 1, (0, 0, 0), (2.5, 1.5, .1)) for i in range(len(KINDS))]
    each = [(kind, 'Screen' + chr(65 + i), empty(W, HIGH)) for i, kind in enumerate(KINDS)]
    z = dx.pack(dx.build(dx.fres.load(romfs + source), mat, {}, None, models, each))
    os.makedirs(os.path.dirname(out + OUT), exist_ok=True)
    with open(out + OUT, 'wb') as f:
        f.write(z)
    with open(own, 'wb') as f:
        f.write(table(colours))
    print('  screens: %s, %d bytes' % (OUT, len(z)))
