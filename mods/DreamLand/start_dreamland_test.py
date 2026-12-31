"""Star Gauntlet: Kirby's Dream Land (Game Boy) in Kirby's Return to Dream Land Deluxe, test starter.

    start_dreamland_test.py                      the original Whispy Woods fight as a 2D level, played with Deluxe's 3D Kirby
    start_dreamland_test.py --kirby original     the same fight, played with the original Kirby
    start_dreamland_test.py --world              the original Kirby in Deluxe's own 3D world
    --look sprite | extruded | voxel             how the pixels are shown (default: voxel)

The original program runs live, from your own copy of the game: a .gb file, or a .zip with one in it, given once with --rom <file>.
It is only read, checked and kept as dl1.gb next to this file; it never belongs into an upload or a commit.
The code parts (dl1_fight.off, dl1_world.off) and the model files (romfs.off) are names the game ignores, so the desktop shortcut plays
the normal game; one code part and the model files are switched on while this test runs.
"""
import os
import shutil
import sys
import zipfile
import zlib

MOD = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(MOD), 'StarGauntletDoorTest'))
import start_door_test as door                               # noqa: E402

DLL_ON = os.path.join(MOD, 'dl1.dll')
FILES_ON, FILES_OFF = os.path.join(MOD, 'romfs'), os.path.join(MOD, 'romfs.off')
ROM, SIZE, CRC = os.path.join(MOD, 'dl1.gb'), 262144, 0x40F25740
LOOKS, KIRBYS = ('sprite', 'extruded', 'voxel'), ('deluxe', 'original')


def read_rom(path):
    if path.lower().endswith('.zip'):
        with zipfile.ZipFile(path) as z:
            names = [n for n in z.namelist() if n.lower().endswith('.gb')]
            return z.read(names[0]) if names else b''
    with open(path, 'rb') as f:
        return f.read(SIZE + 1)


def take_rom(path):
    data = read_rom(path)
    if len(data) != SIZE or zlib.crc32(data) != CRC:
        print("That is not the known version of Kirby's Dream Land (USA, Europe): %s" % path)
        return False
    if os.path.abspath(path) != ROM:
        with open(ROM, 'wb') as f:
            f.write(data)
    return True


def option(name, allowed, default):
    if name not in sys.argv:
        return default
    k = sys.argv.index(name)
    value = sys.argv[k + 1] if k + 1 < len(sys.argv) else ''
    del sys.argv[k:k + 2]
    if allowed and value not in allowed:
        sys.exit('%s can be: %s' % (name, ', '.join(allowed)))
    return value


def switch(part):
    """part: 'fight' or 'world' puts that code part and the model files on; None puts everything back"""
    if os.path.isfile(DLL_ON):
        os.remove(DLL_ON)                                    # only ever a copy of one of the two .off files
    if part is None:
        if os.path.isdir(FILES_ON) and not os.path.exists(FILES_OFF):
            os.replace(FILES_ON, FILES_OFF)
        return True
    source = os.path.join(MOD, 'dl1_%s.off' % part)
    if os.path.isdir(FILES_OFF) and not os.path.exists(FILES_ON):
        os.replace(FILES_OFF, FILES_ON)
    if not os.path.isfile(source) or not os.path.isdir(FILES_ON):
        return False
    shutil.copyfile(source, DLL_ON)
    return True


def main():
    rom = option('--rom', None, ROM)
    look, kirby = option('--look', LOOKS, 'voxel'), option('--kirby', KIRBYS, 'deluxe')
    world = '--world' in sys.argv
    sys.argv[1:] = [a for a in sys.argv[1:] if a != '--world']
    if not os.path.isfile(rom):
        print("Your own copy of Kirby's Dream Land is needed once: start with --rom <file>")
        return 1
    if not take_rom(rom):
        return 1
    os.environ['DL1_ROM'] = ROM
    os.environ['DL1_LOOK'] = str(LOOKS.index(look))
    os.environ['DL1_KIRBY'] = str(KIRBYS.index('original' if world else kirby))
    os.environ['DL1_WORLD'] = '1' if world else '0'
    if not switch('world' if world else 'fight'):
        switch(None)
        print('A part of this mod is missing in %s' % MOD)
        return 1
    try:
        return door.main()
    finally:
        switch(None)


if __name__ == '__main__':
    sys.exit(main())
