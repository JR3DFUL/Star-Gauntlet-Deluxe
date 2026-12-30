"""setup_adventure.py - the part of setup_star_gauntlet.py for the bosses of Kirby's Adventure (1993). Lies beside it in mods/, uses its Compiler.

    import setup_adventure as adv
    rom3 = adv.rom([named file or None], REPO)              the bytes of the player's own copy, or None
    fight3, world3, portraits3 = adv.build(c, work, HERE)   compiled on this PC (only if rom3)
    more += ['--adventure', file with rom3, portraits3]     for next_pictures.py and player_faces.py
    adv.install(mods, fight3, world3, rom3)

The fight draws with the same empty models as the bosses of Dream Land (tools/dx_carrier.py there).
"""
import glob
import os
import shutil
import zipfile
import zlib

SIZE, CRC = 786448, 0x5ed6f221                               # USA, Rev 1; the sum without the 16 bytes in front


def rom(named, repo):
    places = [p for p in named if p]
    for d in (os.path.join(repo, 'games'), os.path.join(repo, 'mods'), repo):
        places += sorted(glob.glob(os.path.join(d, '*.nes')) + glob.glob(os.path.join(d, '*.zip')))
    for p in places:
        try:
            if p.lower().endswith('.zip'):
                with zipfile.ZipFile(p) as z:
                    data = [z.read(i) for i in z.infolist() if i.file_size == SIZE and i.filename.lower().endswith('.nes')]
            else:
                with open(p, 'rb') as f:
                    data = [f.read(SIZE + 1)]
        except (OSError, zipfile.BadZipFile):
            continue
        for b in data:
            if len(b) == SIZE and zlib.crc32(b[16:]) == CRC:
                print("  Kirby's Adventure: %s" % p)
                return b
    return None


def build(c, work, mods_source):
    """The fights, the original Kirby for all rooms and the portraits. c: the Compiler of setup_star_gauntlet.py; mods_source: the folder mods of this project"""
    here, r = os.path.join(mods_source, 'Adventure'), []
    for name, files in (('adv_machine.c', ('nes.c', 'adv.c')), ('adv_portraits.c', ('nes.c', 'adv.c', 'adv_portrait.c', 'adv_mem.c'))):
        r.append(os.path.join(work, name))
        with open(r[-1], 'w') as f:
            f.write(''.join('#include "%s"\n' % os.path.join(here, 'src', n).replace('\\', '/') for n in files))
    fight = c.dll('adv_fight.dll', [(os.path.join(here, 'src_world', 'host', 'adv_host.c'), ['-DSHIP']), (r[0], [])])
    world = c.dll('adv_world.dll', [(os.path.join(here, 'src_mod', 'adv_walk.c'), []), (r[0], [])])
    return fight, world, c.dll('adv_portrait.dll', [(r[1], [])])


def install(mods, fight, world, data):
    d = os.path.join(mods, 'Adventure')
    os.makedirs(d, exist_ok=True)
    shutil.copyfile(fight, os.path.join(d, 'adv_fight.off'))
    shutil.copyfile(world, os.path.join(d, 'adv_world.off'))
    with open(os.path.join(d, 'adv.nes'), 'wb') as f:
        f.write(data)
