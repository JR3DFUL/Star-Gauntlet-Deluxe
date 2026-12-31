"""mataanims.py <list file> <gfx paths...>: adds material animations' lengths as animation lines (a model that moves by its materials only) when the file has no skeletal one of that name; loop = flag bit 2 at +0x60"""
import sys,struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); from resec import secs
L=sys.argv[1]; have={tuple(l.split('\t')[:2]) for l in open(L).read().splitlines()}; n=0; out=''
for p in sys.argv[2:]:
    d,f,o=secs(p)
    if 'FMAA' in o:
        names,a,s,_=o['FMAA']
        for i,k in enumerate(names):
            q=a+s*i; fl,_c,fr=struct.unpack_from('<IIi',d,q+0x60); print(p,k,fr,hex(fl))
            if (p,k) not in have: out+='%s\t%s\t%d\t%d\n'%(p,k,fr,fl>>2&1); n+=1
open(L,'a',newline='\n').write(out); print(n,'new')
