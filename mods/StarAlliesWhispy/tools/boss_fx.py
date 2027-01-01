"""boss_fx.py <boss> <Star Allies romfs> <Deluxe romfs> <recipes.txt> <old fx_table.h> <out romfs> <out fx_table_<boss>.h> <out fx_anim_<boss>.h>
The effects of a boss: his files converted whole, the table number -> file and set (what every fight needs is taken over from the first table), and the effects his animations start by themselves.
An own set of a common file goes to a file of its own named after the boss."""
import sys, os, re, subprocess, struct
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.dirname(H)]
import fres, anim_fx
from bosses import BOSS
def main(boss, S, D, rec, old, out, table, anims):
    b = BOSS[boss]; rows = [eval('(' + l.strip()[1:-2] + ')') for l in open(old, encoding='utf8') if l.strip().startswith('{') and not any('StarAllies/' + n in l for n in ('Whispy', 'Burningleo', 'Bladeknight', 'Chilly'))]; rows = [r for r in rows if len(r) == 4]; have = {r[0] for r in rows}
    R = [l.rstrip('\n').split('\t') for l in open(rec)]
    where = {}; taken = {}      # (his file, set) -> converted file; file name -> whose it is: several of his files are called Common
    for path, sets in b['fx'].items():
        import port_effects; src = S + '\\ptcl\\' + path.replace('/', '\\') + '.ptcl.cmp'; G = [sets] if sets and type(sets) is not str else port_effects.groups(src, sets)
        for k, part in enumerate(G):
            w = path.split('/'); base = w[-1] if taken.setdefault(w[-1], path) == path else w[-2] + w[-1]; assert taken.setdefault(base, path) == path, path
            name = base + ('' if sets is None else boss.capitalize()) + ('' if k == 0 else chr(65 + k)); f = 'StarAllies/' + name; o = out + '\\ptcl\\StarAllies\\' + name + '.ptcl.cmp'
            r = subprocess.run([sys.executable, H + '\\port_effects.py', src, D, o, *(part if sets or len(G) > 1 else [])], capture_output=True, text=True); print(r.stdout.split('\n')[0] or r.stderr[-300:]); assert r.returncode == 0
            for st in part: where[path, st] = f
        for n, p, st, var, en in R:
            if (p, st) in where and p == path and int(n) not in have: rows.append((int(n), where[p, st], st, st))
        for a in b.get('fxauto', []):
            if a[0] == path: rows.append((-1, where[path, a[1]], a[1], a[1]))
    L = []
    for m in b['gfx']:
        d = S + '\\gfx\\' + (m if m.startswith(('Common', 'DemoExt')) else 'Step/' + m).replace('/', '\\')
        for root, _, fs in os.walk(d):
            for x in sorted(fs):
                if not x.endswith('.bfres.cmp'): continue
                g = bytes(fres.load(root + '\\' + x))
                if not struct.unpack_from('<Q', g, 0x38)[0]: continue
                try: ls, n, _ = anim_fx.lists(g)
                except Exception as e: print('  animations of', x, 'cannot be searched:', repr(e)[:60]); continue
                rel = (root + '\\' + x)[len(S) + 5:-10].replace('\\', '/')
                for a, y, ln in ls:
                    try: rw = anim_fx.decode(y)[2]
                    except Exception as e: print('  not read:', rel, a, repr(e)[:60]); continue
                    for t in rw:
                        if len(t) > 2: L.append((rel, a, t[0], t[1], t[2], t[3], t[4]))
    known = where; W = []
    for rel, a, fr, path, st, bone, sw in L:
        if (path, st) not in known: print('  an animation wants', path, st, 'which is not converted:', rel, a); continue
        r = (-1, where[path, st], st, st)
        if r not in rows: rows.append(r)
        W.append((rel, a, -1 if fr == 'loop' else fr, st, bone, *sw))
    with open(table, 'w', newline='\n') as o:
        o.write('/* made by tools/boss_fx.py: his effect number, the converted file (romfs ptcl/<file>.ptcl.cmp), the set in it */\nstatic const struct { int id; const char *file, *set, *his; } fx_tab[] = {\n' + ''.join('    {%d, "%s", "%s", "%s"},\n' % r for r in sorted(rows)) + '};\n')
    with open(anims, 'w', newline='\n') as o:
        o.write('/* made by tools/boss_fx.py: the effects animations start by themselves: motion file, animation, frame (-1: as long as it runs), set, bone, and four switches (sa 5e63c) */\nstatic const struct { const char *path, *anim; int frame; const char *set, *bone; int place, turn, size, once; } fx_anim[] = {\n' + ''.join('    {"%s", "%s", %d, "%s", "%s", %d, %d, %d, %d},\n' % r[:9] for r in W) + '    {0, 0, 0, 0, 0, 0, 0, 0, 0}};\n')
    print(len(rows), 'rows,', len(W), 'started by animations')
if __name__ == '__main__': main(*sys.argv[1:9])
