"""setup_dream_land_3.py - the part of setup_star_gauntlet.py for the bosses of Kirby's Dream Land 3 (1997). Lies beside it in mods/, uses its Compiler.

    import setup_dream_land_3 as dl3
    rom4 = dl3.rom([named file or None], REPO)              the bytes of the player's own copy, or None
    fight4, world4, files4 = dl3.build(c, work, HERE, rom4)         compiled on this PC (only if rom4), and the state from which every fight begins, made from the ROM
    more += ['--dream-land-3'] + files4                     for next_pictures.py: the ROM, that state, dl3_portrait.dll
    dl3.install(mods, fight4, world4, files4)

The fight draws with the same empty models as the bosses of Dream Land (tools/dx_carrier.py there).
"""
import ctypes
import glob
import os
import shutil
import zipfile
import zlib

SIZE, CRC = 4194304, 0xec8a48f6                              # USA; without the 512 bytes that some copies have in front
MEM = ('int _fltused;\n'
       'void *memcpy(void *d, const void *s, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = ((const char *)s)[i]; return d; }\n'
       'void *memset(void *d, int c, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = (char)c; return d; }\n'
       'int memcmp(const void *a, const void *b, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) if (((const unsigned char *)a)[i] != ((const unsigned char *)b)[i]) return ((const unsigned char *)a)[i] < ((const unsigned char *)b)[i] ? -1 : 1; return 0; }\n')
ENDS = ('.sfc', '.smc')


def rom(named, repo):
    places = [p for p in named if p]
    for d in (os.path.join(repo, 'games'), os.path.join(repo, 'games', '*'), os.path.join(repo, 'mods'), repo):      # games/*: a folder of its own
        places += sorted(p for e in ENDS + ('.zip',) for p in glob.glob(os.path.join(d, '*' + e)))
    for p in places:
        try:
            if p.lower().endswith('.zip'):
                with zipfile.ZipFile(p) as z:
                    data = [z.read(i) for i in z.infolist() if i.file_size in (SIZE, SIZE + 512) and i.filename.lower().endswith(ENDS)]
            else:
                with open(p, 'rb') as f:
                    data = [f.read(SIZE + 513)]
        except (OSError, zipfile.BadZipFile):
            continue
        for b in data:
            b = b[512:] if len(b) == SIZE + 512 else b
            if len(b) == SIZE and zlib.crc32(b) == CRC:
                print("  Kirby's Dream Land 3: %s" % p)
                return b
    return None


def build(c, work, mods_source, data):
    """The fights, the original Kirby for all other rooms (dl3_world.dll), Gooey for them (dl3_gooey.dll), and what is made from the ROM. c: the Compiler of setup_star_gauntlet.py; mods_source: the folder mods of this project"""
    here, r = os.path.join(mods_source, 'DreamLand3'), []
    for name, files, end in (('dl3_machine.c', ('snes.c', 'dl3.c'), ''), ('dl3_portraits.c', ('snes.c', 'dl3.c', 'dl3_portrait.c'), MEM)):
        r.append(os.path.join(work, name))
        with open(r[-1], 'w') as f:
            f.write(''.join('#include "%s"\n' % os.path.join(here, 'src', n).replace('\\', '/') for n in files) + end)
    fight = c.dll('dl3_fight.dll', [(os.path.join(here, 'src_world', 'host', 'dl3_host.c'), ['-DSHIP']), (r[0], [])])
    world = c.dll('dl3_world.dll', [(os.path.join(here, 'src_mod', 'dl3_walk.c'), ['-DDL3_LOOK=2']), (r[0], [])])
    gooey = c.dll('dl3_gooey.dll', [(os.path.join(here, 'src_mod', 'dl3_walk.c'), ['-DDL3_LOOK=2', '-DGOOEY']), (r[0], [])])
    files = [os.path.join(work, 'dl3.sfc'), os.path.join(work, 'dl3_start.bin'), c.dll('dl3_portrait.dll', [(r[1], [])])]
    with open(files[0], 'wb') as f:
        f.write(data)
    make = ctypes.CDLL(os.path.abspath(files[2])).dl3_make_start
    make.argtypes, make.restype = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32], ctypes.c_uint32
    out = ctypes.create_string_buffer(1 << 21)
    n = make(data, len(data), out, len(out))
    if not n:
        raise SystemExit("\nStar Gauntlet was not set up: the start of Kirby's Dream Land 3 could not be made.")
    with open(files[1], 'wb') as f:
        f.write(out.raw[:n])
    print("  made the start of Kirby's Dream Land 3", flush=True)
    return fight, (world, gooey), files


def install(mods, fight, world, files):
    d = os.path.join(mods, 'DreamLand3')
    os.makedirs(d, exist_ok=True)
    shutil.copyfile(fight, os.path.join(d, 'dl3_fight.off'))
    shutil.copyfile(world[0], os.path.join(d, 'dl3_world.off'))
    shutil.copyfile(world[1], os.path.join(d, 'dl3_gooey.off'))
    for p in files[:2]:
        shutil.copyfile(p, os.path.join(d, os.path.basename(p)))
