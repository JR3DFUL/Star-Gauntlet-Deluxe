import sys,struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fmaa,fres
U=struct.unpack_from
def read(path):
    d=fres.load(path); fmaa.b=d; g=fres.F(d); sq=g.q; have=g.dic(sq(0x40)); s0=sq(0x38); out={}
    for i,nm in enumerate(have):
        s=s0+0x60*i; assert d[s:s+4]==b'FSKA'; fr=U('<I',d,s+0x4c)[0]; nb=U('<H',d,s+0x58)[0]; sb=sq(s+0x30); B={}
        for b in range(nb):
            r=sb+0x28*b; fl=U('<Q',d,r+0x18)[0]; nc=fl>>48&0xff; bp=sq(r+16); base=U('<10f',d,bp) if bp else None; C=[]
            for c in range(nc): C.append(fmaa.curve(sq(r+8)+0x30*c))
            B[g.str(sq(r))]=(hex(fl),base,C)
        out[nm]=(fr,B)
    return out
if __name__=='__main__':
    for n in ('BurstFruit','BurstFruitBig'):
        for a,(fr,B) in read(__import__('places').SA + r'\gfx\Step\Enemy\Whispywoods\Weapon\%s.bfres.cmp'%n).items():
            for bn,(fl,base,C) in B.items():
                if 'Scale' in bn: print(n,a,fr,bn,fl,'base',[round(x,3) for x in base],[(c[1],[round(c[5](t),2) for t in range(0,fr+1,max(1,fr//12))]) for c in C])
