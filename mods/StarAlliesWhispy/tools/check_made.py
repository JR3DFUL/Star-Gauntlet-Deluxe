"""check_made.py <boss> <mod folder> <Star Allies romfs> <fight sources> [report] : has everything that a fight's scripts can bring into being a picture in the mod?
The script machine makes whatever a script asks for, also an enemy out of a table; without a picture it still walks, shoots and hurts. So: from the boss's own scripts every order for an object is
read (category and kind), then the scripts of those objects too, and each one's model has to be where the code looks for it. If one is not, it is named and the setup stops ('report': it only tells)."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H]
import mint_text as T, fres, multi
from bosses import BOSS
C = 'Scn.Step.Chara.'
FLAG = {'whispy': (), 'yggy': ('YGGY',)}
# things asked for in the scripts and never made in the fight that is played, or not to be seen in the original either
NEVER = {
 'whispy': {**{k: "only Yggy's forms of the fight (variations 3 and 4) drop it" for k in ('StickEnemy.StickEnemy', 'Como.Como', 'Como.Thread', 'Gordo.Gordo', 'WaterEnemy.WaterEnemy', 'WaterEnemy.Bullet', 'Whispywoods.Blado')}, 'EnemyCommon.Parasol': 'only the Waddle Dees of variations 6 to 8 come with it, he drops variation 12'},
 'mknight': {'MetaKnight.Sword': 'the sword he throws to the player: StateAppear makes it only outside the arena'},
 'kracko': {'EnemyCommon.Parasol': 'only the Waddle Doos of other variations come with it, he sends variation 4'},
 'yggy': {**{k: "only Whispy's forms of the fight (variations 1 and 2) drop it" for k in ('Bladeknight.Bladeknight', 'Chilly.Chilly')}, 'EnemyCommon.Parasol': 'only the Waddle Dees of variations 6 to 8 come with it, he drops variation 12'}}
# known gaps of the present version: told at every build, but they do not stop it
NOT_YET = {'yggy': ('Burningleo.Burningleo', 'WaterEnemy.WaterEnemy')}

def enum(cls):
    """names of an enumeration's values, from the script file"""
    o = T.O.get(cls) or next((x for x in T.O.values() if cls.startswith(x.name + '.')), None); out = {}
    if o:
        for c in o.list(o.cl):
            if o.str(o.u(c)) == cls: out.update({o.u(z + 4): o.str(o.u(z)) for z in o.list(o.u(c + 16))})
    return out

def text(name):
    """all functions of one object of the game (its class and what lies in it)"""
    return [(c, f, T.dec(c, f, w, o)) for o in T.O.values() if o.name == C + name or o.name.startswith(C + name + '.') for c, f, w in T.mint.funcs(o)]

def split(s):
    """the arguments of a call, s begins after its bracket"""
    out, n, a = [], 0, ''
    for ch in s:
        if ch in '([': n += 1
        if ch in ')]':
            if not n: break
            n -= 1
        if ch == ',' and not n: out.append(a.strip()); a = ''
        else: a += ch
    return out + [a.strip()]

