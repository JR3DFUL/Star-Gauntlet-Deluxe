"""Star Gauntlet: the test hub in Magolor's ship, test starter.

    start_hub.py                                             the whole run: the ship's exit door leads to Deluxe's own True Arena, with the bosses of the other games in it, in random order
    --extra                                                  the run with the harder Extra Game versions of Dream Land's bosses too
    --only <id>,<id>,...                                     a run of just these bosses
    --list                                                   all bosses with game, kind and fight type (bosses.json)
    start_hub.py --boss <id>                                 only this boss behind the ship's exit door, for example
                          whispy, yggy: from Star Allies             deluxe: Deluxe's own Whispy Woods (all others: --list)
                          dreamland (Whispy Woods), poppy, lololo, lalala, kabula, krackojr, kracko, dedede: from the Game Boy;
                          with -extra behind it (kracko-extra) as in its harder Extra Game
    --friend dee | joe                                       player two is a Star Allies character in the Star Allies fights
    --story                                                  Star Allies' story fight instead of the arena one
    --look sprite | extruded | voxel                         how the pixels of Dream Land are shown (default: voxel)

Character select: the mask clerk in the middle of the ship. The mask Kirby (Green) makes player one the original Kirby of Dream Land (in the
fights of Dream Land and Deluxe); a Waddle Dee mask makes player two Parasol Waddle Dee, a Bonkers mask Knuckle Joe (in the Star Allies fights).
Uses the boss mods next to this folder and a copy of the save (build\\userdata_doortest). The real save is not touched.
While no test runs, everything has names the game ignores, so the desktop shortcut plays the normal game.
"""
import glob
import json
import os
import re
import shutil
import struct
import sys

MOD = os.path.dirname(os.path.abspath(__file__))
MODS = os.path.dirname(MOD)
sys.path.insert(0, os.path.join(MODS, 'StarGauntletDoorTest'))
import start_door_test as door                               # noqa: E402

NAMES = os.path.join(MODS, 'Star Gauntlet Names')              # a folder of its own: it has to come first in the alphabet, the first one wins
STAR_ALLIES = {'whispy': 'StarAlliesWhispy', 'yggy': 'StarAlliesYggy', 'sa-kracko': 'StarAlliesKracko', 'sa-zan': 'StarAlliesZan', 'sa-morpho': 'StarAlliesMorpho', 'sa-flamberge': 'StarAlliesFlamberge', 'sa-francisca': 'StarAlliesFrancisca',
               'sa-zan-ex': 'StarAlliesZanEx', 'sa-flamberge-ex': 'StarAlliesFlambergeEx', 'sa-francisca-ex': 'StarAlliesFranciscaEx', 'sa-hyness': 'StarAlliesHyness',
               'sa-meta-knight': 'StarAlliesMetaKnight', 'sa-dedede': 'StarAlliesDedede', 'sa-pon-con': 'StarAlliesPonCon', 'sa-void': 'StarAlliesVoid', 'sa-void-ex': 'StarAlliesVoidEx'}      # each boss is a mod of his own
FOLDERS = [os.path.join(MODS, m, 'romfs') for m in list(STAR_ALLIES.values()) + ['DreamLand', 'DreamLand2', 'Star Gauntlet Names']]
ADV, ADV2 = os.path.join(MODS, 'Adventure', 'adv_fight.off'), os.path.join(MOD, 'adv_fight2.off')
FIGHT, FIGHT2 = os.path.join(MODS, 'DreamLand', 'dl1_fight.off'), os.path.join(MOD, 'dl1_fight2.off')
LOOKS, FRIENDS, HUB = ('sprite', 'extruded', 'voxel'), ('dee', 'joe'), ('deluxe', 'whispy', 'yggy', 'dreamland', 'dreamland2', 'adventure', 'sa-kracko', 'sa-zan', 'sa-morpho', 'sa-flamberge', 'sa-francisca', 'sa-zan-ex', 'sa-flamberge-ex', 'sa-francisca-ex', 'sa-hyness', 'sa-meta-knight', 'sa-dedede', 'sa-pon-con', 'sa-void', 'sa-void-ex', 'dreamland3', 'kirby64')      # HUB: BOSS[] in hub.c
with open(os.path.join(MOD, 'bosses.json'), encoding='utf-8') as f_:
    LISTS = json.load(f_)
