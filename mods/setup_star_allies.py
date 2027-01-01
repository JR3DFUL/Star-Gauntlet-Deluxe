#!/usr/bin/env python3
"""setup_star_allies.py - the part of setup_star_gauntlet.py for the bosses of Kirby Star Allies. Lies beside it in mods/, uses its Compiler.

    import setup_star_allies as allies
    dump = allies.dump([named folder or file or None], REPO, work)      the player's own dump, or None; made from the game file if there is only that
    made = allies.build(c, dump, work, allies.source(HERE))     everything made on this PC (only if dump): {boss: finished mod folder}
    allies.install(mods, made)

or alone, everything into a folder of its own:

    python mods/setup_star_allies.py --star-allies FOLDER --out FOLDER [--bosses whispy,kracko] [--source FOLDER]

FOLDER of --star-allies is the player's own dump of Kirby Star Allies, version 1.0.0, with "romfs" (all files) and "exefs" (the program: main) in it.
Nothing of any game is in this folder: models, effects, light, texts, sounds, the lists of names and numbers and the tables the fights are compiled with come out of the two games' own files, here.
Each boss is one mod folder: star_whispy.off (the fight), romfs.off (what is laid over the game), data (what the fight reads by itself).
"""
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
GRADES = r'\gfx\Step\Rendering\ColorGrading.bfres.cmp', r'\cinemoparam\Step\Rendering\ColorGrading.cndbin', r'\shader\ColorGrading\ColorGrading.bfsha'
BOSSES = ('whispy', 'yggy', 'kracko', 'thunder', 'bknight', 'fire', 'ice', 'thunderex', 'fireex', 'iceex', 'hiness', 'mknight', 'dedede', 'ponkon', 'void')
STEP = 13158704, 0x49281660      # size and check number of romfs/mint/Step.bin of version 1.0.0: places in his files are known for this one only
SCRIPTS = ('App', 'Default', 'Step')
MADE = ('hero_auto.h', 'aura_curve.h', 'blur_curve.h', 'blur_table.h', 'fruit_curve.h', 'fx_anim.h', 'fx_table.h', 'fx_table_yggy.h', 'fx_rows_ability.h', 'sa_dyna_gen.h')     # never in the repo
# the animations whose lengths the scripts ask for, in every fight (path under gfx, name of a material animation or none)
ANIMS = ['Step/Enemy/Whispywoods/' + n for n in ('Motion', 'Weapon/AirBall', 'Weapon/Apple', 'Weapon/BurstFruit', 'Weapon/BurstFruitBig', 'Weapon/Cherry', 'Weapon/CherryGold', 'Weapon/DarkAirBall', 'Weapon/DarkStar', 'Weapon/Tear')] + \
        ['Common/Hero/' + n for n in ('Waddledee/Motion', 'Waddledee/Parasol', 'Knucklejoe/Motion', 'Kirby/Normal/Motion', 'Kirby/Parasol/Parasol', 'BurningLeo/Motion', 'Bladeknight/Motion', 'Chilly/Motion')]
ANIMS_MAT = [('Step/Enemy/Whispywoods/Motion', 'DarkAuraDisappear'), ('Common/Hero/Knucklejoe/Motion', 'FaceSubWink_tp'), ('Common/Hero/Waddledee/Motion', 'FaceSubWink_tp')]


class Failed(Exception):
    pass


def dump(named, repo, work=None):
    """The player's dump: a folder with romfs and exefs/main. A named romfs folder is fine as well. Without one, the player's own game file is unpacked into work, once"""
    own = [os.path.join(work, 'StarAllies', 'dump')] if work else []
    found = _dump([p for p in named if p and not os.path.isfile(p)] + [os.path.join(repo, 'games', n) for n in ('StarAllies', 'Kirby Star Allies')] + own)
    if not found and work:
        package = game_file([p for p in named if p and os.path.isfile(p)], repo)
        if package:
            unpack(package, own[0], repo)
            found = _dump(own)
            if not found:
                shutil.rmtree(own[0], ignore_errors=True)       # another version: nothing of it is of use here
    return found


