"""check_files.py <boss> <mod folder> <Star Allies romfs> <recipes.txt> <boss_<b>.h> <fx_table_<b>.h> <fx_anim_<b>.h> <SPACE | -> [report] : does the finished mod have everything the fight asks for?
Every model, animation, effect and sound that the scripts of the fight, its tables and its entry in bosses.py name has to be in the list the code goes by (SA_FILES, fx_tab) and as a file in the mod. What is missing is
named, and the setup stops (with 'report' it only tells). Without this a missing name is only a picture that never comes: the code leaves out what is not on its list."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H]
import fres, multi
from bosses import BOSS, sounds, MUSIC, LIGHT, LIGHT2, CAMS, OPEN

TREES = {'whispy': r'^Scn\.Step\.Chara\.Whispywoods(\.|$)', 'yggy': r'^Scn\.Step\.Chara\.(Whispywoods|Como|StickEnemy|Gordo|WaterEnemy|Burningleo)(\.|$)'}

# the enemies he drops are found by their type (star_whispy.c, FOLK and cast.h)
OTHERS = {'whispy': 'Como|StarStick|StarGordo|StarWaterEnemy', 'yggy': 'StarBladeknight|StarChilly|StarSword'}      # enemies of the other tree in the same source (check_made.py knows why he never drops them)
BYTYPE = {'Common/Hero/Como/Thread': 'StarComoThread', 'Common/Hero/StickEnemy/EnemyStick': 'StarStickGear', 'Step/Enemy/Gordo': 'StarGordo', 'Common/Hero/Como/Model': 'StarComo', 'Common/Hero/StickEnemy/Model': 'StarStick', 'Common/Hero/BurningLeo/Model': 'StarBurningleo', 'Common/Hero/WaterEnemy/Model': 'StarWaterEnemy'}

def header(path, on, seen=None):
    """the text of a header as the compiler sees it for the one question here: with SPACE or without"""
    t, keep = [], [True]
    for l in open(path, encoding='utf8'):
        m = re.match(r'\s*#\s*(ifdef|ifndef|if|else|endif)\b\s*(\w*)', l)
        if not m:
            if all(keep): t.append(l)
        elif m[1] in ('ifdef', 'ifndef'): keep.append(((m[2] in on) == (m[1] == 'ifdef')) if m[2] in ('SPACE', 'FLAT', 'BOSS_FILES') else True)
        elif m[1] == 'if': keep.append(True)
        elif m[1] == 'else': keep[-1] = not keep[-1]
        else: keep.pop()
    return re.sub(r'/\*.*?\*/', '', ''.join(t), flags=re.S)

def point(d):
    """a model smaller than a hundredth of a field all in all: a place for effects (Step/Weapon/Common/EffectLocator, 0.0017), which nobody can see in the original either"""
    f, P = multi.parts(d); r = [fres.struct.unpack_from('<f', m.d, m.f.q(m.sh + 0x70 * i + 0x48))[0] for m in P.values() for i in range(len(m.shapes))]; return bool(r) and max(r) < .01

def trees(boss, mod, S, D, rec, code, table, report=''):
    """The same for Whispy Woods and Yggy Woods: their files have names of the game's own, one for all his weapons (port_weapons.py), and star_whispy.c finds them by the last part of the original's name"""
    import mint_text as T
    text = {o.name: [(c, f, T.dec(c, f, w, o)) for c, f, w in T.mint.funcs(o)] for o in T.O.values() if re.search(TREES[boss], o.name)}
    lines = [(c, l) for F in text.values() for c, _, L in F for l in L]; bad = []; told = []; src = open(os.path.join(code, 'star_whispy.c'), encoding='utf8').read(); b = {'open': OPEN.get(boss, {})}
    there = lambda p: os.path.isfile(os.path.join(mod, 'romfs.off', *p.split('/')))
    known = set(re.findall(r'"(\w+)"', re.search(r'known\[\] = \{(.*?)\}', src)[1])); f = os.path.join(mod, 'romfs.off', 'gfx', 'Step', 'Weapon', 'Whispy', 'Breath', 'Model.bfres.cmp'); inside = set(multi.parts(fres.load(f))[1]); named = {}
    for c, l in lines:
        for p in re.findall(r"'([A-Za-z]\w*(?:/\w+)+)'", l): named.setdefault(p, c)
    for p, c in sorted(named.items()):
        q = os.path.join(S, 'gfx', *p.split('/')) + '.bfres.cmp'
        if not os.path.isfile(q): continue
        d = fres.load(q); t = p.rsplit('/', 1)[-1]
        if p in BYTYPE:
            if not there('gfx/Step/Chara/%s/Model.bfres.cmp' % BYTYPE[p]) or '"Step/Chara/%s/Model"' % BYTYPE[p] not in src: bad.append('an enemy without a picture: %s (%s)' % (p, c))
            continue
        if p in b['open']: told.append('open: %s: %s' % (p, b['open'][p])); continue
        if not any(m['shapes'] for m in fres.info(d)['models']) or point(d) or re.fullmatch(r'Step/Enemy/Whispywoods/Model\w*', p): continue
        if t not in known: bad.append('model without a picture in star_whispy.c: %s (%s)' % (p, c))
        elif t not in inside: bad.append('model not in the file of his weapons: %s (%s)' % (p, c))
    texts = src + ''.join(open(os.path.join(code, n), encoding='utf8').read() for n in ('cast.h', 'friend.c', 'items.c') if os.path.isfile(os.path.join(code, n)))
    for p in sorted(set(re.findall(r'"(Step/(?:Chara|Weapon|Effect)/[\w/]+/(?:Model|Motion|\w+))"', texts))):
        if boss in OTHERS and re.search(OTHERS[boss], p): continue
        if not there('gfx/%s.bfres.cmp' % p) and not os.path.isfile(os.path.join(D, 'gfx', *p.split('/')) + '.bfres.cmp'): bad.append('file named in the code, neither in the mod nor in the game: ' + p)
    R = effects(rec); rows = re.findall(r'\{(-?\d+), "([^"]*)", "([^"]*)", "([^"]*)"\}', open(table).read()); ids = {int(r[0]) for r in rows}; asked = asks(text)
    for n, c in sorted(asked.items()):
        if 'effect %d' % n in b['open']: told.append('open: effect %d: %s' % (n, b['open']['effect %d' % n])); continue
        if n in R and n not in ids: bad.append('effect without a row: %d %s (%s)' % (n, R[n][0], c))
        elif n not in R and n > 99: told.append('number %d is no effect of the list (%s)' % (n, c))
    for f in sorted({r[1] for r in rows}):
        if not there('ptcl/%s.ptcl.cmp' % f): bad.append('file of effects not in the mod: ' + f)
    have = set(sounds(boss)); music = set(MUSIC[boss]); se = {}
    for c, l in lines:
        for x in re.findall(r'\b0x100([0-9a-f]{4})\b', l): se.setdefault(int(x, 16), c)
    for n in sorted(have | set(se)):
        if n in music: continue
        if 'sound %d' % n in b['open']: told.append('open: sound %d: %s' % (n, b['open']['sound %d' % n])); continue
        if n not in have: bad.append('sound not in the list: %d (%s)' % (n, se[n]))
        elif not os.path.isfile(os.path.join(mod, 'data', 'snd', '%d.raw' % n)): bad.append('sound without a file: %d (%s)' % (n, se.get(n, 'bosses.py')))
    print('%s: %d classes, %d files named, %d effects asked for, %d rows, %d sounds in the scripts; missing: %d' % (boss, len(text), len(named), len(asked), len(rows), len(se), len(set(bad))))
    for x in dict.fromkeys(bad): print('  ' + x)
    for x in told:
        if x.startswith('open') or report: print('  (' + x + ')')
    if bad and not report: sys.exit(1)

def effects(rec):
    R = {}
    for l in open(rec):
        n, p, s = l.rstrip('\n').split('\t')[:3]; R.setdefault(int(n), []).append((p, s))
    return R

def asks(text):
    """the numbers the scripts give to request.. : written there, or in a register of the same function"""
    asked = {}
    for F in text.values():
        for c, f, L in F:
            t = '\n'.join(L)
            for a in (x or y for x, y in re.findall(r'\.effect\(\)[\w.()]*\.[rR]equest\w*\(([^,()]+)[,)]|\.[rR]equest(?!Stop)\w*\(([^,()]+)[,)]', t)):
                if a.isdigit(): asked.setdefault(int(a), c)
                elif re.fullmatch(r'r\d+', a):
                    for n in re.findall(r'^\s*%s = (\d+)$' % a, t, re.M): asked.setdefault(int(n), c)
    return asked

def main(boss, mod, S, rec, head, table, anims, space, report=''):
    import mint_text as T
    b = BOSS[boss]; bad = []; told = []; gfx = lambda p: S + '\\gfx\\' + p.replace('/', '\\') + '.bfres.cmp'; ex = boss.endswith('ex'); space = space == 'SPACE'
    own = r'^Scn\.Step\.Chara\.%s(\.|$)' % re.escape(b['cat']); more = b.get('scripts', []) if space else []; text = {}
    def take(rx):
        for o in T.O.values():
            if re.search(rx, o.name) and o.name not in text: text[o.name] = [(c, f, T.dec(c, f, w, o)) for c, f, w in T.mint.funcs(o)]
    take(own)
    for m in more: take(r'^Scn\.Step\.%s(\.|$)' % re.escape(m))
    lines = [(c, l) for F in text.values() for c, _, L in F for l in L]
    on = {'SPACE'} if space else set(); h = header(head, on); base = os.path.join(os.path.dirname(head), 'boss_void.h')
    listed = set(re.findall(r'"([^"]+)"', re.search(r'SA_FILES\[\]\s*=\s*\{(.*?)\}\s*;', h, re.S)[1]))
    other = set(re.findall(r'"([^"]+)"', re.search(r'SA_FILES\[\]\s*=\s*\{(.*?)\}\s*;', header(head, {'SPACE'}), re.S)[1])) if boss.startswith('void') else set()      # the flat test build has the battle in space in its folder too
    # models and animations
    named = {}
    for c, l in lines:
        for p in re.findall(r"'([A-Za-z]\w*(?:/\w+)+)'", l): named.setdefault(p, c)
    for p in list(b.get('skin', {})) + list(b.get('rigid', [])): named.setdefault(p, 'bosses.py')
    for p in re.findall(r'"((?:Step|Common)/[\w/]+)"', h): named.setdefault(p, os.path.basename(head))
    moves = repr([b.get('skin'), b.get('bones'), b.get('fxauto'), LIGHT.get(boss), LIGHT2.get(boss), CAMS.get(boss)])
    ground = lambda p: not space and re.search(r'Step/Enemy/LastBoss/|Twinklestar|FinalOutside|LastCloseContest', p)
    for p, who in sorted(named.items()):
        if not os.path.isfile(gfx(p)) or ground(p) or (not space and who == 'bosses.py' and p in other and p not in listed): continue      # (the flat test build of the last boss)
        if p in b.get('open', {}): told.append('open: %s: %s' % (p, b['open'][p])); continue
        d = fres.load(gfx(p)); I = fres.info(d)
        if p not in listed and point(d): continue
        pic = any(m['shapes'] for m in I['models']) or p.rsplit('/', 1)[-1].startswith('Bg'); twin = p[:-2] if p.endswith('Ex') else p + 'Ex'
        if twin in named and p.endswith('Ex') != ex and p not in listed: continue      # the two forms of a boss: each has his own of the pair
        if pic and p not in listed: bad.append('model not in SA_FILES: %s (%s)' % (p, who))
        elif not pic and p not in moves and p not in listed: bad.append('animation taken into no file: %s (%s)' % (p, who))
    there = lambda p: os.path.isfile(os.path.join(mod, 'romfs.off', *p.split('/')))
    for p in sorted(listed):
        if not there('gfx/StarAllies/%s.bfres.cmp' % p): bad.append('on the list, not in the mod: ' + p)
    top = os.path.join(mod, 'romfs.off', 'gfx', 'StarAllies'); plate = ['Common/Sfx/HalftonePlate/BossDemoBg' + x for x in ('', 'Motion')]      # behind every boss's entrance (halfpic.c)
    bad += ['the plate of the entrance is not in the mod: ' + p for p in plate if not there('gfx/StarAllies/%s.bfres.cmp' % p)]
    for root, _, fs in os.walk(top):
        for f in fs:
            p = os.path.relpath(os.path.join(root, f), top).replace('\\', '/')[:-10]
            if p not in listed and p not in other and p not in plate and not ground(p): (told if p.endswith('Motion') else bad).append('in the mod, not in SA_FILES: ' + p)
    # effects: numbers the scripts give to request.., and the sets the tables name
    R = effects(rec)
    rows = re.findall(r'\{(-?\d+), "([^"]*)", "([^"]*)", "([^"]*)"\}', open(table).read()); ids = {int(r[0]) for r in rows}; sets = {r[3] for r in rows}; asked = asks(text)
    for n, c in sorted(asked.items()):
        if 'effect %d' % n in b.get('open', {}): told.append('open: effect %d: %s' % (n, b['open']['effect %d' % n])); continue
        if n in R and n not in ids: bad.append('effect without a row: %d %s (%s)' % (n, R[n][0], c))
        elif n not in R and n > 99: told.append('number %d is no effect of the list (%s)' % (n, c))
    for f in sorted({r[1] for r in rows}):
        if not there('ptcl/%s.ptcl.cmp' % f): bad.append('file of effects not in the mod: ' + f)
    fx = re.search(r'#define SPACE_FX (.*)', h)
    for s in (re.findall(r'\{"(\w+)"', fx[1]) if fx and space else []) + [x[1] for x in b.get('fxauto', [])] + re.findall(r'^\s*\{"[^"]*", "[^"]*", -?\d+, "([^"]*)"', open(anims).read(), re.M):
        if s not in sets: bad.append('set of effects without a row: ' + s)
    # sounds: 0x1000000 + number (Snd.SeReqArg)
    have = set(sounds(boss)); music = set(MUSIC.get(boss.replace('ex', ''), ())); se = {}
    for c, l in lines:
        for x in re.findall(r'\b0x100([0-9a-f]{4})\b', l): se.setdefault(int(x, 16), c)
    for n in sorted(have | set(se)):
        if n in music: continue
        if n not in have and 'sound %d' % n in b.get('open', {}): told.append('open: sound %d: %s' % (n, b['open']['sound %d' % n])); continue
        if n not in have: bad.append('sound not in the list: %d (%s)' % (n, se[n]))
        elif not os.path.isfile(os.path.join(mod, 'data', 'snd', '%d.raw' % n)): bad.append('sound without a file: %d (%s)' % (n, se.get(n, 'bosses.py')))
    print('%s: %d classes, %d files named, %d listed, %d effects asked for, %d rows, %d sounds in the scripts; missing: %d' % (boss, len(text), len(named), len(listed), len(asked), len(rows), len(se), len(set(bad))))
    for x in dict.fromkeys(bad): print('  ' + x)
    for x in told:
        if x.startswith('open') or report: print('  (' + x + ')')
    if bad and not report: sys.exit(1)
if __name__ == '__main__': (trees if sys.argv[1] in TREES else main)(*sys.argv[1:10])
