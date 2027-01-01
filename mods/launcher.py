#!/usr/bin/env python3
"""What the launcher's window ("Star Gauntlet Deluxe.bat", launcher/window.cs) asks for and starts. It answers in lines of JSON.

    launcher.py state [--search]                 which games are there, added and set up; --search also looks through this PC for the game and the keys
    launcher.py add [--to ID] PATH [PATH ...]    the player's own files: a game goes into the folder "games" as a copy, the big Switch games and the keys
                                                 are only remembered; then the same answer as state
    launcher.py install [--folder DIR] [--desktop] [--start-menu] [--jobs N] [--plan]      everything that is missing; --plan only says what it would do
    launcher.py look                             is there a newer version on GitHub?
    launcher.py update                           get it
    launcher.py stamp                            remember that the mods were made from the sources as they are now

Nothing here decrypts a game: that is done by scripts/install.py and mods/setup_star_gauntlet.py. Key values are never read into an answer.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(REPO, 'scripts')]
import build_location                                       # noqa: E402
import find_inputs                                          # noqa: E402
import setup_star_gauntlet as setup                         # noqa: E402

GAMES, USUAL = os.path.join(REPO, 'games'), '' if os.environ.get('STAR_GAUNTLET_ALONE') else r'C:\Games\KirbyRedream\build'   # (set for a test: as on a PC without it)
CHOSEN = os.path.join(GAMES, 'chosen.json')                 # where the files are that are not copied
ALLIES_ID = 0x01007E3006DDA000
dl2, adv, dl3, k64, sa = setup.dl2, setup.adv, setup.dl3, setup.k64, setup.sa

# id, name, what a file of it is called, the version it has to be, what has to be there once it is set up, the characters it brings
OTHERS = (
    ('dream-land', "Kirby's Dream Land", ('.gb',), 'USA, Europe', ('DreamLand/dl1_fight.off', 'DreamLand/dl1.gb'), 'Kirby (1992)'),
    ('adventure', "Kirby's Adventure", ('.nes',), 'USA, Rev 1', ('Adventure/adv_fight.off', 'Adventure/adv.nes'), 'Kirby (1993)'),
    ('dream-land-2', "Kirby's Dream Land 2", ('.gb', '.gbc'), 'USA, Europe', ('DreamLand2/dl2_fight.off', 'DreamLand2/dl2.gb'), 'Kirby (1995)'),
    ('dream-land-3', "Kirby's Dream Land 3", dl3.ENDS, 'USA', ('DreamLand3/dl3_fight.off', 'DreamLand3/dl3.sfc'), 'Kirby (1997), Gooey'),
    ('kirby-64', 'Kirby 64', k64.ENDS, 'USA', ('Kirby64/k64_fight.off', 'Kirby64/k64.z64'), ''),
    ('star-allies', 'Kirby Star Allies', ('.nsp', '.xci'), '1.0.0, without an update', ('StarAlliesWhispy/star_whispy.off',), ''),
)
SHORT = {'dream-land': 'Dream Land', 'adventure': 'Adventure', 'dream-land-2': 'Dream Land 2', 'dream-land-3': 'Dream Land 3', 'kirby-64': 'Kirby 64', 'star-allies': 'Star Allies'}


def say(**what):
    print(json.dumps(what), flush=True)


# ---------------------------------------------------------------------------------------------------------- where things are
def build_folder():
    """The folder of an installed Kirby: Redream, or the one it will go to"""
    own = build_location.get(REPO)
    return USUAL if not installed(own) and installed(USUAL) else own


def installed(build):
    return os.path.isfile(os.path.join(build, 'state.json')) and os.path.isfile(os.path.join(build, 'work', 'kirby_redream.exe'))


def chosen():
    try:
        with open(CHOSEN, encoding='utf-8') as f:
            c = json.load(f)
    except (OSError, ValueError):
        return {}
    return {k: v for k, v in c.items() if isinstance(v, str) and os.path.exists(v)} if isinstance(c, dict) else {}


def choose(**what):
    c = dict(chosen(), **what)
    os.makedirs(GAMES, exist_ok=True)
    with open(CHOSEN + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(c, f, indent=1)
    os.replace(CHOSEN + '.tmp', CHOSEN)


# ---------------------------------------------------------------------------------------------------------- what a file is
def cartridge(b, name):
    """The id of the older game that these bytes are, or None"""
    name = name.lower()
    if len(b) == setup.DL_SIZE and name.endswith('.gb') and zlib.crc32(b) == setup.DL_CRC:
        return 'dream-land'
    if len(b) == dl2.SIZE and name.endswith(('.gb', '.gbc')) and zlib.crc32(b) == dl2.CRC:
        return 'dream-land-2'
    if len(b) == adv.SIZE and name.endswith('.nes') and zlib.crc32(b[16:]) == adv.CRC:
        return 'adventure'
    if name.endswith(dl3.ENDS) and len(b) in (dl3.SIZE, dl3.SIZE + 512) and zlib.crc32(b[-dl3.SIZE:]) == dl3.CRC:
        return 'dream-land-3'
    if name.endswith(k64.ENDS) and len(b) == k64.SIZE and zlib.crc32(k64.ordered(b)) == k64.CRC:
        return 'kirby-64'
    return None


SIZES = {setup.DL_SIZE, dl2.SIZE, adv.SIZE, dl3.SIZE, dl3.SIZE + 512, k64.SIZE}
OLD_ENDS = tuple({e for g in OTHERS[:5] for e in g[2]})


def old_games(path):
    """The ids of the older games in a file or a .zip"""
    out = set()
    try:
        if path.lower().endswith('.zip'):
            with zipfile.ZipFile(path) as z:
                for i in z.infolist():
                    if i.file_size in SIZES and i.filename.lower().endswith(OLD_ENDS):
                        out.add(cartridge(z.read(i), i.filename))
        elif path.lower().endswith(OLD_ENDS) and os.path.getsize(path) in SIZES:
            with open(path, 'rb') as f:
                out.add(cartridge(f.read(), path))
    except (OSError, zipfile.BadZipFile, zlib.error, RuntimeError, NotImplementedError, EOFError):      # (a .zip with a password is a RuntimeError)
        pass
    return out - {None}


def is_allies(path):
    """Is it the game file of Kirby Star Allies itself, not an update? By its number: in its name, or in the header of a .nsp"""
    low = os.path.basename(path).lower()
    if not low.endswith(('.nsp', '.xci')) or '01007e3006dda800' in low:
        return False
    return '01007e3006dda000' in low or ALLIES_ID in find_inputs._ids_from_package(path) or bool(re.search(r'star.?allies', low) and not re.search(r'update|\[v[1-9]', low))


def allies_folder(path):
    with open(os.devnull, 'w') as quiet:
        before, sys.stdout = sys.stdout, quiet
        try:
            return sa._dump([path])
        finally:
            sys.stdout = before


# ---------------------------------------------------------------------------------------------------------- the state
def sources():
    """One number for everything the mods are made from"""
    h = hashlib.sha256()
    for root, dirs, files in os.walk(HERE):
        dirs[:] = sorted(d for d in dirs if d not in ('__pycache__', 'romfs', 'romfs.off'))
        for n in sorted(files):
            if n.endswith(('.c', '.h', '.def', '.py', '.json')) and n not in ('launcher.py', 'check_no_game_files.py'):
                p = os.path.join(root, n)
                if ignored(n):
                    continue
                with open(p, 'rb') as f:
                    h.update(os.path.relpath(p, HERE).replace(os.sep, '/').encode() + b'\0' + f.read().replace(b'\r\n', b'\n') + b'\0')
    return h.hexdigest()


def ignored(name):                                          # made while setting up (the same names as in .gitignore)
    return name.endswith('_curve.h') or name in ('fx_anim.h', 'fx_table.h', 'fx_table_yggy.h', 'fx_rows_ability.h', 'hero_auto.h')


def stamp_file(build):
    return os.path.join(build, 'mods', 'StarGauntletHub', 'made_from.txt')


def fights():
    """How many fights each game brings (bosses.json; those whose mod is not there yet do not count)"""
    with open(os.path.join(HERE, 'StarGauntletHub', 'bosses.json'), encoding='utf-8') as f:
        bosses = json.load(f)['bosses']
    n = {}
    for b in bosses:
        if b['playable'] and b['id'] != 'sa-void-ex':
            n[b['short']] = n.get(b['short'], 0) + 1
    return n


def state(search=False, wrong=''):
    build, c, n = build_folder(), chosen(), fights()
    mods, there = os.path.join(build, 'mods'), installed(build)
    hub = os.path.isfile(os.path.join(mods, 'StarGauntletHub', 'hub.off')) or os.path.isfile(os.path.join(mods, 'StarGauntletHub', 'hub.dll'))
    added = {}
    if os.path.isdir(GAMES):
        for root, dirs, files in os.walk(GAMES):
            if os.path.relpath(root, GAMES).count(os.sep) >= 1:
                dirs[:] = []
            dirs[:] = [d for d in dirs if d.lower() not in ('romfs', 'exefs')]
            for name in sorted(files):
                p = os.path.join(root, name)
                for i in old_games(p):
                    added.setdefault(i, p)
                if is_allies(p):
                    added.setdefault('star-allies', p)
                it = find_inputs.classify_game_file(p)
                if it and it['kind'] == 'base' and it['supported'] and not is_allies(p):
                    c.setdefault('deluxe', p)
                if name.lower() == 'prod.keys':
                    c.setdefault('keys', p)
        for name in ('StarAllies', 'Kirby Star Allies'):
            d = os.path.join(GAMES, name)
            if os.path.isdir(d) and allies_folder(d):
                added.setdefault('star-allies', d)
    if 'star-allies' in c:
        added['star-allies'] = c['star-allies']
    if 'keys' not in c:                                     # quick: only the usual places
        keys = [k for k in find_inputs.find_keys(find_inputs.keys_dirs(find_inputs.emulator_dirs())) if k['file'] == 'prod.keys' and k.get('complete')]
        if keys:
            c['keys'] = keys[0]['path']
    if search and not there and not ('deluxe' in c and 'keys' in c):
        best = find_inputs.scan([GAMES] if os.path.isdir(GAMES) else [])['best']
        for mine, theirs in (('deluxe', 'base'), ('deluxe', 'dump'), ('keys', 'prod_keys')):
            if best.get(theirs):
                c.setdefault(mine, best[theirs])
    games = [dict(id='deluxe', name='Return to Dream Land Deluxe', needed=True, files=['.nsp', '.nsz', '.xci'], version='1.0.0, without an update',
                  fights=n['Deluxe'], brings='', path=c.get('deluxe', ''), state='ready' if there and hub else 'added' if there or 'deluxe' in c else 'missing')]
    for i, name, ends, version, made, brings in OTHERS:
        ready = all(os.path.isfile(os.path.join(mods, p)) for p in made)
        games.append(dict(id=i, name=name, needed=False, files=list(ends) + ([] if i == 'star-allies' else ['.zip']), version=version, fights=n[SHORT[i]], brings=brings,
                          path=added.get(i, ''), state='ready' if ready else 'added' if i in added else 'missing'))
    need_keys = not there or any(g['id'] == 'star-allies' and g['state'] == 'added' and os.path.isfile(g['path']) for g in games)
    try:
        with open(stamp_file(build), encoding='utf-8') as f:
            old = f.read().strip() != sources()
    except OSError:
        old = hub
    return dict(games=games, keys=c.get('keys', ''), needKeys=need_keys, installed=there, ready=there and hub, old=old, folder=build, wrong=wrong,
                version=version_text(), git=os.path.exists(os.path.join(REPO, '.git')))


def version_text():
    try:
        with open(os.path.join(REPO, 'launcher', 'commit.txt'), encoding='utf-8') as f:
            t = f.read().strip()
    except OSError:
        t = ''
    return t if re.fullmatch(r'[0-9a-f]{40}', t) else ''


# ---------------------------------------------------------------------------------------------------------- adding files
def copy_in(path):
    """A copy in the folder "games"; the player's file stays as it is"""
    if os.path.normcase(os.path.realpath(path)).startswith(os.path.normcase(os.path.realpath(GAMES)) + os.sep):
        return
    os.makedirs(GAMES, exist_ok=True)
    stem, end = os.path.splitext(os.path.basename(path))
    to, k = os.path.join(GAMES, stem + end), 2
    while os.path.exists(to) and os.path.getsize(to) != os.path.getsize(path):
        to, k = os.path.join(GAMES, '%s (%d)%s' % (stem, k, end)), k + 1
    shutil.copyfile(path, to + '.part')
    os.replace(to + '.part', to)


