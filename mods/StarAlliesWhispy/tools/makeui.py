"""makeui.py <out.arc> : the user's own Star Allies countdown layout (StepReviveCountdown) for Deluxe, plus the partners' HUD pictures, as one layout archive.
   Input and output are game data: they stay on this PC. The layouts keep every place, size, colour and movement of Star Allies; changed are the version mark (8.3 -> 9.0),
   the fonts' file names (the same typefaces as Deluxe calls them) and the texture container's head.
   Partners (table PARTNERS): name in the DLL, where the picture comes from. dee: Deluxe's own mask shop picture; joe: Star Allies' HUD symbol in its own colours"""
import sys,struct
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from PIL import Image
from arcs import allfiles
from flyt import secs,cs
from pics import table,picture
import port_scenery
U=struct.unpack_from
import places; DX=places.DX+'/lyt/'; SA=places.SA+'/lyt/'
SIZE=256; FONT='FOT-KurokaneStd-EB-OL-M-Scalable'
def mask_shop(name):
    F=allfiles(DX+'YyCmn/OmenSs/Parts.arc.cmp'); d=F['timg/__Combined.bntx']; return picture(d,table(d)[name])
def symbol(ability):
    """CmnAbilityIcon as the game puts it together: plate (scale .98) in the colour the animation <Ability>Color gives it, the sign over it in the second colour"""
    F=allfiles(SA+'Cmn/AbilityIcon/Parts.arc.cmp'); d=F['timg/__Combined.bntx']; T=table(d); v=F['anim/CmnAbilityIcon_%sColor.bflan'%ability]; col={}
    from flan import U as _; i=v.find(b'pai1'); ne,=U('<H',v,i+14); eo,=U('<I',v,i+16)
    for e in U('<%dI'%ne,v,i+eo):
        e+=i; nm=cs(v[e:e+28])
        for g in U('<%dI'%v[e+28],v,e+32):
            g+=e
            if v[g:g+4]!=b'FLMC': continue
            for z in U('<%dI'%v[g+4],v,g+8): z+=g; col[nm,v[z+1]]=U('<f',v,z+U('<I',v,z+8)[0]+4)[0]
    back=tuple(round(col['BackP',k]) for k in range(3)); sign=tuple(round(col['IconP',k]) for k in range(4,7)); n=T['Back^q']['w']; out=Image.new('RGBA',(n,n)); s=round(n*.98)
    for t,c,size in(('Back^q',back,s),('Ability%sImage^t'%ability,sign,n)):
        a=picture(d,T[t]).getchannel('A').resize((size,size),Image.LANCZOS); at=Image.new('L',(n,n)); at.paste(a,((n-size)//2,)*2); p=Image.new('RGBA',(n,n),c+(0,)); p.putalpha(at); out=Image.alpha_composite(out,p)
    print('symbol',ability,'plate',back,'sign',sign); return out
PARTNERS=[('Dee',lambda:symbol('Parasol')),('Joe',lambda:symbol('Fighter'))]      # Star Allies' HUD shows a helper by his ability's sign; Deluxe's mask shop face instead: lambda:mask_shop('OmenImg_Waddledee^u')
def face_place():
    """where Deluxe's own round face (Kirby's) stands in the picture of player two's pane: box in the 256 wide picture, worked out from both panes of LifeGaugeStatusIcon"""
    F=allfiles(DX+'Cmn/HeroPanel/Parts.arc.cmp'); d=F['timg/__Combined.bntx']; v=F['blyt/LifeGaugeStatusIcon.bflyt']; P={}
    for t,o,s in secs(v):
        if t in('pic1','pan1'): x=v[o:o+s]; P[cs(x[12:36])]=(U('<3f',x,44),U('<2f',x,68),U('<2f',x,76))
    im=picture(d,table(d)['InfoFaceKirbyPink01^u']); box=im.getchannel('A').point(lambda z:255 if z>127 else 0).getbbox(); out=[]
    for k in range(4):
        i=k&1; tr,sc,wh=P['P_Icon']; q=(box[k]/im.size[i]-.5)*wh[i]*sc[i]*(1 if i==0 else -1)+tr[i]+P['N_Kirby'][0][i]; tr,sc,wh=P['P_WaitW']; q=(q-tr[i]-P['N_Wado'][0][i])/sc[i]*(1 if i==0 else -1); out.append(round((q/wh[i]+.5)*SIZE))
    return out
def on_face(im,box):
    """the sign's own round plate as large as, and where, the game's round face is"""
    c=im.crop(im.getchannel('A').point(lambda z:255 if z>127 else 0).getbbox()); s=round((box[2]-box[0]+box[3]-box[1])/2); mx,my=(box[0]+box[2])//2,(box[1]+box[3])//2; o=Image.new('RGBA',(SIZE,SIZE)); o.paste(c.resize((s,s),Image.LANCZOS),(mx-s//2,my-s//2)); return o
def swizzle(im):
    b=im.tobytes(); w=im.width*4; bh=16; pitch=w//64; o=bytearray(w*im.height)
    for y in range(im.height):
        yy=y%8; row=(y//(8*bh))*pitch*512*bh+(y%(8*bh))//8*512+yy//2*64+(yy%2)*16
        for x in range(0,w,16): X=x%64; k=row+x//64*512*bh+X//32*256+X%32//16*32; o[k:k+16]=b[y*w+x:y*w+x+16]
    return bytes(o)
def container(base,pics):
    """a texture container holding our own pictures (RGBA, sRGB), records copied from one that is there"""
    r=table(base)['CountCircle^t']['p']; rec=base[r:r+0xa0]; o=bytearray(0x200); arr=len(o); o+=bytes(8*len(pics)); struct.pack_into('<I',o,0x24,len(pics)); struct.pack_into('<Q',o,0x28,arr)
    for i,(n,im) in enumerate(pics):
        o+=bytes(-len(o)%16); p=len(o); struct.pack_into('<Q',o,arr+8*i,p); d=swizzle(im); q=bytearray(rec); struct.pack_into('<H',q,0x16,1); struct.pack_into('<I',q,0x1c,0x0b06); struct.pack_into('<ii',q,0x24,im.width,im.height)
        struct.pack_into('<I',q,0x34,U('<I',q,0x34)[0]&~7|4); struct.pack_into('<II',q,0x50,len(d),512); q[0x58:0x5c]=bytes((2,3,4,5)); o+=q; nm=len(o); e=n.encode(); o+=struct.pack('<H',len(e))+e+b'\0'; o+=bytes(-len(o)%16)
        mt=len(o); o+=bytes(16); struct.pack_into('<QQ',o,p+0x60,nm,0); struct.pack_into('<Q',o,p+0x70,mt); struct.pack_into('<Q',o,mt,len(o)); o+=d
    return bytes(o)
def names_section(t,L):
    b=bytearray(struct.pack('<4sII',t,0,len(L))); off=4*len(L); s=b''
    for n in L: b+=struct.pack('<I',off+len(s)); s+=n.encode()+b'\0'
    b+=s; b+=bytes(-len(b)%4); struct.pack_into('<I',b,4,len(b)); return bytes(b)
def fonts(x):
    """the fonts of a layout, in their order (each text names its font by its place in this list), under the names Deluxe gives the same typefaces: OLM, the one with outline, is OL-M there, and all are scalable"""
    r=[]
    for i in range(U('<H',x,8)[0]):
        n=cs(x[12+U('<I',x,12+4*i)[0]:]); q=n.split('.')[0]; q=(q[:-4]+'-OL-M' if q.endswith('-OLM') else q)+'-Scalable'
        if not __import__('os').path.isfile(places.DX+'/font/Region/STD/%s.bin'%q): raise SystemExit('makeui: Deluxe has no font %s (for %s)'%(q,n))
        r.append(q+'.fcpx')
    return r
def layout(v,name=None,textures=None):
    o=bytearray(v[:U('<H',v,6)[0]])
    for t,a,s in secs(v):
        x=v[a:a+s]
        if t=='fnl1': x=names_section(b'fnl1',fonts(x))
        if t=='txl1' and textures: x=names_section(b'txl1',[textures.get(n,n) for n in [cs(x[12+U('<I',x,12+4*i)[0]:]) for i in range(U('<I',x,8)[0])]])
        if t=='lyt1' and name: y=x[:28]+name.encode()+b'\0'; y+=bytes(-len(y)%4); x=y[:4]+struct.pack('<I',len(y))+y[8:]
        o+=x
    struct.pack_into('<I',o,8,0x09000000); struct.pack_into('<I',o,12,len(o)); return bytes(o)
def sarc(F):
    def h(n):
        r=0
        for c in n.encode(): r=(r*0x65+c)&0xffffffff
        return r
    L=sorted(F.items(),key=lambda x:h(x[0])); fat=b''; fnt=b''; data=bytearray()
    for n,v in L: al=0x1000 if v[:4] in (b'BNTX',b'BNSH') else 0x100; data+=bytes(-len(data)%al); fat+=struct.pack('<4I',h(n),0x01000000|len(fnt)//4,len(data),len(data)+len(v)); data+=v; e=n.encode()+b'\0'; fnt+=e+bytes(-len(e)%4)
    base=0x14+12+len(fat)+8+len(fnt); base+=-base%0x1000
    b=struct.pack('<4sHHIII',b'SARC',0x14,0xfeff,base+len(data),base,0x100)+struct.pack('<4sHHI',b'SFAT',12,len(L),0x65)+fat+struct.pack('<4sHH',b'SFNT',8,0)+fnt; return b+bytes(base-len(b))+bytes(data)
def main(out):
    s=allfiles(SA+'Step/Body/ReviveCountdown.arc.cmp'); d=allfiles(DX+'Step/Body.arc.cmp'); P=[]; swap={}
    at=face_place(); print('face place',at)
    for i,(n,f) in enumerate(PARTNERS):
        im=on_face(f(),at); a=im.getchannel('A'); g=im.convert('L'); w=Image.new('L',im.size,255)
        P+=[('Star%s^u'%n,im),('Star%sGrey^u'%n,Image.merge('RGBA',(g,g,g,a))),('Star%sWhite^u'%n,Image.merge('RGBA',(w,w,w,a)))]
    B=s['timg/__Combined.bntx']; F={}; pics=dict(zip(['CountNumber1^q','CountNumber2^q','CountNumber3^q','CountNumber4^q','CountNumber5^q','CountCircle^t'],[x[0] for x in P]))
    F['timg/__Combined.bntx']=port_scenery.textures(d['timg/__Combined.bntx'],[(B,set(table(B))),(container(B,P),{x[0] for x in P})])
    v=s['blyt/StepReviveCountdown.bflyt']; F['blyt/StepReviveCountdown.bflyt']=layout(v); F['blyt/StarPartners.bflyt']=layout(v,'StarPartners',pics)
    for k,x in s.items():
        if k.startswith('anim/'): x=bytearray(x); struct.pack_into('<I',x,8,0x09000000); F[k]=bytes(x)
    for n in('StepReviveCountdown','StarPartners'): F['pinfo/%s.bin'%n]=d['pinfo/ChallengeCountDown.bin']
    F['fcpx/%s.bfcpx'%FONT]=d['fcpx/%s.bfcpx'%FONT]
    r=sarc(F); open(out,'wb').write(r)
    # read back
    from lytfont import files
    G=files(r); assert G==F; t=G['timg/__Combined.bntx']; T=table(t); O=table(B)
    for n in O: assert t[T[n]['data']:][:T[n]['size']]==B[O[n]['data']:][:O[n]['size']],n
    for n,im in P:
        import texs; assert T[n]['fmt']==0x0b06 and t[T[n]['data']:][:T[n]['size']]==swizzle(im); bb=im.getchannel('A').point(lambda z:255 if z>127 else 0).getbbox(); print(n,im.size,'box',bb)
    print(out,len(r),'files',len(G),'textures',len(T))
if __name__=='__main__': main(sys.argv[1])
