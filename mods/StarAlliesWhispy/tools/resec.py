"""resec.py <bfres under gfx, no extension> ... : what is inside: models with skeleton entries, skeletal/material/visibility/shape animations with frames"""
import sys,struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres
import places; G=places.SA+'/gfx/'
def secs(p):
    d=fres.load(G+p+'.bfres.cmp'); f=fres.F(d); out={}
    for tag,o in (('FMDL',0x28),('FSKA',0x38),('FMAA',0x48),('FVIS',0x58),('FSHA',0x68),('FSCN',0x78)):
        a,dc=struct.unpack_from('<QQ',d,o)
        if not a: continue
        names=f.dic(dc) if dc else []; sz=0
        i=d.find(d[a:a+4],a+4) if names else a
        out[tag]=(names,a,(i-a) if len(names)>1 else 0,d[a:a+4])
    return d,f,out
if __name__=='__main__':
    for p in sys.argv[1:]:
        d,f,o=secs(p); print(p)
        for t,(n,a,s,m) in o.items(): print('  ',t,m,len(n),n[:12],hex(a),hex(s),d[a:a+0x70].hex(' ',4) if t not in('FMDL',) else '')