GAMES, BOSSES = LISTS['games'], {b['id']: b for b in LISTS['bosses']}

MASKS = {'KirbyGreen': 'Kirby \u2605 Dream Land', 'KirbyBlue': 'Kirby \u2605 Adventure', 'KirbyYellow': 'Kirby \u2605 Dream Land 2', 'Kirby': 'Kirby \u2605 Dream Land 3', 'Gooey': 'Gooey \u2605 Dream Land 3', 'Waddledee': 'Parasol Waddle Dee \u2605 Star Allies', 'CastWaddleDee': 'Parasol Waddle Dee \u2605 Star Allies',
         'Bonkers': 'Knuckle Joe \u2605 Star Allies'}         # the masks that make somebody else of a player: see choose() in hub.c


def folders(on):
    ok = True
    for f in FOLDERS:
        a, b = (f + '.off', f) if on else (f, f + '.off')
        if os.path.isdir(a) and not os.path.exists(b):
            os.rename(a, b)
        ok = ok and (os.path.isdir(b) or not os.path.exists(a))      # a boss mod that is not there at all is no mistake: see there()
    return ok


def there(hub):
    """Is the mod for these bosses set up on this PC?"""
    need = {k: [v + '/star_whispy.off'] for k, v in STAR_ALLIES.items()}
    need.update({'dreamland': ['DreamLand/dl1_fight.off', 'DreamLand/dl1.gb'], 'dreamland2': ['DreamLand2/dl2_fight.off', 'DreamLand2/dl2.gb'], 'adventure': ['Adventure/adv_fight.off', 'Adventure/adv.nes']})
    need['dreamland3'] = ['DreamLand3/dl3_fight.off', 'DreamLand3/dl3.sfc', 'DreamLand3/dl3_start.bin']
    need['kirby64'] = ['Kirby64/k64_fight.off', 'Kirby64/k64.z64', 'Kirby64/k64_colours.bin']
    return all(os.path.isfile(os.path.join(MODS, n)) for n in need.get(hub, []))


def named(b, new):
    """A text file of the game (.msbt) with other texts: b the file, new {label: text}"""
    out, at, labels = [], 32, {}
    for _ in range(struct.unpack_from('<H', b, 14)[0]):
        n, = struct.unpack_from('<I', b, at + 4)
        out.append([b[at:at + 4], b[at + 8:at + 16], b[at + 16:at + 16 + n]])
        at += 16 + (n + 15 & ~15)
    d = next(x[2] for x in out if x[0] == b'LBL1')
    for i in range(struct.unpack_from('<I', d)[0]):
        count, o = struct.unpack_from('<2I', d, 4 + 8 * i)
        for _ in range(count):
            n = d[o]
            labels[d[o + 1:o + 1 + n].decode()], = struct.unpack_from('<I', d, o + 1 + n)
            o += 5 + n
    body = b''
    for x in out:
        if x[0] == b'TXT2':
            n, = struct.unpack_from('<I', x[2])
            p = list(struct.unpack_from('<%dI' % n, x[2], 4)) + [len(x[2])]
            t = [x[2][p[i]:p[i + 1]] for i in range(n)]
            for k, v in new.items():
                if k in labels:
                    t[labels[k]] = (v + '\0').encode('utf-16-le')
            o, p = 4 + 4 * n, []
            for v in t:
                p.append(o)
                o += len(v)
            x[2] = struct.pack('<%dI' % (n + 1), n, *p) + b''.join(t)
        body += x[0] + struct.pack('<I', len(x[2])) + x[1] + x[2] + b'\xab' * (-len(x[2]) % 16)
    h = bytearray(b[:32])
    struct.pack_into('<I', h, 18, 32 + len(body))
    return bytes(h) + body


