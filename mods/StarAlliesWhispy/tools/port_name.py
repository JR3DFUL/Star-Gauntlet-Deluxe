"""The boss's name with his game behind it: python port_name.py <Deluxe romfs> <output romfs>"""
import glob
import os
import sys

import msbt, places

DX, OUT = sys.argv[1:3]
OLD, ADD = 'Whispy Woods'.encode('utf-16-le'), ' \u2605 Star Allies'.encode('utf-16-le')
NAME = {'ponkon': 'Pon & Con', 'dedede': 'King Dedede', 'yggy': 'Yggy Woods', 'kracko': 'Kracko', 'bknight': 'Morpho Knight', 'fire': 'Flamberge', 'ice': 'Francisca', 'iceex': 'Francisca', 'fireex': 'Flamberge', 'thunderex': 'Zan Partizanne', 'thunder': 'Zan Partizanne', 'hiness': 'Hyness', 'mknight': 'Meta Knight'}.get(os.environ.get('SA_BOSS'), 'Whispy Woods').encode('utf-16-le')
if os.environ.get('SA_BOSS', '').startswith('void'): NAME = b''
KEYS = {'Step.msbt': ('CharaWhispy',), 'Omen.msbt': ('Whispywoods',)}
n = 0
for p in glob.glob(DX + r'\msg\Ark\**\*.msbt', recursive=True):
    keys = KEYS.get(os.path.basename(p))
    if not keys:
        continue
    b = open(p, 'rb').read()
    t = msbt.read(b)
    new = {k: t[k].replace(OLD, NAME + ADD) for k in keys if k in t and OLD in t[k]} if NAME else {}
    if not NAME:      # two names, one for each half of the fight (Info.BossNameKind 21 and 22, the list 4d0840 of the program), out of his own game's texts; Deluxe's bar finds them under its numbers 2 and 3
        lang = os.path.relpath(p, DX + r'\msg\Ark').split(os.sep)[0]
        q = next(q for q in (places.SA + r'\msg\Eclair\%s\Name\BossName.msbt' % l for l in (lang, 'US_English')) if os.path.isfile(q))
        own = msbt.read(open(q, 'rb').read())
        new = {k: (own[l].decode('utf-16-le').rstrip('\0')).encode('utf-16-le') + ADD + b'\0\0' for k, l in (('CharaWhispy', 'BossNameLastBoss'), ('CharaExWhispy', 'BossNameLastBossEx'), ('Whispywoods', 'BossNameLastBoss')) if k in t}
    if new:
        d = msbt.replace(b, new)
        assert all(msbt.read(d)[k] == new.get(k, v) for k, v in t.items())
        q = OUT + p[len(DX):]
        os.makedirs(os.path.dirname(q), exist_ok=True)
        open(q, 'wb').write(d)
        n += 1
print('text files with the new name:', n)
