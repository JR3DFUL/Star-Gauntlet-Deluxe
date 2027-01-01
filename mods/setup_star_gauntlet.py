#!/usr/bin/env python3
"""Star Gauntlet: puts the ship, the run through all bosses and the bosses into an installed Kirby: Redream.

    python mods/setup_star_gauntlet.py [your Kirby's Dream Land .gb or .zip] [--out FOLDER]

Everything is compiled and converted on this PC with the compiler that Kirby: Redream brought along. Nothing of any game is in this folder:
- the bosses of Kirby's Dream Land need your own copy of that game (USA, Europe; .gb, or a .zip with it), named here or lying in the folder "games";
- the bosses of Kirby's Dream Land 2 need your own copy of that one (USA, Europe), lying in the folder "games";
- the bosses of Kirby's Adventure need your own copy of that one (NES, USA, Rev 1; .nes or .zip), lying in the folder "games";
- the bosses of Kirby's Dream Land 3 need your own copy of that one (SNES, USA; .sfc, .smc or .zip), lying in the folder "games";
- the Star Allies bosses need your own copy of Kirby Star Allies (1.0.0 without an update): the .nsp or .xci in games, unpacked here once with your own prod.keys (3 GB), or a
  folder with romfs and exefs, as games/StarAllies or named with --star-allies FOLDER; it is remembered.
Without any of them, the run has Deluxe's own bosses only.
"""
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path[:0] = [os.path.join(REPO, 'scripts')]
import build_location                                       # noqa: E402
import setup_dream_land_2 as dl2                            # noqa: E402
import setup_adventure as adv                               # noqa: E402
import setup_dream_land_3 as dl3                            # noqa: E402
import setup_kirby_64 as k64                                # noqa: E402
import setup_star_allies as sa                              # noqa: E402

DL_SIZE, DL_CRC = 262144, 0x40f25740
DREAM, HUB, DOOR = (os.path.join(HERE, n) for n in ('DreamLand', 'StarGauntletHub', 'StarGauntletDoorTest'))
KERNEL = ('CloseHandle CreateFileA CreateThread GetEnvironmentVariableA GetFileSize GetProcAddress GetTickCount LoadLibraryA MoveFileExA ReadFile ReadProcessMemory '
          'CreateEventA SetEvent WaitForSingleObject SetEnvironmentVariableA SetFilePointer Sleep VirtualAlloc VirtualFree VirtualProtect VirtualQuery WriteFile QueryPerformanceCounter QueryPerformanceFrequency')


def stop(text):
    sys.exit('\nStar Gauntlet was not set up: %s' % text)


def run(cmd, what):
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        stop('%s did not work.\n%s' % (what, (r.stdout + r.stderr)[-3000:]))