def add_one(path, to):
    """Adds a file or folder; what is wrong with it, or ''"""
    name, low = os.path.basename(path.rstrip('\\/')), path.lower()
    known = {g[0]: g for g in OTHERS}
    if os.path.isdir(path):
        d = find_inputs.dump_at(path)
        if allies_folder(path):
            choose(**{'star-allies': path})
        elif d and d['complete']:
            choose(deluxe=path)
        else:
            return '%s is not a folder of one of these games.' % name
        return ''
    if not os.path.isfile(path):
        return '%s was not found.' % name
    if low.endswith('.keys'):
        k = find_inputs.describe_keys(path)
        if k['file'] != 'prod.keys' or not k.get('complete'):
            return 'These are not complete keys of a console. The file is called prod.keys.'
        choose(keys=path)
        return ''
    if low.endswith(find_inputs.GAME_EXT):
        unnamed = low.endswith('.xci') and not find_inputs._TID.search(name) and not re.search(r'return|dream.?land|deluxe', name.lower())      # (an .xci does not say what it is)
        if is_allies(path) or (to == 'star-allies' and unnamed):
            choose(**{'star-allies': path})
            return ''
        it = find_inputs.classify_game_file(path)
        if it and it['kind'] == 'base' and it['supported'] and to != 'star-allies':
            choose(deluxe=path)
            return ''
        if it and it['kind'] != 'base':
            return 'This is an update or an add-on. The game itself is needed, 1.0.0.'
        want = 'Kirby Star Allies' if to == 'star-allies' else 'Return to Dream Land Deluxe'
        return 'This is not the game file of %s.' % want
    found = old_games(path)
    if found:
        copy_in(path)
        if to in known and to not in found:
            return 'This is %s, so it was added there.' % known[sorted(found)[0]][1]
        return ''
    if to in known:
        return 'This is not the version of %s that is needed: %s.' % (known[to][1], known[to][3])
    return '%s is not one of these games, or another version of it.' % name