def game_file(named, repo):
    """The player's game file: named, or in games/ under its number or its name; updates (their numbers end in 800) are not wanted"""
    for d in (os.path.join(repo, 'games'), repo):
        for n in sorted(os.listdir(d)) if os.path.isdir(d) else ():
            low = n.lower()
            if low.endswith(('.nsp', '.xci', '.nsz')) and ('01007e3006dda000' in low or re.search(r'star.?allies', low)) and '01007e3006dda800' not in low and not re.search(r'update|\[v[1-9]', low):
                named.append(os.path.join(d, n))
    return named[0] if named else None


def unpack(package, out, repo):
    """With the unpacker of Kirby: Redream (tools/extract), as its installer does with Return to Dream Land Deluxe, and with the player's own prod.keys"""
    print('  Kirby Star Allies: unpacking %s (about 3 GB, once, a few minutes) ...' % os.path.basename(package), flush=True)
    env, part, keys = dict(os.environ), out + '.part', os.path.join(repo, 'games', 'prod.keys')
    if 'SSBU_PROD_KEYS' not in env and os.path.isfile(keys):
        env['SSBU_PROD_KEYS'] = keys
    env.setdefault('SSBU_TMP', out + '.tmp')
    shutil.rmtree(part, ignore_errors=True)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    r = subprocess.run([sys.executable, os.path.join(repo, 'tools', 'extract', 'dump_folder.py'), package, part], capture_output=True, text=True, errors='replace', env=env)
    if env['SSBU_TMP'] == out + '.tmp':
        shutil.rmtree(out + '.tmp', ignore_errors=True)
    if r.returncode or not os.path.isfile(os.path.join(part, 'exefs', 'main')):
        shutil.rmtree(part, ignore_errors=True)
        why = [l.strip() for l in (r.stderr or r.stdout or '').splitlines() if l.strip()][-1:]
        raise Failed('%s could not be unpacked: %s\nprod.keys has to be from the same console as the game: put it into the folder "games", or where the installer of Kirby: Redream found it.' % (os.path.basename(package), ''.join(why)))
    shutil.rmtree(out, ignore_errors=True)
    os.replace(part, out)


def _dump(places):
    for p in places:
        for d in (p, os.path.dirname(os.path.normpath(p))):
            if os.path.isfile(os.path.join(d, 'romfs', 'mint', 'Step.bin')) and os.path.isfile(os.path.join(d, 'exefs', 'main')):
                with open(os.path.join(d, 'romfs', 'mint', 'Step.bin'), 'rb') as f:
                    b = f.read()
                if (len(b), zlib.crc32(b)) != STEP:
                    print('  %s is another version of Kirby Star Allies; this needs 1.0.0 without an update' % d)
                    continue
                print('  Kirby Star Allies: %s' % d)
                return os.path.abspath(d)
    return None


def source(mods_source):
    """(code of the fights, converters)"""
    a = os.path.join(mods_source, 'StarAlliesWhispy')
    return os.path.join(a, 'src'), os.path.join(a, 'tools')


