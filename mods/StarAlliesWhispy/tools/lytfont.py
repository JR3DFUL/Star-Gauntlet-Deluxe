"""lytfont.py <arc.cmp> [pane] : lists the font definition files of a layout archive, and the font and spot of a text pane"""
import sys,struct,re,zstandard
U=struct.unpack_from
def arc(p):
    r=open(p,'rb').read(); i=r.find(b'\x28\xb5\x2f\xfd'); return zstandard.ZstdDecompressor().decompressobj().decompress(r[i:])
def files(d,at=0):
    assert d[at:at+4]==b'SARC'; e='<' if d[at+6:at+8]==b'\xff\xfe' else '>'; base=U(e+'I',d,at+12)[0]; n=U(e+'H',d,at+0x1a)[0]; names=at+0x20+16*n+8; F={}
    for k in range(n):
        h,a,s,t=U(e+'4I',d,at+0x20+16*k); o=names+4*(a&0xffff); F[d[o:d.index(b'\0',o)].decode()]=d[at+base+s:at+base+t]
    return F
if __name__=='__main__':
    F=files(arc(sys.argv[1])); 
    for k,v in F.items():
        if k.endswith('.arc') or v[:4]==b'SARC':
            for q,w in files(v).items(): F=dict(F); F[k+'/'+q]=w
    for k,v in F.items():
        if 'cpx' in k: print(k,len(v),v[:4],re.findall(rb'[\w\-\.]{6,}',v)); print('   ',[hex(x) for x in U('<%dI'%min(60,len(v)//4),v,0)])
    if len(sys.argv)>2:
        for k,v in F.items():
            if not k.endswith('.bflyt'): continue
            fo=v.find(b'fnl1'); fn=re.findall(rb'[\w\-\.]{5,}',v[fo+12:fo+U('<I',v,fo+4)[0]]) if fo>0 else []
            for m in re.finditer(rb'txt1',v):
                o=m.start(); 
                if v[o+12:o+36].split(b'\0')[0].decode('latin1')==sys.argv[2]: print(k,'at',[round(x,1) for x in U('<3f',v,o+44)],'u16s',U('<8H',v,o+84),fn)
