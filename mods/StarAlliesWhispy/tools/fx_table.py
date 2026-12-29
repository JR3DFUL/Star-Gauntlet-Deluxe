"""fx_table.py <effects.txt> <recipes.txt> <out fx_table.h> : the shaders agent's list (Star Allies set -> converted file, set; several lines for a set in several parts)
joined with Star Allies' own list (effect number -> its file and set), written as the table fx.c reads. Fields split by tab, comma, '->' or '='. A set nobody converted gives no line: nothing is shown."""
import sys, re, os
eff, rec, out = sys.argv[1:4]; parts = {}
for l in open(eff, encoding='utf-8', errors='replace'):
    l = l.split('#')[0].strip()
    if not l: continue
    f = [x.strip().strip('"') for x in re.split(r'\t|->|=|,|;', l) if x.strip()]
    if len(f) < 3: f = l.split()
    if len(f) < 3: print('not understood:', l[:80]); continue
    k = f[0]; d = re.sub(r'\.ptcl(\.cmp)?$', '', f[1].replace('\\', '/')); d = re.sub(r'^.*?ptcl/', '', d); k = k.rsplit('/', 1)[-1].rsplit(':', 1)[-1]
    for s in f[2:]:
        if not re.fullmatch(r'\w+', s): continue
        parts.setdefault(k, []).append((d, s))
rows = []; used = set(); names = {}
for l in open(rec):
    n, path, st, var, en = l.rstrip('\n').split('\t'); names[st] = 1
    # the same set name can be in several Star Allies files: Whispy's own numbers first, else only the numbers his fight asks for
    if not (833 <= int(n) <= 865 or int(n) in (111, 281, 308)): continue
    if st.endswith('Ex'): used.add(st); continue      # the hard fight's own sets never belong in the normal fight
    for d, s in parts.get(st, []): rows.append((int(n), d, s, st)); used.add(st)
for k in parts:                                                                # sets without a number: his animations start them by name
    if k not in used and not k.endswith('Ex'):
        for d, s in parts[k]: rows.append((-1, d, s, k))
for f, s in {(r[1], r[2]) for r in rows}: assert len(f) < 48 and len(s) < 48, (f, s)
with open(out, 'w') as o:
    o.write('/* made by tools/fx_table.py: his effect number, the converted file (romfs ptcl/<file>.ptcl.cmp), the set in it */\nstatic const struct { int id; const char *file, *set, *his; } fx_tab[] = {\n')
    for r in sorted(rows): o.write('    {%d, "%s", "%s", "%s"},\n' % r)
    if not rows: o.write('    {0, 0, 0, 0}\n')
    o.write('};\n')
print(len(rows), 'parts for', len({r[0] for r in rows}), 'numbers,', len({r[1] for r in rows}), 'files')
