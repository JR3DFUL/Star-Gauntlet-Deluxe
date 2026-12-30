"""Star Gauntlet: the test hub in Magolor's ship, test starter.

    start_hub.py --list                                      all bosses with game, kind and fight type (bosses.json)
    start_hub.py --boss <id>                                 the boss behind the ship's exit door (default: whispy), for example
                          whispy, yggy: from Star Allies             deluxe: Deluxe's own Whispy Woods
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
FOLDERS = [os.path.join(MODS, m, 'romfs') for m in ('StarAlliesWhispy', 'StarAlliesYggy', 'DreamLand', 'Star Gauntlet Names')]
FIGHT, FIGHT2 = os.path.join(MODS, 'DreamLand', 'dl1_fight.off'), os.path.join(MOD, 'dl1_fight2.off')
LOOKS, FRIENDS, HUB = ('sprite', 'extruded', 'voxel'), ('dee', 'joe'), ('deluxe', 'whispy', 'yggy', 'dreamland')      # HUB: BOSS[] in hub.c
with open(os.path.join(MOD, 'bosses.json'), encoding='utf-8') as f_:
    BOSSES = {b['id']: b for b in json.load(f_)['bosses']}

MASKS = {'KirbyGreen': 'Kirby \u2605 Dream Land', 'Waddledee': 'Parasol Waddle Dee \u2605 Star Allies', 'CastWaddleDee': 'Parasol Waddle Dee \u2605 Star Allies',
         'Bonkers': 'Knuckle Joe \u2605 Star Allies'}         # the masks that make somebody else of a player: see choose() in hub.c


def folders(on):
    ok = True
    for f in FOLDERS:
        a, b = (f + '.off', f) if on else (f, f + '.off')
        if os.path.isdir(a) and not os.path.exists(b):
            os.rename(a, b)
        ok = ok and os.path.isdir(b)
    return ok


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


def names(game, boss):
    """The names in the character select and of the boss, made on this PC from the game's own text files"""
    title = '%s \u2605 %s' % (boss['name'], boss['short']) if boss['hub'] != 'deluxe' else None
    new = {'Omen.msbt': MASKS, 'Step.msbt': {'CharaWhispy': title} if title else {}}
    shutil.rmtree(os.path.join(NAMES, 'romfs.off'), ignore_errors=True)
    for p in glob.glob(os.path.join(game, 'msg', 'Ark', '**', '*.msbt'), recursive=True):
        if os.path.basename(p) in new:
            q = os.path.join(NAMES, 'romfs.off', os.path.relpath(p, game))
            os.makedirs(os.path.dirname(q), exist_ok=True)
            with open(p, 'rb') as f, open(q, 'wb') as g:
                g.write(named(f.read(), new[os.path.basename(p)]))


def option(name, allowed, default):
    if name not in sys.argv:
        return default
    k = sys.argv.index(name)
    value = sys.argv[k + 1] if k + 1 < len(sys.argv) else ''
    del sys.argv[k:k + 2]
    if value not in allowed:
        sys.exit('%s can be: %s' % (name, ', '.join(allowed)))
    return value


class Watch(door.Watch):
    def line(self, text):
        super().line(text.replace('hub:', 'door_test:', 1) if text.startswith('hub:') else text)


def romfs():
    with open(os.path.join(door.BUILD, 'state.json'), encoding='utf-8') as f:
        place = re.search(r'"romfs"\s*:\s*"([^"]+)"', f.read())
    place = place.group(1).replace('\\\\', '\\') if place else ''
    return place if os.path.isdir(place) else os.path.join(door.BUILD, 'dump', 'romfs')


def main():
    if '--list' in sys.argv:
        for b in BOSSES.values():
            print('  %-16s %-24s %-36s %-8s %-12s %-7s %s' % (b['id'], b['name'], b['game'], b['kind'], b['fight'], b['variant'], '' if b['playable'] else 'not built yet'))
        return 0
    story = '--story' in sys.argv
    sys.argv[1:] = [a for a in sys.argv[1:] if a != '--story']
    look, friend = option('--look', LOOKS, 'voxel'), option('--friend', FRIENDS, None)
    boss = BOSSES[option('--boss', [i for i, b in BOSSES.items() if b['playable']], 'whispy')]
    os.environ.update(HUB_MODS=MODS, HUB_BOSS=str(HUB.index(boss['hub'])), DL1_BOSS=str(boss['dl1'] or 0), DL1_EXTRA=str(boss['dl1_extra']), HUB_ROMFS=romfs(), SA_STORY='1' if story else '0', SA_FRIEND=friend or '0', DL1_KIRBY='0', DL1_WORLD='0',
                      DL1_LOOK=str(LOOKS.index(look)), DL1_ROM=os.path.join(MODS, 'DreamLand', 'dl1.gb'))
    if os.path.isfile(FIGHT):
        shutil.copyfile(FIGHT, FIGHT2)                       # the same code twice: once for each Kirby
    door.ON, door.OFF = os.path.join(MOD, 'hub.dll'), os.path.join(MOD, 'hub.off')
    door.MOD, door.Watch = MOD, Watch
    folders(False)
    names(os.environ['HUB_ROMFS'], boss)
    if not folders(True):
        folders(False)
        print('One of the boss mods is missing in %s' % MODS)
        return 1
    try:
        return door.main()
    finally:
        folders(False)


if __name__ == '__main__':
    sys.exit(main())