def orders(me, F, unread):
    """{(category, kind)} asked for in the functions F of the object me"""
    own = me.split('.')[0]; out = set(); cat = {v: k for k, v in enum(C + 'Category').items()}
    num = lambda s: int(s) if re.fullmatch(r'\d+', s) else cat.get(own) if re.fullmatch(r'[\w.]+\.category\(\)', s) else None
    def put(c, k, line, where):
        if c is None and k is None: return
        if c is not None and k is None and c == cat.get(own): out.update((c, n) for n in enum(C + own + '.Kind')); return
        if c is None or k is None: unread.append((where, line.strip())); return
        out.add((c, k))
    # a function that is given the category and the kind and keeps them for later (Kracko's StateSummonEnemy)
    hand = {}
    for c, f, L in F:
        g = {m[1]: int(m[2]) for l in L for m in re.finditer(r'\.m\w*(Category|Kind) = int(\d+)$', l)}
        if len(g) == 2: hand[c.split('.')[-1] + '.' + f.split('(')[0].split(' ')[-1]] = (g['Category'], g['Kind'])
    for c, f, L in F:
        last = {}
        for l in L:
            for m in re.finditer(r'WeaponUtil\.Create(\w*)\(|(?<![\w.])Desc\.Create\(', l):
                if m[1] in ('DropStar', 'StarShot', 'AirBall', 'Enemy'): continue
                a = split(l[m.end():]); a = a[1:] if m[1] is not None else a
                if len(a) > 1: put(num(a[0]), num(a[1]), l, c)
            for w, (i, j) in hand.items():
                m = re.search(r'(?<!\w)' + re.escape(w) + r'\(', l)
                if m: a = split(l[m.end():]); put(num(a[i]) if i < len(a) else None, num(a[j]) if j < len(a) else None, l, c)
            m = re.search(r'(\w+)\.(category|kind) = (.+)$', l)
            if m:
                last.setdefault(m[1], {})[m[2]] = num(m[3])
                if m[2] == 'kind' and 'category' in last[m[1]]: put(last[m[1]]['category'], last[m[1]]['kind'], l, c); last[m[1]] = {}
            m = re.search(r'EnemyReqBuff.*', c) and re.search(r'this\.add\((\d+), (\d+), (\d+), \w+\)', l)
            if m: out.add((int(m[1]), int(m[2])))
    return out

def reach(b):
    """{object: who asks for it}, from the boss himself on"""
    cats, unread = enum(C + 'Category'), []; start = [b['target']] + ([b['cat'] + '.' + b['kind']] if b['cat'] + '.' + b['kind'] != b['target'] else [])
    found, todo = {s: '' for s in start}, list(start)
    while todo:
        me = todo.pop()
        for c, k in sorted(orders(me, text(me), unread)):
            cn = cats.get(c); kn = enum(C + '%s.Kind' % cn).get(k) if cn else None
            if not kn: unread.append((me, 'no name for %d %d' % (c, k))); continue
            n = '%s.%s' % (cn, kn)
            if n not in found: found[n] = me; todo.append(n)
    return found, unread

def seen_by(path, on):
    """a source file as the compiler sees it for these switches"""
    t, keep = [], [True]
    for l in open(path, encoding='utf8'):
        m = re.match(r'\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)', l)
        if not m:
            if all(keep): t.append(l)
        elif m[1] in ('ifdef', 'ifndef'): keep.append((m[2].split()[0] in on) == (m[1] == 'ifdef'))
        elif m[1] == 'if': keep.append(bool(re.fullmatch(r'(!defined\(\w+\)( && )?)+', m[2].split('/*')[0].strip())) and not any(x in on for x in re.findall(r'defined\((\w+)\)', m[2])) or not re.search('defined', m[2]))
        elif m[1] in ('elif', 'else'): keep[-1] = not keep[-1]
        else: keep.pop()
    return ''.join(t)

def point(d):
    """a model smaller than a hundredth of a field: a place for effects (Step/Weapon/Common/EffectLocator), which nobody can see in the original either"""
    f, P = multi.parts(d); r = [fres.struct.unpack_from('<f', m.d, m.f.q(m.sh + 0x70 * i + 0x48))[0] for m in P.values() for i in range(len(m.shapes))]; return bool(r) and max(r) < .01

