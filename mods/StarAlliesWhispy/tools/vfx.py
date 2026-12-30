# reads the effect files of both games (VFXB): sections, effect names, versions. Numbers and names only.
import struct,sys
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
def lz4(b,o=4):
    if b[:4]!=b'\x04\x22\x4d\x18':
        n,=struct.unpack_from('<I',b,0)
        if b[4:8]==b'\x04\x22\x4d\x18': b=b[4:]
    f=b[4]; p=7+(8 if f&8 else 0); out=bytearray()
    while True:
        z,=struct.unpack_from('<I',b,p); p+=4
        if z==0: break
        raw=z>>31; z&=0x7fffffff; e=p+z
        if raw: out+=b[p:e]; p=e; continue
        while p<e:
            t=b[p]; p+=1; l=t>>4
            if l==15:
                while True:
                    x=b[p]; p+=1; l+=x
                    if x!=255: break
            out+=b[p:p+l]; p+=l
            if p>=e: break
            d=b[p]|b[p+1]<<8; p+=2; m=t&15
            if m==15:
                while True:
                    x=b[p]; p+=1; m+=x
                    if x!=255: break
            m+=4; s=len(out)-d
            if d>=m: out+=out[s:s+m]
            else:
                for i in range(m): out.append(out[s+i])
        p=e
        if f&16: p+=4
    return bytes(out)
def load(p): return lz4(open(p,'rb').read())
def walk(d,o,lv=0,out=None):
    out=[] if out is None else out
    while True:
        m=d[o:o+4]; size,child,nxt,attr,data,_,cnt,_2=struct.unpack_from('<IIIIIIHH',d,o+4); out.append((lv,m,o,size,child,nxt,attr,data,cnt))
        if child!=0xffffffff: walk(d,o+child,lv+1,out)
        if nxt==0xffffffff: return out
        o+=nxt
if __name__=='__main__':
    for p in sys.argv[1:]:
        d=load(p); print(p[-50:],len(d),d[:4],'version',struct.unpack_from('<IIII',d,0)[2:], d[:64].hex())
        fo,=struct.unpack_from('<H',d,22); w=walk(d,fo)
        for l,m,o,size,c,n,a,da,cnt in w:
            nm=d[o+da+16:o+da+80].split(b'\0')[0].decode('latin1') if m in(b'ESET',b'EMTR') else ''
            if l<2 or m==b'ESET': print('  '*l,m.decode('latin1'),hex(o),'size',size,'data',da,'n',cnt,nm)
        e=[x for x in w if x[1]==b'EMTR']; print('emitters',len(e),'sizes',sorted({x[3] for x in e}),'data at',{x[7] for x in e},'extra',sorted({x[1] for x in w if x[0]>2}))
