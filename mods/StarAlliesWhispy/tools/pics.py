"""pics.py : pictures out of a layout archive's texture container (BNTX), as PIL images; numbers only are ever printed"""
import sys,struct
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from arcs import allfiles
import texs
U=struct.unpack_from
def table(d):
    n,=U('<I',d,0x24); arr,=U('<Q',d,0x28); R={}
    for i in range(n):
        p,=U('<Q',d,arr+8*i); nm,=U('<Q',d,p+0x60); l,=U('<H',d,nm); w,h=U('<ii',d,p+0x24)
        R[d[nm+2:nm+2+l].decode()]=dict(p=p,fmt=U('<I',d,p+0x1c)[0],w=w,h=h,mips=U('<H',d,p+0x16)[0],bh=U('<I',d,p+0x34)[0]&7,size=U('<I',d,p+0x50)[0],swz=d[p+0x58:p+0x5c],data=U('<Q',d,U('<Q',d,p+0x70)[0])[0])
    return R
def picture(d,t):
    """RGBA as the game sees it: the texture's own channel order applied"""
    from PIL import Image
    im=texs.image(d,t); one=Image.new('L',im.size,255); zero=Image.new('L',im.size,0); im=im.convert('RGBA') if im.mode!='RGBA' else im; c=im.split(); k={0:zero,1:one,2:c[0],3:c[1],4:c[2],5:c[3]}
    return Image.merge('RGBA',[k[x] for x in t['swz']])
def load(path): F=allfiles(path+'.arc.cmp'); d=F['timg/__Combined.bntx']; return d,table(d)