class Compiler:
    def __init__(self, build, work):
        with open(os.path.join(build, 'state.json'), encoding='utf-8') as f:
            state = json.load(f)
        self.romfs = state.get('dump', {}).get('romfs') or os.path.join(build, 'dump', 'romfs')
        clang = state.get('tools', {}).get('clang') or ''
        for p in (clang, os.path.join(os.path.dirname(build), 'deps', 'llvm', 'bin', 'clang.exe'), os.path.join(REPO, 'deps', 'llvm', 'bin', 'clang.exe')):
            if os.path.isfile(p):
                self.bin = os.path.dirname(p)
                break
        else:
            stop('the compiler of Kirby: Redream was not found. Install Kirby: Redream first.')
        self.work = work
        res = subprocess.run([self.tool('clang'), '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
        self.flags = ['--target=x86_64-pc-windows-msvc', '-O2', '-w', '-ffreestanding', '-fno-builtin', '-nostdlibinc', '-isystem', os.path.join(res, 'include')]
        # the list of Windows functions the mods call: from an empty library with the same names (it is only linked against, never used)
        stub, self.lib = os.path.join(work, 'names.c'), os.path.join(work, 'k.lib')
        with open(stub, 'w') as f:
            f.writelines('__declspec(dllexport) void %s(void) {}\n' % n for n in KERNEL.split())
        run([self.tool('clang')] + self.flags + ['-c', stub, '-o', stub + '.obj'], 'Making the import list')
        run([self.tool('lld-link'), '/dll', '/noentry', '/nodefaultlib', '/machine:x64', stub + '.obj', '/out:' + os.path.join(work, 'KERNEL32.dll'), '/implib:' + self.lib], 'Making the import list')
        os.remove(os.path.join(work, 'KERNEL32.dll'))

    def tool(self, name):
        return os.path.join(self.bin, name + '.exe')

    def dll(self, name, units):
        """units: [(source file, [-D...])]"""
        obj, out = [], os.path.join(self.work, name)
        for i, (src, defs) in enumerate(units):
            obj.append('%s.%d.obj' % (out, i))
            run([self.tool('clang')] + self.flags + defs + ['-c', src, '-o', obj[-1]], 'Compiling %s' % name)
        run([self.tool('lld-link'), '/dll', '/noentry', '/nodefaultlib', '/machine:x64'] + obj + [self.lib, '/out:' + out], 'Linking %s' % name)
        print('  built %s' % name, flush=True)
        return out


def dream_land(named):
    """The bytes of the player's Kirby's Dream Land, or None"""
    places = [named] if named else []
    for d in (os.path.join(REPO, 'games'), HERE, REPO):
        places += sorted(glob.glob(os.path.join(d, '*.gb')) + glob.glob(os.path.join(d, '*.zip')))
    for p in places:
        try:
            if p.lower().endswith('.zip'):
                with zipfile.ZipFile(p) as z:
                    data = [z.read(i) for i in z.infolist() if i.file_size == DL_SIZE and i.filename.lower().endswith('.gb')]
            else:
                with open(p, 'rb') as f:
                    data = [f.read(DL_SIZE + 1)]
        except (OSError, zipfile.BadZipFile) as e:
            if p == named:
                stop('%s cannot be read (%s).' % (p, e))
            continue
        for b in data:
            if len(b) == DL_SIZE and zlib.crc32(b) == DL_CRC:
                print('  Kirby\'s Dream Land: %s' % p)
                return b
        if p == named:
            stop('%s is not the version of Kirby\'s Dream Land this needs (USA, Europe: %d bytes, CRC32 %08x).' % (p, DL_SIZE, DL_CRC))
    return None


def put(src, folder, name=None):
    os.makedirs(folder, exist_ok=True)
    shutil.copyfile(src, os.path.join(folder, name or os.path.basename(src)))


def main():
    args, out = sys.argv[1:], None
    if '--out' in args:
        k = args.index('--out')
        out = args[k + 1]
        del args[k:k + 2]
    allies_files = None
    if '--star-allies' in args:                                 # the files of the player's own copy of Kirby Star Allies (a folder with its romfs and exefs)
        k = args.index('--star-allies')
        allies_files = args[k + 1]
        del args[k:k + 2]
    build = build_location.get()
    usual = r'C:\Games\KirbyRedream\build'                      # where the setup program of Kirby: Redream puts it
    if not os.path.isfile(os.path.join(build, 'state.json')) and os.path.isfile(os.path.join(usual, 'state.json')):
        build = build_location.save(usual)
    if not os.path.isfile(os.path.join(build, 'state.json')):
        stop('Kirby: Redream is not installed yet (nothing in %s). Open "Star Gauntlet Deluxe.bat" and choose Install.' % build)
    mods, work = out or os.path.join(build, 'mods'), os.path.join(build, 'cache', 'star_gauntlet')
    os.makedirs(work, exist_ok=True)
    print('Star Gauntlet: setting up in %s' % mods, flush=True)
    c, rom, rom2, rom3 = Compiler(build, work), dream_land(args[0] if args else None), dl2.rom([], REPO), adv.rom([], REPO)
    rom4, rom5 = dl3.rom([], REPO), k64.rom([], REPO)

    hub = c.dll('hub.dll', [(os.path.join(HUB, 'hub.c'), [])])
    if rom:
        machine = os.path.join(work, 'machine.c')
        with open(machine, 'w') as f:
            f.write(''.join('#include "%s"\n' % os.path.join(DREAM, 'src', n).replace('\\', '/') for n in ('gb.c', 'dl1.c')))
        fight = c.dll('dl1_fight.dll', [(os.path.join(DREAM, 'src_world', 'host', 'star_whispy.c'), ['-DDL1', '-DSHIP', '-I' + os.path.join(HERE, 'StarAlliesWhispy', 'src')]), (machine, [])])
        world = c.dll('dl1_world.dll', [(os.path.join(DREAM, *n), ['-DDL1_LOOK=2']) for n in (('src', 'gb.c'), ('src', 'dl1.c'), ('src_mod', 'dl1_walk.c'))])
        portraits = os.path.join(work, 'portraits.c')
        with open(portraits, 'w') as f:
            f.write(''.join('#include "%s"\n' % os.path.join(DREAM, 'src', n).replace('\\', '/') for n in ('gb.c', 'dl1.c', 'dl1_portrait.c')))
            f.write('void *memcpy(void *d, const void *s, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = ((const char *)s)[i]; return d; }\n'
                    'void *memset(void *d, int c, unsigned long long n) { for (unsigned long long i = 0; i < n; i++) ((volatile char *)d)[i] = (char)c; return d; }\n')
        portraits = c.dll('dl1_portrait.dll', [(portraits, [])])
    if rom2:
        fight2, world2, portraits2 = dl2.build(c, work, HERE)
    if rom3:
        fight3, world3, portraits3 = adv.build(c, work, HERE)
    if rom4:
        fight4, world4, files4 = dl3.build(c, work, HERE, rom4)
    if rom5:
        fight5, files5 = k64.build(c, work, HERE, rom5)
    seen = os.path.join(mods, 'StarGauntletHub', 'star_allies.txt')      # where they were the last time
    if not allies_files and os.path.isfile(seen):
        with open(seen, encoding='utf-8') as f:
            allies_files = f.read().strip()
    try:
        dump = sa.dump([allies_files], REPO, work)
    except sa.Failed as e:
        stop(str(e))
    if dump:
        allies_files = os.path.join(dump, 'romfs')
        print('  making the bosses of Kirby Star Allies (the first time about five minutes) ...', flush=True)
        try:
            made = sa.build(c, dump, work, sa.source(HERE))
        except sa.Failed as e:
            stop('the bosses of Kirby Star Allies could not be made.\n%s' % e)
    if rom or rom2 or rom3 or rom4 or rom5:                                             # what the pixel figures of the old games are drawn with
        romfs, table = os.path.join(work, 'dl_romfs'), os.path.join(work, 'dx_table2.bin')
        if not os.path.isfile(table):
            print('  working out the colours (once, about a minute) ...', flush=True)
            run([sys.executable, os.path.join(DREAM, 'tools', 'dx_table2.py'), 'game', c.romfs, table + '.tmp'], 'Working out the colours')
            os.replace(table + '.tmp', table)
        env = dict(os.environ, DX_TABLE=table)
        r = subprocess.run([sys.executable, os.path.join(DREAM, 'tools', 'dx_carrier.py'), c.romfs, romfs], capture_output=True, text=True, errors='replace', env=env)
        if r.returncode:
            stop('making the pixel models did not work.\n%s' % (r.stdout + r.stderr)[-3000:])
        print('  made the pixel models', flush=True)
        if rom5:
            k64.screens(c, work, HERE, table, romfs)

    d = os.path.join(mods, 'StarGauntletDoorTest')
    put(os.path.join(DOOR, 'start_door_test.py'), d)
    with open(os.path.join(d, 'where.txt'), 'w', encoding='utf-8') as f:
        f.write(REPO + '\n')
    d = os.path.join(mods, 'StarGauntletHub')
    put(hub, d, 'hub.off')
    for n in ('start_hub.py', 'bosses.json'):
        put(os.path.join(HUB, n), d)
    # the pictures of the bosses of other games for the display before a fight
    more = []
    if allies_files and os.path.isfile(os.path.join(allies_files, 'lyt', 'Arena', 'Parts', 'Step.arc.cmp')):
        more += ['--star-allies', allies_files]
        with open(seen, 'w', encoding='utf-8') as f:
            f.write(allies_files + '\n')
    if rom:
        with open(os.path.join(work, 'dl1.gb'), 'wb') as f:
            f.write(rom)
        more += ['--dream-land', os.path.join(work, 'dl1.gb'), portraits]
    if rom2:
        with open(os.path.join(work, 'dl2.gb'), 'wb') as f:
            f.write(rom2)
        more += ['--dream-land-2', os.path.join(work, 'dl2.gb'), portraits2]
    if rom3:
        with open(os.path.join(work, 'adv.nes'), 'wb') as f:
            f.write(rom3)
        more += ['--adventure', os.path.join(work, 'adv.nes'), portraits3]
    if rom4:
        more += ['--dream-land-3'] + files4
    if rom5:
        more += ['--kirby-64'] + files5[:2]
    pictures = os.path.join(work, 'pictures')
    run([sys.executable, os.path.join(HUB, 'menu_layout.py'), c.romfs, pictures], 'Making the menu for Magolor\'s screen')
    shutil.copytree(os.path.join(pictures, 'lyt'), os.path.join(d, 'romfs', 'lyt'), dirs_exist_ok=True)
    print('  made the menu for Magolor\'s screen', flush=True)
    if more:
        run([sys.executable, os.path.join(HUB, 'next_pictures.py'), c.romfs, pictures] + more, 'Making the pictures of the next boss')
        run([sys.executable, os.path.join(HUB, 'player_faces.py'), c.romfs, pictures] + more, 'Making the faces of the characters')
        shutil.copytree(os.path.join(pictures, 'lyt'), os.path.join(d, 'romfs', 'lyt'), dirs_exist_ok=True)
        put(os.path.join(pictures, 'next_pictures.txt'), d)
        print('  made the pictures of the next boss and the faces of the characters', flush=True)
    if rom:
        d = os.path.join(mods, 'DreamLand')
        put(fight, d, 'dl1_fight.off')
        put(world, d, 'dl1_world.off')
        put(os.path.join(DREAM, 'start_dreamland_test.py'), d)
        with open(os.path.join(d, 'dl1.gb'), 'wb') as f:
            f.write(rom)
        shutil.copytree(romfs, os.path.join(d, 'romfs.off'), dirs_exist_ok=True)
    if rom2:
        dl2.install(mods, fight2, world2, rom2)
        shutil.copytree(romfs, os.path.join(mods, 'StarGauntletHub', 'romfs'), dirs_exist_ok=True)
    if rom3:
        adv.install(mods, fight3, world3, rom3)
        shutil.copytree(romfs, os.path.join(mods, 'StarGauntletHub', 'romfs'), dirs_exist_ok=True)
    if rom4:
        dl3.install(mods, fight4, world4, files4)
        shutil.copytree(romfs, os.path.join(mods, 'StarGauntletHub', 'romfs'), dirs_exist_ok=True)
    if rom5:
        k64.install(mods, fight5, files5)
        shutil.copytree(romfs, os.path.join(mods, 'StarGauntletHub', 'romfs'), dirs_exist_ok=True)
    if dump:
        sa.install(mods, made)
    allies = [n for n in ('StarAlliesWhispy', 'StarAlliesYggy') if os.path.isfile(os.path.join(mods, n, 'star_whispy.off'))]
    print('\nReady. Bosses in the run: Deluxe%s%s%s%s%s%s.' % (', Dream Land' if rom else '', ', Dream Land 2' if rom2 else '', ', Adventure' if rom3 else '', ', Dream Land 3' if rom4 else '', ', Kirby 64' if rom5 else '', ', Star Allies' if allies else ''))
    for there, name in ((rom, 'Kirby\'s Dream Land'), (rom2, 'Kirby\'s Dream Land 2'), (rom3, 'Kirby\'s Adventure'), (rom4, 'Kirby\'s Dream Land 3'), (rom5, 'Kirby 64')):
        if not there:
            print('For the bosses of %s, put your own copy (as a file or .zip) into the folder "games" and start this again.' % name)
    print('Start it with "Star Gauntlet Deluxe.bat".')
    return 0


if __name__ == '__main__':
    sys.exit(main())