LETTERS = [chr(c) for c in range(0x20, 0x7f)] + ['\u2605']
WRITTEN_IN = ('VDL-LogoG', 'GLB-VDL-LogoG', 'FOT-RodinWanpaku', 'GLB-FOT-RodinWanpaku', 'FOT-RodinNTLG', 'GLB-FOT-RodinNTLG', 'FOT-Kurokane', 'GLB-FOT-Kurokane')


def letters(b, more=LETTERS, fonts=WRITTEN_IN):
    """The game draws only the characters that msg/Ark/<language>/Filter.bin lists for a font, and it lists those of its own texts: no brackets
    and not every digit in the font of the names. b the file, with every character of our names in the fonts they are written in"""
    count, = struct.unpack_from('<I', b, 20)
    items = []
    for i in range(count):
        o, = struct.unpack_from('<I', b, 24 + 4 * i)
        n, k = struct.unpack_from('<2I', b, o)
        size, = struct.unpack_from('<I', b, n)
        name, own = b[n + 4:n + 4 + size], list(struct.unpack_from('<%dH' % k, b, o + 8))
        if own and name.decode().startswith(fonts):
            own = sorted(own + [ord(c) for c in more if ord(c) not in own])       # the game's lists hold some characters twice: they stay as they are
        items.append((o, name, own))
    order = sorted(range(count), key=lambda i: items[i][0])
    at, place = 24 + 4 * count + 31 & ~31, {}
    for i in order:                                   # the lists, each on a multiple of 32
        place[i] = at
        end = at + 8 + 2 * len(items[i][2])
        at = end + 31 & ~31
    at, texts, where = end + 3 & ~3, b'', {}
    for i in sorted(range(count), key=lambda i: struct.unpack_from('<I', b, items[i][0])[0]):      # then the fonts' names
        name = items[i][1]
        where[i] = at + len(texts)
        text = struct.pack('<I', len(name)) + name + b'\0'
        texts += text + bytes(-len(text) % 4)
        last = at + len(texts)
    out = bytearray(at) + texts
    out[:24] = b[:24]
    for i, (_, name, own) in enumerate(items):
        struct.pack_into('<I', out, 24 + 4 * i, place[i])
        struct.pack_into('<2I%dH' % len(own), out, place[i], where[i], len(own), *own)
    size, foot = struct.unpack_from('<I', b, 8)[0], struct.unpack_from('<I', b, 16)[0]
    struct.pack_into('<I', out, 8, last - (foot - size))
    struct.pack_into('<I', out, 16, last)
    return bytes(out) + b[foot:]


def names(game):
    """The names in the character select, made on this PC from the game's own text files"""
    from_game = {'KirbyGreen': 'DreamLand/dl1_world.off', 'KirbyYellow': 'DreamLand2/dl2_world.off', 'KirbyBlue': 'Adventure/adv_world.off', 'Kirby': 'DreamLand3/dl3_world.off', 'Gooey': 'DreamLand3/dl3_gooey.off'}
    here = {k: v for k, v in MASKS.items() if os.path.isfile(os.path.join(MODS, from_game.get(k, 'StarAlliesWhispy/star_whispy.off')))}      # without his game it is the usual mask
    new = {'Omen.msbt': here}
    shutil.rmtree(os.path.join(NAMES, 'romfs.off'), ignore_errors=True)
    for p in glob.glob(os.path.join(game, 'msg', 'Ark', '**', '*.msbt'), recursive=True):
        if os.path.basename(p) in new:
            q = os.path.join(NAMES, 'romfs.off', os.path.relpath(p, game))
            os.makedirs(os.path.dirname(q), exist_ok=True)
            with open(p, 'rb') as f, open(q, 'wb') as g:
                g.write(named(f.read(), new[os.path.basename(p)]))
    for p in glob.glob(os.path.join(game, 'msg', 'Ark', '*', 'Filter.bin')):
        q = os.path.join(NAMES, 'romfs.off', os.path.relpath(p, game))
        os.makedirs(os.path.dirname(q), exist_ok=True)
        with open(p, 'rb') as f, open(q, 'wb') as g:
            g.write(letters(f.read()))