def add(paths, to):
    wrong = [w for w in (add_one(os.path.abspath(p), to) for p in paths) if w]
    return state(wrong=wrong[0] if wrong else '')


# ---------------------------------------------------------------------------------------------------------- installing
class Stop(Exception):
    def __init__(self, msg, hint=''):
        Exception.__init__(self, msg)
        self.msg, self.hint = msg, hint


class Bar:
    """One bar over all steps: each has its expected seconds; the time left follows how long the finished ones really took"""
    def __init__(self):
        self.steps, self.real, self.at, self.since, self.part, self.lock = [], {}, None, 0, 0.0, threading.Lock()
        threading.Thread(target=self.tick, daemon=True).start()

    def tick(self):                                         # the bar moves during a long step as well
        while True:
            time.sleep(2)
            if self.at is not None:
                self.tell()

    def plan(self, steps):                                  # [(id, title, expected seconds)]
        self.steps = steps

    def start(self, i):
        with self.lock:
            self.at, self.since, self.part = i, time.time(), 0.0
        self.tell()

    def done(self):
        with self.lock:
            if self.at is not None:
                self.real[self.at], self.at = time.time() - self.since, None

    def tell(self, part=None):
        with self.lock:
            self._tell(part)

    def _tell(self, part):
        self.part = self.part if part is None else max(self.part, part)
        want = {i: max(0.5, s) for i, _, s in self.steps}
        past = sum(want[i] for i in self.real if i in want)
        slow = min(4.0, max(0.25, sum(v for i, v in self.real.items() if i in want) / past)) if past > 60 else 1.0
        now = time.time() - self.since if self.at else 0
        here = want.get(self.at, 0)
        x = now / (here * slow) if here else 0
        share = self.part if self.part > 0 else x if x < 0.8 else 1 - 0.16 / x      # (longer than expected: slower and slower, but never still)
        mine = now / share * (1 - share) if (self.part > 0.02 and now > 10) or share >= 0.8 else here * slow * (1 - share)
        rest = sum(v for i, v in want.items() if i not in self.real and i != self.at) * slow + mine
        title = next((t for i, t, _ in self.steps if i == self.at), '')
        say(part=round((past + here * share) / max(1, sum(want.values())), 4), title=title, left=int(rest))


