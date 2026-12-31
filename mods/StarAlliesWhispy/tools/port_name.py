"""The boss's name with his game behind it: python port_name.py <Deluxe romfs> <output romfs>"""
import glob
import os
import sys

import msbt

DX, OUT = sys.argv[1:3]
OLD, ADD = 'Whispy Woods'.encode('utf-16-le'), ' \u2605 Star Allies'.encode('utf-16-le')
NAME = {'ponkon': 'Pon & Con', 'dedede': 'King Dedede', 'yggy': 'Yggy Woods', 'kracko': 'Kracko', 'bknight': 'Morpho Knight', 'fire': 'Flamberge', 'ice': 'Francisca', 'iceex': 'Francisca', 'fireex': 'Flamberge', 'thunderex': 'Zan Partizanne', 'thunder': 'Zan Partizanne', 'hiness': 'Hyness', 'mknight': 'Meta Knight'}.get(os.environ.get('SA_BOSS'), 'Whispy Woods').encode('utf-16-le')
KEYS = {'Step.msbt': ('CharaWhispy',), 'Omen.msbt': ('Whispywoods',)}
n = 0
for p in glob.glob(DX + r'\msg\Ark\**\*.msbt', recursive=True):
    keys = KEYS.get(os.path.basename(p))
    if not keys:
        continue
    b = open(p, 'rb').read()
    t = msbt.read(b)
    new = {k: t[k].replace(OLD, NAME + ADD) for k in keys if k in t and OLD in t[k]}
    if new:
        d = msbt.replace(b, new)
        assert all(msbt.read(d)[k] == new.get(k, v) for k, v in t.items())
        q = OUT + p[len(DX):]
        os.makedirs(os.path.dirname(q), exist_ok=True)
        open(q, 'wb').write(d)
        n += 1
print('text files with the new name:', n)