def option(name, allowed, default):
    if name not in sys.argv:
        return default
    k = sys.argv.index(name)
    value = sys.argv[k + 1] if k + 1 < len(sys.argv) else ''
    del sys.argv[k:k + 2]
    if value not in allowed:
        sys.exit('%s can be: %s' % (name, ', '.join(allowed)))
    return value


def ids(name, allowed):
    """--only a,b,c : these bosses"""
    if name not in sys.argv:
        return []
    k = sys.argv.index(name)
    value = [i for i in (sys.argv[k + 1] if k + 1 < len(sys.argv) else '').split(',') if i]
    del sys.argv[k:k + 2]
    if not value or [i for i in value if i not in allowed]:
        sys.exit('%s needs names from --list with commas between them; not known: %s' % (name, ', '.join(i for i in value if i not in allowed)))
    return value


class Watch(door.Watch):
    def line(self, text):
        super().line(text.replace('hub:', 'door_test:', 1) if text.startswith('hub:') else text)


def romfs():
    with open(os.path.join(door.BUILD, 'state.json'), encoding='utf-8') as f:
        place = re.search(r'"romfs"\s*:\s*"([^"]+)"', f.read())
    place = place.group(1).replace('\\\\', '\\') if place else ''
    return place if os.path.isdir(place) else os.path.join(door.BUILD, 'dump', 'romfs')


def pictures():
    """The own pictures of the "up next" display (next_pictures.py)"""
    here = os.path.dirname(os.path.abspath(__file__))
    if not os.path.isfile(os.path.join(here, 'romfs', 'lyt', 'Step', 'Parts.arc.cmp')) or not os.path.isfile(os.path.join(here, 'next_pictures.txt')):
        return ''
    with open(os.path.join(here, 'next_pictures.txt')) as f:
        return f.read().strip()


def menu(run, usual):
    """What the menu on Magolor's screen has to know: the games and their bosses, one line each, in the order of the run"""
    games = [g for g in GAMES if any(b['game'] == g['game'] for b in run)]
    at, lines = {}, []
    for b in run:
        g = next(i for i, x in enumerate(games) if x['game'] == b['game'])
        place = at[g] = at.get(g, -1) + 1
        v = b['kind_no'] > 12 if b.get('room') else {'normal': 0, 'other': 2, 'extended': 3}.get(b['variant'], 1)      # Deluxe: its Arena's list has 13 fights, then comes the True Arena's
        lines.append('%s,%d,%d,%d,%d' % (b['id'], g, v, place, b['id'] in usual))
    return dict(HUB_MENU='\n'.join(lines), HUB_GAMES='\n'.join('%d %s' % (g['year'], g['short']) for g in games))