def lines_of(cmd, log, env=None):
    """Runs cmd; gives its lines one by one, and at last its exit code"""
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, text=True, encoding='utf-8', errors='replace', env=env, cwd=REPO,
                         creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    for line in p.stdout:
        log.write(line)
        log.flush()
        yield line.rstrip()
    yield p.wait()


def install(folder=None, desktop=False, start_menu=False, plan_only=False, jobs=None):
    now = state(search=True)
    paths = {g['id']: g['path'] for g in now['games']}
    build = now['folder'] if now['installed'] or not folder else os.path.abspath(folder)
    if not now['installed'] and not (paths['deluxe'] and now['keys']):
        raise Stop('Return to Dream Land Deluxe and your keys are needed first.')
    bar, steps = Bar(), []
    sys.path.insert(0, os.path.join(REPO, 'scripts'))
    allies_new = paths['star-allies'] and not os.path.isdir(os.path.join(build, 'cache', 'star_gauntlet', 'StarAllies', 'dump'))
    if not now['installed']:
        import install as engine
        jobs = jobs or engine.default_jobs()
        skip = ('update', 'shortcuts')
        steps = [(i, engine.TITLES[i], engine.EST[i] * (12.0 / jobs if i == 'compile' else 1)) for i in
                 [x for x in ('precheck', 'packages', 'inputs', 'dump', 'tools', 'media') + tuple(engine.SETUP_STEPS) + ('unblock',) if x not in skip]]
    steps += [('sg-mods', 'Set up the boss rush', 60), ('sg-allies', 'Set up Kirby Star Allies', (420 if allies_new else 30) if paths['star-allies'] else 1),
              ('sg-fights', 'Build the fights of Star Allies', 300 if paths['star-allies'] else 1), ('sg-rest', 'Make the menus and pictures', 60 + 40 * sum(bool(p) for i, p in paths.items() if i != 'deluxe'))]
    bar.plan(steps)
    if plan_only:
        return say(plan=[dict(id=i, title=t, seconds=int(s)) for i, t, s in steps], folder=build, folderNew=not now['installed'])
    logs = os.path.join(build, 'logs')
    os.makedirs(logs, exist_ok=True)
    with open(os.path.join(logs, 'launcher.log'), 'a', encoding='utf-8') as log:
        say(log=log.name)
        log.write('\n==== %s\n' % time.strftime('%Y-%m-%d %H:%M:%S'))
        if not now['installed']:
            install_engine(bar, build, paths['deluxe'], now['keys'], jobs, log)
        set_up(bar, build, paths['star-allies'], now['keys'], log)
        with open(stamp_file(build), 'w', encoding='utf-8') as f:
            f.write(sources() + '\n')
        if desktop or start_menu:
            for l in shortcuts(build, desktop, start_menu):
                log.write(l + '\n')
    say(part=1.0, title='', left=0)
    say(done=True)


