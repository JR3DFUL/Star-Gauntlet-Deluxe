"""fmaa.py <file> <animation> : parameter curves of a material animation, sampled every 5 frames"""
import sys,struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres
b=fres.load(sys.argv[1]) if __name__=='__main__' else b''; U=struct.unpack_from
def s(o): n=U('<H',b,o)[0]; return b[o+2:o+2+n].decode('latin1')
def curve(p):
    fa,ka=U('<2Q',b,p); fl,n,to=U('<HHI',b,p+16); st,en,sc,of=U('<4f',b,p+24); ft,kt,ct=fl&3,fl>>2&3,fl>>4&7
    F=[U('<f',b,fa+4*i)[0] if ft==0 else U('<h',b,fa+2*i)[0]/32 if ft==1 else b[fa+i] for i in range(n)]; w={0:4,1:2,2:1}[ct] if ct in(0,1,2) else 1
    f,z={0:('f',4),1:('h',2),2:('b',1)}[kt]; K=[[x*sc for x in U('<%d%s'%(w,f),b,ka+z*w*i)] for i in range(n)]
    def at(t):
        t=max(st,min(en,t)); i=max([k for k in range(n) if F[k]<=t] or [0]); d=(F[i+1]-F[i]) if i+1<n else 1; x=(t-F[i])/d; k=K[i]
        return of+(k[0]+x*(k[1]+x*(k[2]+x*k[3])) if ct==0 else k[0]+x*k[1] if ct==1 else k[0])
    return ct,to,st,en,n,at
p=b.find(b'FMAA'); 
while p>=0 and __name__=='__main__':
    q=U('<9Q',b,p+16); 
    if s(U('<Q',b,p+8)[0] or q[0])==sys.argv[2]:
        fr,=U('<I',b,p+0x60+8-0) ; print('header',U('<12H',b,p+96)); d=q[7]
        print('material block',[hex(x) for x in U('<8Q',b,d)],U('<12H',b,d+64))
        r=U('<8Q',b,d); pi,cu,co=None,None,None
        for x in r[1:]:
            pass
        blk=r
        # parameter infos: name, first curve, float curves, int curves, first constant, constants
        for name,x in zip('abcdefgh',r):
            if x and x<len(b)-64: print(name,hex(x),U('<16H',b,x))
    p=b.find(b'FMAA',p+4)