def main():
    if '--list' in sys.argv:
        for b in BOSSES.values():
            print('  %-16s %-24s %-36s %-8s %-12s %-7s %s' % (b['id'], b['name'], b['game'], b['kind'], b['fight'], b['variant'], '' if b['playable'] else 'not built yet'))
        return 0
    story = '--story' in sys.argv
    sys.argv[1:] = [a for a in sys.argv[1:] if a != '--story']
    look, friend = option('--look', LOOKS, 'voxel'), option('--friend', FRIENDS, None)
    playable = {i: b for i, b in BOSSES.items() if b['playable'] and there(b['hub'])}
    missing = sorted({b['game'] for b in BOSSES.values() if b['playable']} - {b['game'] for b in playable.values()})    # games without a single fight here
    if missing:
        print('Not set up on this PC, so not in the run: %s' % ', '.join(missing))
    only = ids('--only', playable)
    one, extra = option('--boss', list(playable), None), '--extra' in sys.argv
    sys.argv[1:] = [a for a in sys.argv[1:] if a != '--extra']
    run = [playable[one]] if one else [playable[i] for i in only] if only else [b for b in playable.values() if b['in_run'] or (extra and b['dl1_extra'])]
    usual = {b['id'] for b in run}
    if not one and not only:
        run = list(playable.values())                        # all of them, for the menu on Magolor's screen; the usual ones are chosen
    lines = ['%d %d %d %s' % (HUB.index(b['hub']), b.get('room') or b['dl1'] or b.get('dl2') or b.get('adv') or b.get('dl3') or b.get('k64') or 0, b['kind_no'] + 100 * b.get('after', 0) if b.get('room') else b['dl1_extra'], ('%s \u2605 %s' % (b['name'], b['short']))[:47]) for b in run]
    os.environ.update(HUB_MODS=MODS, HUB_RUN='\n'.join(lines), DL1_BOSS=str(run[0]['dl1'] or 0) if one else '0', DL1_EXTRA=str(run[0]['dl1_extra']) if one else '0', HUB_ROMFS=romfs(), HUB_PICS=pictures(), SA_STORY='1' if story else '0', SA_FRIEND=friend or '0', DL1_KIRBY='0', DL1_WORLD='0',
                      DL1_LOOK=str(LOOKS.index(look)), DL1_ROM=os.path.join(MODS, 'DreamLand', 'dl1.gb'),
                      DL2_BOSS=str(run[0].get('dl2') or 0) if one else '0', DL2_KIRBY='0', DL2_LOOK=str(LOOKS.index(look)), DL2_ROM=os.path.join(MODS, 'DreamLand2', 'dl2.gb'),
                      ADV_BOSS='0', ADV_EXTRA='0', ADV_KIRBY='0', ADV_LOOK=str(LOOKS.index(look)), ADV_ROM=os.path.join(MODS, 'Adventure', 'adv.nes'))
    os.environ.update(DL3_BOSS='0', DL3_KIRBY='0', DL3_LOOK=str(LOOKS.index(look)), DL3_ROM=os.path.join(MODS, 'DreamLand3', 'dl3.sfc'), DL3_START=os.path.join(MODS, 'DreamLand3', 'dl3_start.bin'))
    os.environ.update(K64_FIGHT='0', K64_WAIT='1', K64_ROM=os.path.join(MODS, 'Kirby64', 'k64.z64'), K64_COLOURS=os.path.join(MODS, 'Kirby64', 'k64_colours.bin'))
    os.environ.update(menu(run, usual))
    if os.path.isfile(os.path.join(MODS, 'DreamLand2', 'dl2_fight.off')):
        shutil.copyfile(os.path.join(MODS, 'DreamLand2', 'dl2_fight.off'), os.path.join(MOD, 'dl2_fight2.off'))
    if os.path.isfile(os.path.join(MODS, 'DreamLand3', 'dl3_fight.off')):
        shutil.copyfile(os.path.join(MODS, 'DreamLand3', 'dl3_fight.off'), os.path.join(MOD, 'dl3_fight2.off'))
    if os.path.isfile(ADV):
        shutil.copyfile(ADV, ADV2)
    if os.path.isfile(FIGHT):
        shutil.copyfile(FIGHT, FIGHT2)                       # the same code twice: once for each Kirby
    door.ON, door.OFF = os.path.join(MOD, 'hub.dll'), os.path.join(MOD, 'hub.off')
    door.MOD, door.Watch = MOD, Watch
    folders(False)
    names(os.environ['HUB_ROMFS'])
    if not folders(True):
        folders(False)
        print('The folders of the boss mods in %s could not be switched on. Is the game still open?' % MODS)
        return 1
    try:
        return door.main()
    finally:
        folders(False)


if __name__ == '__main__':
    sys.exit(main())