def install_engine(bar, build, game, keys, jobs, log):
    cmd = [sys.executable, '-u', os.path.join(REPO, 'scripts', 'install.py'), '--no-gui', '--progress-json', '--no-self-update', '--no-shortcuts', '--keys', keys, '--build-dir', build, '--jobs', str(jobs)]
    cmd += ['--dump' if os.path.isdir(game) else '--base', game]
    known, error = {i for i, _, _ in bar.steps}, None
    for l in lines_of(cmd, log):
        if isinstance(l, int):
            if l or error or not installed(build):
                raise Stop(*(error or ('The installation stopped (code %d).' % l, 'Choose Install again: it goes on where it stopped.')))
            return
        if not l.startswith('##ssbu '):
            m = re.match(r'\s*([0-9.]+)%', l)                # (unpacking the game says it in this way)
            if m and bar.at == 'dump':
                bar.part = max(bar.part, min(1.0, float(m.group(1)) / 100))
            continue
        try:
            e = json.loads(l[7:])
        except ValueError:
            continue
        if e.get('ev') == 'step' and e.get('id') in known:
            if e.get('state') == 'start':
                bar.start(e['id'])
            else:
                bar.at = bar.at or e['id']
                bar.done()
        elif e.get('ev') == 'progress' and e.get('total') and e.get('id') == bar.at:
            bar.tell(min(1.0, e.get('done', 0) / e['total']))
        elif e.get('ev') == 'error':
            error = (e.get('msg', ''), e.get('hint', ''))


