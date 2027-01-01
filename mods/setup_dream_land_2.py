"""setup_dream_land_2.py - the part of setup_star_gauntlet.py for Kirby's Dream Land 2: its bosses, and its Kirby as a character. Lies beside it in mods/, uses its Compiler.

    import setup_dream_land_2 as dl2
    rom2 = dl2.rom([named file or None], REPO)              the bytes of the player's own copy, or None
    fight2, world2, portraits2 = dl2.build(c, work, HERE)   compiled on this PC (only if rom2)
    more += ['--dream-land-2', file with rom2, portraits2]  for next_pictures.py and player_faces.py
    dl2.install(mods, fight2, world2, rom2)

The drawing, the sound output and the frame around the fight are those of mods/DreamLand; the two files that name Dream Land get the other name in the work folder.
"""
import glob
import os
import shutil
import zipfile
import zlib

SIZE, CRC = 524288, 0x8dc07c35
MEM = ('int _fltused;\n'
       'void *memcpy(void *d, const void *s, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = ((const char *)s)[i]; return d; }\n'
       'void *memset(void *d, int c, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = (char)c; return d; }\n')


def rom(named, repo):
    places = [p for p in named if p]
    for d in (os.path.join(repo, 'games'), os.path.join(repo, 'mods'), repo):
        places += sorted(glob.glob(os.path.join(d, '*.gb')) + glob.glob(os.path.join(d, '*.zip')))
    for p in places:
        try:
            if p.lower().endswith('.zip'):
                with zipfile.ZipFile(p) as z:
                    data = [z.read(i) for i in z.infolist() if i.file_size == SIZE and i.filename.lower().endswith(('.gb', '.gbc'))]
            else:
                with open(p, 'rb') as f:
                    data = [f.read(SIZE + 1)]
        except (OSError, zipfile.BadZipFile):
            continue
        for b in data:
            if len(b) == SIZE and zlib.crc32(b) == CRC:
                print("  Kirby's Dream Land 2: %s" % p)
                return b
    return None


def build(c, work, mods_source):
    """The fights, the original Kirby in Deluxe's own rooms, and the portraits. c: the Compiler of setup_star_gauntlet.py; mods_source: the folder mods of this project"""
    one, two = os.path.join(mods_source, 'DreamLand'), os.path.join(mods_source, 'DreamLand2')
    t = os.path.join(work, 'DreamLand2')
    shutil.rmtree(t, ignore_errors=True)
    for d in ('src', 'src_world', 'src_mod'):
        shutil.copytree(os.path.join(two, d), os.path.join(t, d))
    shutil.copytree(os.path.join(one, 'src_dx'), os.path.join(t, 'src_dx'))
    for a, b in (('src_world/host/star_whispy.c', 'src_world/host/star_whispy.c'), ('src_mod/dl1_snd.c', 'src_mod/dl2_snd.c'), ('src_world/host/sa_host.h', 'src_world/host/sa_host.h'), ('src_world/host/near.h', 'src_world/host/near.h')):
        with open(os.path.join(one, a), encoding='utf-8') as f:
            s = f.read()
        os.makedirs(os.path.dirname(os.path.join(t, b)), exist_ok=True)
        with open(os.path.join(t, b), 'w', encoding='utf-8') as f:
            f.write(s.replace('dl1', 'dl2').replace('DL1', 'DL2').replace('Dl1', 'Dl2'))
    machine, portraits = os.path.join(t, 'machine.c'), os.path.join(t, 'portraits.c')
    for p, files, end in ((machine, ('gb.c', 'dl2.c'), ''), (portraits, ('gb.c', 'dl2.c', 'dl2_portrait.c'), MEM)):
        with open(p, 'w') as f:
            f.write(''.join('#include "%s"\n' % os.path.join(t, 'src', n).replace('\\', '/') for n in files) + end)
    fight = c.dll('dl2_fight.dll', [(os.path.join(t, 'src_world', 'host', 'star_whispy.c'), ['-DDL2', '-DSHIP', '-I' + os.path.join(mods_source, 'StarAlliesWhispy', 'src')]), (machine, [])])
    world = c.dll('dl2_world.dll', [(os.path.join(t, 'src_mod', 'dl2_walk.c'), ['-DDL2_LOOK=2']), (machine, [])])
    return fight, world, c.dll('dl2_portrait.dll', [(portraits, [])])


def install(mods, fight, world, data):
    d = os.path.join(mods, 'DreamLand2')
    os.makedirs(d, exist_ok=True)
    shutil.copyfile(fight, os.path.join(d, 'dl2_fight.off'))
    shutil.copyfile(world, os.path.join(d, 'dl2_world.off'))
    with open(os.path.join(d, 'dl2.gb'), 'wb') as f:
        f.write(data)