class Maker:
    def __init__(self, c, sa, work, src):
        self.c, self.work, (self.code, self.tools) = c, os.path.join(work, 'StarAllies'), src
        self.S, self.D, self.gen = os.path.join(sa, 'romfs').replace('/', '\\'), os.path.abspath(c.romfs).replace('/', '\\'), os.path.join(self.work, 'gen')
        self.sa = sa
        os.makedirs(self.gen, exist_ok=True)
        # what was made is used again as long as the converters and the two dumps are the same
        k = 0
        for n in sorted(os.listdir(self.tools)):
            if n.endswith('.py'):
                with open(os.path.join(self.tools, n), 'rb') as f:
                    k = zlib.crc32(f.read(), k)
        for p in (os.path.join(sa, 'exefs', 'main'), os.path.join(self.S, 'mint', 'Step.bin')):
            k = zlib.crc32(('%s %d' % (p, os.path.getsize(p))).encode(), k)
        with open(os.path.join(self.code, 'recipes.c'), 'rb') as f:
            k = zlib.crc32(f.read(), k)
        with open(os.path.join(self.code, 'mint_vm.c'), 'rb') as f:
            k = zlib.crc32(f.read(), k)
        self.key = '%08x' % zlib.crc32(self.D.encode() + b'1', k)

    def path(self, *p):
        return os.path.join(self.work, *p)

    def tool(self, name, *args, boss='whispy'):
        env = dict(os.environ, SA_ROMFS=self.S, DX_ROMFS=self.D, SA_GEN=self.gen, SA_BOSS=boss, PYTHONIOENCODING='utf-8:backslashreplace')
        r = subprocess.run([sys.executable, os.path.join(self.tools, name)] + [str(a) for a in args], capture_output=True, text=True, encoding='utf-8', errors='replace', env=env, cwd=self.work)
        if r.returncode:
            raise Failed('%s (%s) did not work.\n%s' % (name, boss, (r.stdout + r.stderr)[-3000:]))
        return r.stdout

    def once(self, name, make, folder):
        """make(folder), unless the folder is there and was made by these converters"""
        mark = self.path('made_%s.txt' % name)
        try:
            with open(mark) as f:
                if f.read() == self.key and os.path.isdir(folder):
                    return folder
        except OSError:
            pass
        if os.path.isfile(mark):
            os.remove(mark)
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(folder)
        make(folder)
        with open(mark, 'w') as f:
            f.write(self.key)
        return folder

    def repo(self):
        """the project's folder, with the translator (tools/lifter) and its header (runtime)"""
        return sys.modules[type(self.c).__module__].REPO

    # ---------------------------------------------------------------- lists every fight needs
    def lists(self, g):
        self.tool('sa_names.py', self.sa, g)
        self.tool('heroauto.py', self.S, g, os.path.join(g, 'hero_auto.h'))
        self.tool('sa_curves.py', g)
        self.tool('blur_table.py', self.S, os.path.join(g, 'blur_table.h'))
        self.tool('lift_dyna.py', self.repo(), self.sa, os.path.join(g, 'dyna'), os.path.join(g, 'sa_dyna_gen.h'))
        os.remove(os.path.join(g, 'dyna', 'main.elf'))
        os.remove(os.path.join(g, 'dyna', 'dyna_raw.c'))
        self.tool('sa_music.py', os.path.join(g, 'music.txt'))
        shutil.copyfile(self.c.dll('allies_recipes.dll', [(os.path.join(self.code, 'recipes.c'), [])]), os.path.join(g, 'recipes.dll'))
        self.tool('sa_recipes.py', os.path.join(g, 'recipes.dll'), os.path.join(g, 'recipes.txt'))
        self.tool('sa_fx.py', os.path.join(g, 'recipes.txt'), self.S, self.D, '-', g)
        self.tool('anim_fx.py', os.path.join(g, 'anim_fx.txt'), os.path.join(g, 'fx_anim.h'))
        self.tool('port_light.py', os.path.join(g, 'light.bin'))
        self.tool('makeui.py', os.path.join(g, 'ui.arc'))
        self.tool('sa_anims.py', os.path.join(g, 'anims.txt'), *(ANIMS + ['%s:%s' % x for x in ANIMS_MAT]))
        self.tool('stage_lines.py', os.path.join(g, 'anims.txt'), self.S)
        self.tool('boss_ui.py', self.S, self.D, os.path.join(g, 'boss_ui.arc'), self.B.PLATE)
        self.tool('vib.py', self.S, os.path.join(g, 'vib.bin'))

    # ---------------------------------------------------------------- what is laid over the game
    def finish_room(self, b, o):
        land = o + r'\cinemoparam\Step\Decoration\Log\LandProp.cndbin'
        self.tool('port_shadowmap.py', land, land + '.new', boss=b)
        os.replace(land + '.new', land)
        self.tool('port_name.py', self.D, o, boss=b)
        self.tool('port_name_letters.py', self.D, o, boss=b)

    def room_first(self, b, o):
        """Whispy Woods and Yggy Woods: stage, both trees, the friends, the players' things"""
        S, D, C = self.S, self.D, o + r'\gfx\Step\Chara'

        def surface(name):
            self.tool('port_surface.py', os.path.join(self.tools, name), S, D, o, boss=b)
        for n in ('port_models.py', 'port_weapons_extras.py', 'port_star_glow.py'):
            surface(n)
        self.tool('port_items.py', S, D, o, boss=b)
        self.tool('port_joe.py', S, D, o, boss=b)
        for n in ('port_hero.py', 'port_fxmodels.py', 'port_stage.py') + (('port_como.py', 'port_stick.py', 'port_gordo.py') if b == 'yggy' else ()) + ('port_folk.py',):
            surface(n)
        self.tool('port_brain.py', D, o, boss=b)
        self.tool('halftone_models.py', S, D, o, boss=b)
        self.tool('port_room_sa.py', S, D, o, boss=b)
        self.tool('port_polyfx.py', S, D, o, boss=b)
        shadows = ['WhispyWoods', 'StarWaddledee', 'StarParasol'] + (['StarComo', 'StarComoThread', 'StarStick', 'StarStickGear', 'StarGordo', 'StarBurningleo', 'StarWaterEnemy'] if b == 'yggy' else ['StarBurningleo', 'StarBladeknight', 'StarChilly', 'StarSword'])
        for m in [os.path.join(C, n) for n in shadows] + [o + r'\gfx\Step\Weapon\Whispy\Breath']:
            self.tool('port_casts.py', m + r'\Model.bfres.cmp', boss=b)
        for n in ('Waddledee', 'Knucklejoe') + (('Burningleo', 'Chilly') if b == 'whispy' else ('Burningleo', 'WaterEnemy')):
            self.tool('port_faces.py', S, C + r'\Star%s\Motion.bfres.cmp' % n, n, 'EyeC', boss=b)
        self.finish_room(b, o)
        self.tool('port_grading.py', S, D, o, boss=b)
        grade, t = o + r'\cinemoparam\Step\Rendering\ColorGrading.cndbin', self.path('grade_' + b)
        self.tool('port_gradetype.py', grade, grade + '.new', boss=b)
        os.replace(grade + '.new', grade)
        shutil.rmtree(t, ignore_errors=True)
        self.tool('port_gradeslot.py', D, o, t, boss=b)
        shutil.copytree(t, o, dirs_exist_ok=True)
        shutil.rmtree(t)
        self.tool('port_water.py', S, D, o, boss=b)
        self.tool('sa_fx.py', os.path.join(self.gen, 'recipes.txt'), S, D, o, '-', b, boss=b)

    def grades(self, o):
        """The colours of the picture. The game reads these files once, when it starts, from whichever module comes first: so all of them carry the same ones"""
        for p in GRADES[:2]:
            os.makedirs(os.path.dirname(o + p), exist_ok=True)
            shutil.copyfile(self.path('romfs_whispy') + p, o + p)
        names = list(dict.fromkeys(n for x in self.B.BOSS.values() for n in x.get('grades', ())))
        try:
            self.tool('grade_shader.py', self.S, self.D, o, os.path.join(o, 'grades.txt'), *names)
        except Failed:      # then with tables, which are coarser in the dark
            print('  Star Allies: the colour changes of the picture are made with tables')
            if os.path.isfile(o + GRADES[2]):
                os.remove(o + GRADES[2])
            self.tool('boss_grades.py', self.S, self.D, o, os.path.join(o, 'grades.txt'), *names)

    def room_boss(self, b, top):
        """A boss with an entry in bosses.py: only his own things; the rest is Whispy's set"""
        S, D, o = self.S, self.D, top + r'\romfs'
        os.makedirs(o)
        self.tool('boss_models.py', b, S, D, o, boss=b)
        self.tool('boss_bones.py', b, S, os.path.join(top, 'bones.bin'), boss=b)
        self.tool('boss_first.py', b, S, os.path.join(top, 'first.bin'), boss=b)
        self.tool('boss_fx.py', b, S, D, os.path.join(self.gen, 'recipes.txt'), os.path.join(self.gen, 'fx_table.h'), o, os.path.join(top, 'fx_table_%s.h' % b), os.path.join(top, 'fx_anim_%s.h' % b), boss=b)
        self.tool('port_casts.py', 'all', o, boss=b)
        self.tool('port_room_sa.py', S, D, o, boss=b)
        self.tool('port_surface.py', os.path.join(self.tools, 'port_stage.py'), S, D, o, boss=b)
        self.tool('port_meshlights.py', S, o, boss=b)
        self.finish_room(b, o)
        if b.startswith('void'):
            self.tool('ride_moves.py', S, D, o, boss=b)      # the players' moves on the ship
            self.tool('wipe_model.py', S, D, o, os.path.join(top, 'wipe.bin'), boss=b)      # the star that closes the picture when the ship is lost
            self.tool('env_light.py', S, D, o, boss=b)      # the pictures of the surroundings of the battle in space
        x, f = self.B.BOSS[b], os.path.join(top, 'anims.txt')
        self.tool('mkanims.py', f, *x['gfx'], boss=b)
        if x.get('matgfx'):
            self.tool('mataanims.py', f, *x['matgfx'], boss=b)
        if x.get('lyt'):
            self.tool('boss_lyt.py', f, S, *x['lyt'], boss=b)
        self.tool('stage_lines.py', f, S, boss=b)
        if x.get('lyt'):
            self.tool('boss_ui.py', S, D, os.path.join(top, 'boss_ui.arc'), *x['lyt'], self.B.PLATE, boss=b)
        if b in getattr(self.B, 'LIGHT2', {}):
            self.tool('boss_light2.py', *[S + '\\gfx\\Step\\Decoration\\' + p.replace('/', '\\') + '.bfres.cmp' for p in self.B.LIGHT2[b]], os.path.join(top, 'light.bin'), boss=b)
        if b in self.B.LIGHT:
            p, a = self.B.LIGHT[b]
            self.tool('boss_light.py', S + '\\gfx\\Step\\Decoration\\' + p.replace('/', '\\') + '.bfres.cmp', a, os.path.join(top, 'light.bin'), boss=b)
        if b in self.B.CAMS:
            self.tool('boss_cam.py', S + '\\gfx', os.path.join(top, 'cams.txt'), *self.B.CAMS[b], boss=b)

    # ---------------------------------------------------------------- sounds
    def sounds(self, pool, bosses):
        """Star Allies' sounds are sequences and samples: each is played once by our own player into a plain wave (tools/render_se.py)"""
        d, ids = self.path('snd'), sorted({i for b in bosses for i in self.B.sounds(b)})
        k = zlib.crc32(b'1')
        for n in ('render_se.py', 'sar.py'):
            with open(os.path.join(self.tools, n), 'rb') as f:
                k = zlib.crc32(f.read(), k)
        mark = os.path.join(d, 'made.txt')
        if os.path.isdir(d) and not (os.path.isfile(mark) and open(mark).read() == str(k)):
            shutil.rmtree(d)
        os.makedirs(d, exist_ok=True)
        with open(mark, 'w') as f:
            f.write(str(k))
        need = [i for i in ids if not os.path.isfile(os.path.join(d, '%d.raw' % i))]

        def part(p):
            t = self.path('snd_part%d' % p)
            shutil.rmtree(t, ignore_errors=True)
            self.tool('render_se.py', t, 0, 1, *need[p::24])
            for n in os.listdir(t):
                os.replace(os.path.join(t, n), os.path.join(d, n))
            shutil.rmtree(t)
        return [pool.submit(part, p) for p in range(min(24, len(need)))]

    # ---------------------------------------------------------------- the fights
    def fight(self, b):
        """The code of the fights in a folder of its own together with the tables made here"""
        t = self.path('src_' + b)
        shutil.rmtree(t, ignore_errors=True)
        os.makedirs(t)
        for n in os.listdir(self.code):
            if n.endswith(('.c', '.h')) and n not in MADE and not re.match(r'fx_(table|anim)_', n):
                shutil.copyfile(os.path.join(self.code, n), os.path.join(t, n))
        for n in MADE:
            shutil.copyfile(os.path.join(self.gen, n), os.path.join(t, n))
        own = [] if b == 'whispy' else ['-DYGGY'] if b == 'yggy' else ['-DSA_BOSS="boss_%s.h"' % b]
        if b not in ('whispy', 'yggy'):
            for n in ('fx_table_%s.h' % b, 'fx_anim_%s.h' % b):
                shutil.copyfile(self.path('boss_' + b, n), os.path.join(t, n))
        return self.c.dll('allies_%s.dll' % b, [(os.path.join(t, 'star_whispy.c'), ['-DSHIP'] + own), (os.path.join(t, 'dyna.c'), ['-I', t, '-I', os.path.join(self.repo(), 'runtime')])])

    def copy(self, *p):
        """A file of the dump, copied here once: the mod folders share this copy and never the player's own file"""
        a, b = os.path.join(self.S, *p), self.path('copies', *p)
        if not (os.path.isfile(b) and os.path.getsize(a) == os.path.getsize(b)):
            os.makedirs(os.path.dirname(b), exist_ok=True)
            shutil.copyfile(a, b)
        return b

    def check(self, b, o):
        """Everything the scripts and tables of the fight name has to be on the lists and in the finished folder; otherwise the setup stops and names it"""
        if b in ('whispy', 'yggy'):
            print(self.tool('check_files.py', b, o, self.S, self.D, os.path.join(self.gen, 'recipes.txt'), self.code, os.path.join(self.gen, 'fx_table_yggy.h' if b == 'yggy' else 'fx_table.h'), boss=b).rstrip())
            return
        top = self.path('boss_' + b)
        print(self.tool('check_files.py', b, o, self.S, os.path.join(self.gen, 'recipes.txt'), os.path.join(self.code, 'boss_%s.h' % b), os.path.join(top, 'fx_table_%s.h' % b),
                        os.path.join(top, 'fx_anim_%s.h' % b), '-', boss=b).rstrip())

    def folder(self, b, dll):
        """A finished mod folder; files that several bosses share are there once on the disk (hard links), where the disk can do that"""
        o = self.path('mods', self.B.FOLDER[b])
        shutil.rmtree(o, ignore_errors=True)
        data = os.path.join(o, 'data')
        first, top = b in ('whispy', 'yggy'), self.path('boss_' + b)
        if first:
            tree(self.path('romfs_' + b), os.path.join(o, 'romfs.off'))
        else:
            tree(self.path('romfs_whispy'), os.path.join(o, 'romfs.off'))
            shutil.rmtree(os.path.join(o, 'romfs.off', 'gfx', 'Step', 'Chara', 'WhispyWoods'))
            tree(os.path.join(top, 'romfs'), os.path.join(o, 'romfs.off'))
        for n in SCRIPTS:
            link(self.copy('mint', n + '.bin'), os.path.join(data, n + '.bin'))
        for n in ('names.txt', 'music.txt', 'ui.arc', 'vib.bin'):
            link(os.path.join(self.gen, n), os.path.join(data, n))
        link(os.path.join(self.gen if first else top, 'anims.txt'), os.path.join(data, 'anims.txt'))
        for n in () if first else ('bones.bin', 'first.bin'):
            link(os.path.join(top, n), os.path.join(data, n))
        light = os.path.join(self.gen if first else top, 'light.bin')
        if os.path.isfile(light):
            link(light, os.path.join(data, 'light.bin'))
        ui = os.path.join(top, 'boss_ui.arc')      # the layouts of the fight; the plate with the name alone is the same for all
        link(ui if not first and os.path.isfile(ui) else os.path.join(self.gen, 'boss_ui.arc'), os.path.join(data, 'boss_ui.arc'))
        for p in GRADES:
            if os.path.isfile(o + r'\romfs.off' + p):
                os.remove(o + r'\romfs.off' + p)
            if os.path.isfile(self.path('grades') + p):
                link(self.path('grades') + p, o + r'\romfs.off' + p)
        if self.B.BOSS.get(b, {}).get('grades'):
            link(os.path.join(self.path('grades'), 'grades.txt'), os.path.join(data, 'grades.txt'))
        if not first and os.path.isfile(os.path.join(top, 'space.bin')):
            link(os.path.join(top, 'space.bin'), os.path.join(data, 'space.bin'))
        self.tool('boss_box.py', self.S, 'Etc/Arena/Boss04' if b == 'yggy' else self.B.BOSS[b]['room'], os.path.join(data, 'box.bin'), *(('16', '1') if b == 'yggy' else ()), boss=b)      # how far the camera may see
        if not first and os.path.isfile(os.path.join(top, 'wipe.bin')):
            link(os.path.join(top, 'wipe.bin'), os.path.join(data, 'wipe.bin'))
        cams = os.path.join(top, 'cams.txt')
        if not first and os.path.isfile(cams):
            link(cams, os.path.join(data, 'cams.txt'))
        missing = []
        for i in self.B.sounds(b):
            p = self.path('snd', '%d.raw' % i)
            if os.path.isfile(p):
                link(p, os.path.join(data, 'snd', '%d.raw' % i))
            else:
                missing.append(i)
        with open(os.path.join(self.gen, 'music.txt')) as f:
            song = {int(x[0]): x[2] for x in (l.rstrip('\n').split(' ', 2) for l in f)}
        for i in self.B.MUSIC[b.replace('ex', '')]:
            link(self.copy('snd', song[i]), os.path.join(data, song[i]))
        shutil.copyfile(dll, os.path.join(o, 'star_whispy.off'))
        return o, missing