def main(boss, mod, S, code, report=''):
    b = BOSS['whispy' if boss == 'yggy' else boss]; found, unread = reach(b); bad, told, late, good = [], [], [], 0; there = lambda p: os.path.isfile(os.path.join(mod, 'romfs.off', 'gfx', *p.split('/')) + '.bfres.cmp')
    src = seen_by(os.path.join(code, 'star_whispy.c'), FLAG.get(boss, ('SA_BOSS',))); known = set(re.findall(r'"(\w+)"', re.search(r'known\[\] = \{(.*?)\}', src)[1]))
    f = os.path.join(mod, 'romfs.off', 'gfx', 'Step', 'Weapon', 'Whispy', 'Breath', 'Model.bfres.cmp'); inside = set(multi.parts(fres.load(f))[1]) if os.path.isfile(f) else set()
    small = lambda p: p.rsplit('/', 1)[-1] in known and p.rsplit('/', 1)[-1] in inside      # the one file of his weapons and small things
    if boss in FLAG:
        folk = re.findall(r'\{"([\w.]+)", "(Step/[\w/]+/Model)"', src[src.index('FOLK[] ='):].split('};')[0])
        folk += re.findall(r'"Scn\.Step\.\w+\.(\w+)", "[^"]*", "(Step/[\w/]+)"', open(os.path.join(code, 'cast.h'), encoding='utf8').read()) + [('Waddledee', 'Step/Chara/StarWaddledee/Model'), ('Gordo', 'Step/Chara/StarGordo/Model')]
        def has(n, p):
            for t, f in folk:
                if t in C + n: return there(f)
            return n == b['target'] or small(p)
    else:
        h = os.path.join(code, 'boss_%s.h' % boss); base = os.path.join(code, 'boss_%s.h' % boss.replace('ex', '')); listed = set(re.findall(r'"((?:Step|Common|DemoExt)/[\w/]+)"', open(h, encoding='utf8').read() + (open(base, encoding='utf8').read() if os.path.isfile(base) else '')))
        has = lambda n, p: p in listed and there('StarAllies/' + p) or small(p)
    for n, who in sorted(found.items()):
        why = NEVER.get(boss, {}).get(n)
        if n == 'AbilityArtist.FoodPainterCanvas': why = "a player's painting (Artist), when he strikes it"
        if why: told.append('not made: %s: %s' % (n, why)); continue
        P = sorted({p for c, f, L in text(n) if '.ModelDesc' in c for l in L for p in re.findall(r"setModelPath\('([^']+)'", l)} | {p for c, f, L in text(n) for l in L for p in re.findall(r"gearModelCtrl\([^)]*\)\.init\w*\('([^']+)'", l)})
        for p in P:
            q = os.path.join(S, 'gfx', *p.split('/')) + '.bfres.cmp'
            if not os.path.isfile(q): continue
            d = fres.load(q)
            if not any(m['shapes'] for m in fres.info(d)['models']) or point(d): continue      # nothing to see in the original either
            held = '/' in p and any("init('%s')" % p in l or "init('%s'" % p in l for c, f, L in text(n) for l in L)
            if boss in FLAG and held: ok = any(t == 'Chara.GearModel' and there(f) for t, f in folk)
            else: ok = has(n, p)
            if not ok and p.endswith('Ex') and has(n, p[:-2]): told.append('the other form: %s (%s)' % (n, p)); continue
            if not ok and boss.endswith('ex') and has(n, p + 'Ex'): told.append('the other form: %s (%s)' % (n, p)); continue
            if ok: good += 1
            elif not report and n in NOT_YET.get(boss, ()): late.append('%s has no picture yet: %s' % (boss, n))
            else: bad.append('made without a picture: %s (%s), asked for by %s' % (n, p, who or 'the boss'))
    print('%s: %d kinds of objects, %d models with a picture, %d orders not to be read; missing: %d' % (boss, len(found), good, len(unread), len(bad)))
    for x in bad + sorted(set(late)): print('  ' + x)
    if report:
        for x in told: print('  (%s)' % x)
        for w, l in sorted(set(unread)): print('  (not read: %s: %s)' % (w.replace(C, ''), l[:150]))
        print('  (%s)' % ', '.join(sorted(found)))
    elif bad: sys.exit('something in this fight would be there and could not be seen')
if __name__ == '__main__': main(*sys.argv[1:6])
