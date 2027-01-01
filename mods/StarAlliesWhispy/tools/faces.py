"""The face animations (material animations, FMAA) of a Star Allies motion file, added to a Deluxe motion file made by port_weapons.motions.
The two games differ only in the head: Star Allies 120 bytes, Deluxe 112, the counts in another order (checked with Meta Knight and Dedede, who are in both).
add(ported file, [(new name, Star Allies file, its name)], {material: its new name}) -> the file. Input and output are game data."""
import sys,struct; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres
from port_motion import curve_bytes
from port_whispy import Img, relocations
U,P=struct.unpack_from,struct.pack_into
def heads(d):
    f=fres.F(d); n=f.dic(f.q(0x50)) if d[8:12]==bytes.fromhex('01010800') else f.dic(f.q(0x70)); return f,n
def turning(d):
    """does one of its material animations exchange pictures (a number of the shader called _TP_...)"""
    f,n=heads(d); q=f.q
    for i in range(len(n)):
        b=q(0x48)+120*i+8
        for m in range(U('<H',d,b+0x5c)[0]):
            a=q(b+0x28)+0x40*m
            if any(f.str(q(q(a+8)+0x18*k)).startswith('_TP_') for k in range(U('<H',d,a+0x32)[0])): return True
    return False
def pointers(d):
    r=U('<I',d,0x18)[0]; assert d[r:r+4]==b'_RLT'; n=U('<I',d,r+8)[0]; e=r+16+24*n; out=[]
    for i in range(sum(U('<I',d,r+16+24*k+20)[0] for k in range(n))):
        p,c,s,g=U('<IHBB',d,e+8*i)
        for a in range(c):
            for b in range(s): out.append(p+8*(a*(s+g)+b))
    return out
def add(base,sources,mats={}):
    r=U('<I',base,0x18)[0]; w=Img(base[:r]); w.ptrs=pointers(base); return w,into(w,sources,mats)
def into(w,sources,mats={}):
    """into a file that is still being written"""
    o=w.o; w.room(0,8); names=[s[0] for s in sources]; assert len(set(names))==len(names)
    t0=w.room(0x70*len(names)); lost=0
    for i,(nm,sd,old) in enumerate(sources):
        f,have=heads(sd); q=f.q; s=q(0x48)+120*have.index(old); t=t0+0x70*i; assert sd[s:s+4]==b'FMAA'
        flags,nmat,ncur,frames,baked,npar,npat,nvis,ntex=U('<IHHIIHHHH',sd,s+0x60); b=s+8
        P('<4sI',o,t,b'FMAA',flags); w.ptr(t+8,w.string(nm)); w.ptr(t+0x10,w.string('')); P('<II8H',o,t+0x58,frames,baked,0,nmat,ncur,npar,npat,nvis,ntex,0)
        if not nmat: continue
        w.ptr(t+0x20,w.put(sd[q(b+0x20):][:2*nmat])); md=w.room(0x40*nmat); w.ptr(t+0x28,md); pats=curs=0
        for m in range(nmat):
            a,z=q(b+0x28)+0x40*m,md+0x40*m; name=f.str(q(a)); w.ptr(z,w.string(mats.get(name,name)))
            o[z+0x28:z+0x40]=sd[a+0x28:a+0x40]; P('<H',o,z+0x2c,0xffff)      # Deluxe: no visibility curve is 65535, Star Allies wrote 0
            npa,np,nk,nc=U('<4H',sd,a+0x32); pats+=np; curs+=nc
            if npa and q(a+8):      # numbers of the shader: the parameter's name, then where its curves and constants are
                p=w.room(0x18*npa); w.ptr(z+8,p)
                for k in range(npa): u=q(a+8)+0x18*k; o[p+0x18*k:p+0x18*k+24]=sd[u:u+24]; w.ptr(p+0x18*k,w.string(f.str(q(u))))
            if np and q(a+0x10):
                p=w.room(0x10*np); w.ptr(z+0x10,p)
                for k in range(np): u=q(a+0x10)+0x10*k; o[p+0x10*k:p+0x10*k+16]=sd[u:u+16]; w.ptr(p+0x10*k,w.string(f.str(q(u))))
            if nc and q(a+0x18):
                p=w.room(0x30*nc); w.ptr(z+0x18,p)
                for k in range(nc):
                    u=q(a+0x18)+0x30*k; fb,kb=curve_bytes(sd,u); o[p+0x30*k+16:p+0x30*k+48]=sd[u+16:u+48]; w.ptr(p+0x30*k,w.put(sd[q(u):][:fb])); w.ptr(p+0x30*k+8,w.put(sd[q(u+8):][:kb]))
            if q(a+0x20): w.ptr(z+0x20,w.put(sd[q(a+0x20):][:8*nk]))
        assert (pats,curs)==(npat,ncur),(nm,pats,curs,npat,ncur)
        if ntex:
            v=q(b+0x38); w.ptr(t+0x30,w.room(8*ntex)); w.ptr(t+0x38,w.names([f.str(q(v+8*k)) for k in range(ntex)])); w.ptr(t+0x50,w.put(b'\xff'*8*ntex))
    w.ptr(0x68,t0); w.ptr(0x70,w.table(names)); return len(names)
def finish(w,n,at):
    o=w.o; P('<H',o,at,n); w.room(0,8); e=len(o); o+=relocations(w.ptrs,[(0,e)]+[(e,0)]*4,e); P('<II',o,0x18,e,len(o)); return bytes(o)