def link(a, b):
    os.makedirs(os.path.dirname(b), exist_ok=True)
    if os.path.lexists(b):
        os.remove(b)
    try:
        os.link(a, b)
    except OSError:
        shutil.copyfile(a, b)


def tree(a, b):
    for d, _, fs in os.walk(a):
        for n in fs:
            link(os.path.join(d, n), os.path.join(b, os.path.relpath(d, a), n))


def build(c, sa, work, src, bosses=BOSSES, say=print):
    """{boss: finished mod folder}. c: the Compiler of setup_star_gauntlet.py; sa: from dump(); src: from source()"""
    m = Maker(c, sa, work, src)
    sys.path.insert(0, m.tools)
    import bosses as table
    m.B = table
    say('  Star Allies: names, lists and tables ...', flush=True)
    m.once('lists', m.lists, m.gen)
    say('  Star Allies: models, stages, effects and sounds (the first time some minutes) ...', flush=True)
    with concurrent.futures.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as pool:
        todo = []
        for b in dict.fromkeys(('whispy',) + tuple(bosses)):
            if b in ('whispy', 'yggy'):
                todo.append(pool.submit(m.once, 'romfs_' + b, lambda o, b=b: m.room_first(b, o), m.path('romfs_' + b)))
            else:
                todo.append(pool.submit(m.once, 'boss_' + b, lambda o, b=b: m.room_boss(b, o), m.path('boss_' + b)))
        for t in todo + m.sounds(pool, bosses):
            t.result()
    m.once('grades', m.grades, m.path('grades'))
    made = {}
    for b in bosses:
        made[b], missing = m.folder(b, m.fight(b))
        m.check(b, made[b])
        if missing:
            say('  %s: no sound for the numbers %s' % (b, missing))
        # whatever the scripts of this fight can make has to have its picture in the finished folder: else the setup stops here with the names
        for line in m.tool('check_made.py', b, made[b], m.S, m.code, boss=b).splitlines()[1:]:
            say(line)
    return made