def set_up(bar, build, allies, keys, log):
    env = dict(os.environ, PYTHONIOENCODING='utf-8')
    if keys:
        env.setdefault('SSBU_PROD_KEYS', keys)
    if build != build_location.get(REPO):
        build_location.save(build, REPO)
    cmd = [sys.executable, '-u', os.path.join(HERE, 'setup_star_gauntlet.py')] + (['--star-allies', allies] if allies else [])
    bar.start('sg-mods')
    tail, stopped, made = [], None, 0
    for l in lines_of(cmd, log, env):
        if isinstance(l, int):
            if l:
                raise Stop((' '.join(stopped) if stopped else 'Setting up the boss rush stopped (code %d).' % l)[:400], 'The log says more. Your files are as they were.')
            bar.done()
            return
        tail.append(l)
        if 'was not set up: ' in l:
            stopped = [l.split('was not set up: ', 1)[1]]
        elif stopped is not None and len(stopped) < 3 and l:
            stopped.append(l)
        if bar.at == 'sg-mods' and 'Kirby Star Allies' in l:
            bar.done()
            bar.start('sg-allies')
        elif 'built allies_' in l and 'recipes' not in l:
            made += 1
            if made == 1:
                bar.done()
                bar.start('sg-fights')
            bar.tell(min(0.97, (made - 1) / (len(sa.BOSSES) - 1)))
        elif bar.at in ('sg-mods', 'sg-allies', 'sg-fights') and ('made the pixel models' in l or 'working out the colours' in l or "made the menu for Magolor" in l):
            bar.done()
            bar.start('sg-rest')
        else:
            bar.tell()


def star_icon(to):
    import math
    from PIL import Image, ImageDraw
    b = Image.new('RGBA', (512, 512))
    points = [(256 + k * math.cos(a), 272 + k * math.sin(a)) for i in range(10) for a, k in [(math.pi * (i / 5 - 0.5), 117 if i & 1 else 225)]]
    d = ImageDraw.Draw(b)
    d.polygon(points, (255, 214, 77, 255))
    d.line(points + points[:2], (255, 214, 77, 255), 24, 'curve')
    b.save(to, sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)])


def shortcuts(build, desktop, start_menu):
    import shortcuts as links
    icon = os.path.join(build, 'cache', 'star_gauntlet', 'launcher.ico')
    try:
        star_icon(icon)
    except Exception:                                       # noqa: BLE001  (a shortcut without a picture is fine)
        icon = ''
    it = dict(name='Star Gauntlet Deluxe.lnk', target=os.path.join(REPO, 'build', 'launcher', 'Star Gauntlet Deluxe.exe'), cwd=REPO, desc='Star Gauntlet Deluxe', icon=icon)
    over = [d for d in (os.environ.get('SSBU_SHORTCUT_DIRS') or '').split(os.pathsep) if d]
    items = [dict(it, dir=d) for d in over] or [dict(it, dir=d) for d, on in (('@desktop', desktop), ('@programs', start_menu)) if on]
    r = subprocess.run(['powershell', '-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-Command', links._PS], capture_output=True, text=True, errors='replace',
                       env=dict(os.environ, SSBU_LNK_JSON=json.dumps(items)), timeout=120, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    return [l.strip() for l in (r.stdout + r.stderr).splitlines() if l.strip()]


# ---------------------------------------------------------------------------------------------------------- newer versions
def look():
    import update
    mine = version_text()
    if not mine:                                            # a git checkout, or files put together by hand
        return dict(answered=False, newer=False)
    theirs = update.remote_sha(update.DEFAULT_REPO, update.DEFAULT_BRANCH)
    return dict(answered=bool(theirs), newer=bool(theirs and theirs != mine))


def get_update():
    say(part=0.1, title='Download the new version', left=30)
    last = ''
    for l in lines_of([sys.executable, '-u', os.path.join(REPO, 'scripts', 'update.py')], open(os.devnull, 'w')):
        if isinstance(l, int):
            if l:
                raise Stop('The new version could not be put in place.', last[:300])
            break
        last = l or last
    say(part=1.0, title='', left=0)
    say(done=True)


def main(argv):
    what, rest = (argv[0] if argv else 'state'), argv[1:]

    def option(name):
        if name in rest:
            k = rest.index(name)
            value = rest[k + 1]
            del rest[k:k + 2]
            return value
        return None
    try:
        if what == 'state':
            say(**state('--search' in rest))
        elif what == 'add':
            to = option('--to')
            say(**add(rest, to))
        elif what == 'install':
            folder, jobs = option('--folder'), option('--jobs')
            install(folder, '--desktop' in rest, '--start-menu' in rest, '--plan' in rest, int(jobs) if jobs else None)
        elif what == 'look':
            say(**look())
        elif what == 'update':
            get_update()
        elif what == 'stamp':
            with open(stamp_file(build_folder()), 'w', encoding='utf-8') as f:
                f.write(sources() + '\n')
        else:
            print(__doc__)
            return 2
    except Stop as e:
        say(error=e.msg, hint=e.hint)
        return 1
    except SystemExit:
        raise
    except Exception as e:                                  # noqa: BLE001  (the window shows it instead of nothing)
        say(error='%s: %s' % (type(e).__name__, e), hint='')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
