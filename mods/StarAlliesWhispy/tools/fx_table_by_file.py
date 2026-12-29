"""fx_table_by_file.py <effects.txt> <recipes.txt> <out fx_table.h>: as fx_table.py, but a first column with his file in front (Step/Enemy/Common/Smoke) fits only the number of that very file and set,
so equal set names in different files cannot be mixed up. A plain name means a set of Step/Enemy/Whispywoods."""
import sys,re
eff,rec,out=sys.argv[1:4]; W='Step/Enemy/Whispywoods'; parts={}; rows=[]; used=set()
for l in open(eff,encoding='utf-8'):
    l=l.split('#')[0].rstrip()
    if l:
        k,f,s=[x.strip() for x in l.split('\t')]; p=k.rsplit('/',1); assert not k.endswith('Ex') and len(f)<48 and len(s)<48; parts.setdefault((p[0],p[1]) if len(p)==2 else (W,k),[]).append((f,s))
for l in open(rec):
    n,path,st,var,en=l.rstrip('\n').split('\t')
    for f,s in parts.get((path,st),[]): rows.append((int(n),f,s,st)); used.add((path,st))
for k in parts:
    if k not in used:
        assert k[0]==W,('no number for',k)
        for f,s in parts[k]: rows.append((-1,f,s,k[1]))
with open(out,'w',newline='\n') as o:
    o.write('/* made by tools/fx_table_by_file.py: his effect number, the converted file (romfs ptcl/<file>.ptcl.cmp), the set in it */\nstatic const struct { int id; const char *file, *set, *his; } fx_tab[] = {\n'+''.join('    {%d, "%s", "%s", "%s"},\n'%r for r in sorted(rows))+'};\n')
print(len(rows),'parts,',len({r[0] for r in rows}),'numbers,',len({r[1] for r in rows}),'files')
