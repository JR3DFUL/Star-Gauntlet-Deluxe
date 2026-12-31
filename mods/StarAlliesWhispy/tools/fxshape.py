"""Primitive shapes (FRES in an effect file): every model's vertex attributes, buffers and indices, both versions."""
import sys,struct; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres
U=lambda d,f,o:struct.unpack_from('<'+f,d,o)
def models(d):
    f=fres.F(d); h=f.h; mo,names=f.q(0x28),f.dic(f.q(0x30)); pos=[]; p=d.find(b'FMDL',mo)
    while p>=0: pos.append(p); p=d.find(b'FMDL',p+4)
    R=[]
    for i,o in enumerate(pos[:len(names)]): R.append((names[i],o,f.q(o+0x20+h),f.q(o+0x28+h)))
    return f,R
def shape(d,f,m):
    nm,o,v,s=m; h=f.h; a=f.q(v+8+h); bo,na,nb,vi,vc,sc=U(d,'IBBHIH',v+0x48+h); at=[(f.str(f.q(a+16*k)),)+U(d,'HHHBB',a+16*k+8) for k in range(na)]
    bi=f.q(0x90+(0x20 if f.new else 0)); pool=f.q(bi+8); szs,sts=f.q(v+0x30+h),f.q(v+0x38+h); sz=[U(d,'I',szs+16*k)[0] for k in range(nb)]; st=[U(d,'I',sts+16*k)[0] for k in range(nb)]
    mesh=f.q(s+0x18+h); fo,prim,fmt,cnt,first=U(d,'5I',mesh+0x20); es={0:1,1:2,2:4}[fmt]; b0=pool+bo; B=[]
    for z in sz: B.append(d[b0:b0+z]); b0+=(z+7)//8*8
    return dict(attrs=at,na=na,nb=nb,vc=vc,sizes=sz,strides=st,bufs=B,mesh=(fo,prim,fmt,cnt,first),idx=d[pool+fo:pool+fo+cnt*es],pool=pool,nmesh=U(d,'B',s+0x50+(0xc if h else 0)+11)[0],bb=f.q(s+0x38+h),rad=f.q(s+0x40+h))