def install(mods, made):
    for b, folder in made.items():
        d = os.path.join(mods, os.path.basename(folder))
        for n in ('romfs', 'romfs.off', 'data'):                    # romfs: how the hub calls it while the boss is chosen
            shutil.rmtree(os.path.join(d, n), ignore_errors=True)
        tree(folder, d)


def main():
    args, opt = sys.argv[1:], {}
    while args and args[0].startswith('--') and len(args) > 1:
        opt[args[0][2:]] = args[1]
        del args[:2]
    if args or not opt.get('star-allies') or not opt.get('out') or set(opt) - {'star-allies', 'out', 'bosses', 'source', 'work', 'setup'}:
        sys.exit(__doc__)
    sys.path[:0] = [opt.get('setup') or HERE]
    import setup_star_gauntlet as sg
    src = source(HERE)
    if opt.get('source'):
        src = [next(p for p in (os.path.join(opt['source'], n) for n in ns) if os.path.isdir(p)) for ns in (('src', 'fight'), ('tools',))]
    b = sg.build_location.get()
    if not os.path.isfile(os.path.join(b, 'state.json')):
        b = r'C:\Games\KirbyRedream\build'
    work = opt.get('work') or os.path.join(b, 'cache', 'star_gauntlet')
    os.makedirs(work, exist_ok=True)
    sa = dump([opt['star-allies']], sg.REPO, opt.get('work'))
    if not sa:
        sys.exit('%s has no "romfs" with the files of Kirby Star Allies and "exefs" with its program.' % opt['star-allies'])
    want = tuple(opt['bosses'].split(',')) if opt.get('bosses') else BOSSES
    try:
        made = build(sg.Compiler(b, work), sa, work, src, want)
    except Failed as e:
        sys.exit('\nThe bosses of Star Allies were not set up: %s' % e)
    install(opt['out'], made)
    print('Ready: %s' % ', '.join(os.path.basename(p) for p in made.values()))
    return 0


if __name__ == '__main__':
    sys.exit(main())
