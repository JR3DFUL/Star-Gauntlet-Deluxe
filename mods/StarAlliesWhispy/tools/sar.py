# Star Allies' sound archive: which sound is what. Reads only.
import struct
P=r'C:\Games\StarAllies\dump\romfs\snd\Eclair.bfsar'
class Sar:
    def __init__(s,p=P):
        d=s.d=open(p,'rb').read(); n,=struct.unpack_from('<H',d,16); s.sec={}
        for i in range(n):
            t,_,o,z=struct.unpack_from('<HHII',d,20+12*i); s.sec[t]=(o,z)
        s.strg=s.sec[0x2000][0]+8; s.info=s.sec[0x2001][0]+8; s.file=s.sec[0x2002][0]+8
        s.tab={}
        for i in range(8):
            t,_,o=struct.unpack_from('<HHI',d,s.info+8*i); s.tab[t]=s.info+o
        b=s.strg; t,_,o=struct.unpack_from('<HHI',d,b); base=b+o; c,=struct.unpack_from('<I',d,base); s.names=[]
        for i in range(c):
            t,_,o,z=struct.unpack_from('<HHII',d,base+4+12*i); s.names.append(d[base+o:base+o+z].rstrip(b'\0').decode('ascii','replace'))
    def items(s,t):
        b=s.tab[t]; c,=struct.unpack_from('<I',s.d,b); return [b+struct.unpack_from('<HHI',s.d,b+4+8*i)[2] for i in range(c)]
    def flags(s,p):
        m,=struct.unpack_from('<I',s.d,p); r={}; q=p+4
        for i in range(32):
            if m>>i&1: r[i]=struct.unpack_from('<I',s.d,q)[0]; q+=4
        return r
    def sound(s,i):
        p=s.items(0x2100)[i]; f,pl,vol,rf=struct.unpack_from('<IIBB',s.d,p); t,_,o=struct.unpack_from('<HHI',s.d,p+12); fl=s.flags(p+20)
        return dict(file=f,player=pl,vol=vol,type=t,info=p+o,flags=fl,name=s.names[fl[0]] if 0 in fl and fl[0]<len(s.names) else '?')
if __name__=='__main__':
    import sys
    a=Sar(); print({hex(k):len(a.items(k)) for k in a.tab if k!=0x220b}, len(a.names))
    for x in sys.argv[1:]:
        i=int(x)&0xffffff; r=a.sound(i); print(x,i,r['name'],hex(r['type']),'file',r['file'],'player',hex(r['player']),'vol',r['vol'],{k:hex(v) for k,v in r['flags'].items()}, a.d[r['info']:r['info']+32].hex())
