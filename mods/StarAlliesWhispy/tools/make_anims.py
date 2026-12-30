"""notes/anims.txt with lengths and loops as the motion files have them, plus Knuckle Joe: python make_anims.py <out>"""
import sys; o=sys.argv[1]; sys.argv=['x']; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); from tools_anims import rows
T=[l.rstrip('\r\n').split('\t') for l in open(__import__('places').GEN + '/anims.txt')]; memo={}; out=[]; fixed=0; same=0
for p,n,l,k in T:
    r=memo.setdefault(p,{x[1]:x for x in rows(p)}) if p not in memo else memo[p]; x=r.get(n); new=[p,n,str(x[2]),str(x[3])] if x else [p,n,l,k]; fixed+=new!=[p,n,l,k]; same+=new==[p,n,l,k]; out.append(new)
for p in ('Common/Hero/Knucklejoe/Motion','Common/Hero/Knucklejoe/Hat'): out+=[[str(v) for v in r[:4]] for r in rows(p)]
open(o,'w',newline='\n').write(''.join('\t'.join(r)+'\n' for r in out)); print(len(out),'lines,',fixed,'corrected,',same,'unchanged')
