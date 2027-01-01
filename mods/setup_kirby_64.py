"""setup_kirby_64.py - the part of setup_star_gauntlet.py for the bosses of Kirby 64: The Crystal Shards (2000). Lies beside it in mods/, uses its Compiler.

    import setup_kirby_64 as k64
    rom5 = k64.rom([named file or None], REPO)              the bytes of the player's own copy, or None
    fight5, files5 = k64.build(c, work, HERE, rom5)         compiled on this PC (only if rom5)
    k64.screens(c, work, HERE, table, romfs)                the empty screens on which its rooms are shown, and the colours for them (table: dx_table2.bin)
    more += ['--kirby-64'] + files5[:2]                     for next_pictures.py: the ROM and k64_portrait.dll
    k64.install(mods, fight5, files5)
"""
import glob
import os
import shutil
import subprocess
import sys
import zipfile
import zlib

SIZE, CRC = 33554432, 0x20a1c120                            # USA, in the order that .z64 has
ENDS = ('.z64', '.n64', '.v64')


def ordered(b):
    """The three orders in which copies of such a cartridge are kept -> the one that .z64 has"""
    if b[:4] == b'\x80\x37\x12\x40':
        return b
    o = bytearray(len(b))
    if b[:4] == b'\x37\x80\x40\x12':
        o[0::2], o[1::2] = b[1::2], b[0::2]
    elif b[:4] == b'\x40\x12\x37\x80':
        for i in range(4):
            o[i::4] = b[3 - i::4]
    return bytes(o)


def rom(named, repo):
    places = [p for p in named if p]
    for d in (os.path.join(repo, 'games'), os.path.join(repo, 'games', '*'), os.path.join(repo, 'mods'), repo):      # games/*: a folder of its own
        places += sorted(p for e in ENDS + ('.zip',) for p in glob.glob(os.path.join(d, '*' + e)))
    for p in places:
        try:
            if p.lower().endswith('.zip'):
                with zipfile.ZipFile(p) as z:
                    data = [z.read(i) for i in z.infolist() if i.file_size == SIZE and i.filename.lower().endswith(ENDS)]
            elif os.path.getsize(p) == SIZE:
                with open(p, 'rb') as f:
                    data = [f.read()]
            else:
                continue
        except (OSError, zipfile.BadZipFile):
            continue
        for b in map(ordered, data):
            if zlib.crc32(b) == CRC:
                print('  Kirby 64: %s' % p)
                return b
    return None


def build(c, work, mods_source, data):
    """The fights and what makes their pictures. c: the Compiler of setup_star_gauntlet.py; mods_source: the folder mods of this project"""
    here = os.path.join(mods_source, 'Kirby64')
    lib = ['-I' + os.path.join(here, 'src', 'lib')]
    machine = [(os.path.join(here, 'src', n), lib) for n in ('k64.c', 'k64_draw.c')]
    fight = c.dll('k64_fight.dll', [(os.path.join(here, 'src_world', 'host', 'k64_host.c'), ['-DSHIP'])] + machine)
    files = [os.path.join(work, 'k64.z64'), c.dll('k64_portrait.dll', [(os.path.join(here, 'src', 'k64_portrait.c'), lib)] + machine), os.path.join(work, 'k64_colours.bin')]
    with open(files[0], 'wb') as f:
        f.write(data)
    return fight, files


def screens(c, work, mods_source, table, romfs):
    r = subprocess.run([sys.executable, os.path.join(mods_source, 'Kirby64', 'tools', 'k64_carrier.py'), c.romfs, table, romfs, os.path.join(work, 'k64_colours.bin')], capture_output=True, text=True, errors='replace')
    if r.returncode:
        raise SystemExit('\nStar Gauntlet was not set up: the screens for Kirby 64 could not be made.\n%s' % (r.stdout + r.stderr)[-3000:])
    print('  made the screens for Kirby 64', flush=True)


def install(mods, fight, files):
    d = os.path.join(mods, 'Kirby64')
    os.makedirs(d, exist_ok=True)
    shutil.copyfile(fight, os.path.join(d, 'k64_fight.off'))
    for p in (files[0], files[2]):
        shutil.copyfile(p, os.path.join(d, os.path.basename(p)))
