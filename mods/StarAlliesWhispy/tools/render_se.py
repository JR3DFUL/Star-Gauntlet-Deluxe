# render_se.py <out folder> <part> <parts> [ids...] : Star Allies' sound effects as 48 kHz stereo waves, from the user's own dump
import sys,os,struct,math,random,array
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import sar
A=sar.Sar(); D=A.d; U=struct.unpack_from; RATE=48000
FI=A.items(0x2106); emb={}
def raw(i):
    p=FI[i]; t,_,o=U('<HHI',D,p)
    if t!=0x220c: return None
    t2,_,o2,z=U('<HHII',D,p+o); return None if o2==0xffffffff else D[A.file+o2:A.file+o2+z]
def groups():
    for g in A.items(0x2105):
        f,=U('<I',D,g)
        if f==0xffffffff: continue
        b=raw(f)
        if not b or b[:4]!=b'FGRP': continue
        n,=U('<H',b,16); s={U('<H',b,20+12*i)[0]:U('<I',b,24+12*i)[0] for i in range(n)}
        inf=s[0x7800]+8; dat=s[0x7801]+8; c,=U('<I',b,inf)
        for i in range(c):
            q=inf+U('<HHI',b,inf+4+8*i)[2]; fid,t,_,o,z=U('<IHHII',b,q)
            if o!=0xffffffff: emb.setdefault(fid,b[dat+o:dat+o+z])
groups()
def getf(i): return raw(i) or emb.get(i)
def secs(b): n,=U('<H',b,16); return {U('<H',b,20+12*i)[0]:U('<I',b,24+12*i)[0] for i in range(n)}
wavs={}; banks={}
def wave(war,idx):
    k=(war,idx)
    if k in wavs: return wavs[k]
    f,=U('<I',D,A.items(0x2103)[war]); b=getf(f)
    if not b: raise KeyError('wave archive %d'%war)
    s=secs(b); q=s[0x6800]+8; c,=U('<I',b,q); t,_,o,z=U('<HHII',b,q+4+12*idx); w=b[s[0x6801]+8+o:][:z]
    ws=secs(w); i=ws[0x7000]+8; enc,loop,rate,ls,n,_=U('<BBxxIIII',w,i); ct=i+20; cc,=U('<I',w,ct); dat=ws[0x7001]+8; out=[]
    for c in range(min(cc,1)):
        ci=ct+U('<HHI',w,ct+4+8*c)[2]; t,_,so,t2,_,ao=U('<HHIHHI',w,ci); src=dat+so
        if enc==2:
            co=U('<16h',w,ci+ao); ps,y1,y2=U('<Hhh',w,ci+ao+32); r=array.array('h',bytes(2*n)); k2=0; p=src
            while k2<n:
                h=w[p]; p+=1; sc=1<<(h&15); a=co[(h>>4)*2]; bb=co[(h>>4)*2+1]
                for j in range(14):
                    if k2>=n: break
                    x=w[p+(j>>1)]; x=(x>>4) if not j&1 else x&15; x=x-16 if x>7 else x
                    v=(x*sc*2048+1024+a*y1+bb*y2)>>11; v=max(-32768,min(32767,v)); r[k2]=v; k2+=1; y2=y1; y1=v
                p+=7
        elif enc==1: r=array.array('h',w[src:src+2*n])
        else: r=array.array('h',[(x-256 if x>127 else x)<<8 for x in w[src:src+n]])
        out=r
    wavs[k]=(out,rate,bool(loop),ls,n); return wavs[k]
def bank(i):
    if i in banks: return banks[i]
    f,=U('<I',D,A.items(0x2101)[i]); b=getf(f)
    if not b: raise KeyError('bank %d'%i)
    q=secs(b)[0x5800]+8; T={}
    for j in range(2): t,_,o=U('<HHI',b,q+8*j); T[t]=q+o
    keys=sorted(T); wt=T[keys[0]]; it=T[keys[1]]; c,=U('<I',b,wt); ids=[U('<II',b,wt+4+8*k) for k in range(c)]
    banks[i]=(b,ids,it); return banks[i]
def pick(b,p,v):
    t,_,o=U('<HHI',b,p); q=p+o
    if t==0x6000: r=q
    elif t==0x6001:
        c,=U('<I',b,q); bo=b[q+4:q+4+c]; j=next((k for k,x in enumerate(bo) if v<=x),None)
        if j is None: return None
        r=q+4+(c+3)//4*4+8*j
    elif t==0x6002:
        lo,hi=b[q],b[q+1]
        if not lo<=v<=hi: return None
        r=q+4+8*(v-lo)
    else: return None
    t,_,o=U('<HHI',b,r)
    return None if o==0xffffffff or t==0 else q+o
def region(bk,prg,key,vel):
    b,ids,it=bank(bk); c,=U('<I',b,it)
    if prg>=c: return None
    t,_,o=U('<HHI',b,it+4+8*prg)
    if o==0xffffffff: return None
    k=pick(b,it+o,key); v=k and pick(b,k,vel)
    if not v: return None
    w,=U('<I',b,v); fl=A_flags(b,v+4); war,ix=ids[w]; env=(127,127,127,0,127)
    if 9 in fl and fl[9]!=0xffffffff:
        e=v+fl[9]; t,_,o=U('<HHI',b,e); env=tuple(b[e+o:e+o+5]) if o<0x1000 else tuple(b[e:e+5])
    pit=struct.unpack('<f',struct.pack('<I',fl[3]))[0] if 3 in fl else 1.0
    return dict(wave=(war&0xffffff,ix),key=fl.get(0,60)&255,vol=fl.get(1,127)&255,pan=(fl.get(2,64)&255),pitch=pit,noff=fl.get(4,0)&255,env=env)
def A_flags(b,p):
    m,=U('<I',b,p); r={}; q=p+4
    for i in range(32):
        if m>>i&1: r[i]=U('<I',b,q)[0]; q+=4
    return r
HI=[0,1,5,14,26,38,51,63,73,84,92,100,109,120,127,132,137,143,148]
def atk(a): x=HI[127-a] if a>=109 else 255-a; return (x/256)**.2 if x else 0
def rel(v): return 65535 if v==127 else 24 if v==126 else (v*2+1)/640 if v<50 else 12/(126-v)
class Track:
    def __init__(s,pc): s.pc=pc; s.wait=0; s.st=[]; s.vol=127; s.vol2=127; s.pan=64; s.ipan=64; s.bend=0; s.br=2; s.tr=0; s.prg=0; s.nw=True; s.bank=0; s.env=[None]*4; s.sweep=0; s.lpf=64; s.porta=None; s.ptime=0; s.cmp=True; s.tie=False; s.mod=(0,16,0,1,0); s.loop=[]; s.end=False; s.hold=0; s.last=None; s.damper=0
def render(sid,seed=1,limit=6.0):
    R=random.Random(seed); s=A.sound(sid); q=s['info']; t,_,o=U('<HHI',D,q); bt=q+o; c,=U('<I',D,bt); bks=[U('<I',D,bt+4+4*i)[0]&0xffffff for i in range(c)]
    fl=A.flags(q+12); b=getf(s['file']); 
    if not b: raise KeyError('file %d'%s['file'])
    base=secs(b)[0x5000]+8; tr={0:Track(fl.get(0,0))}; tempo=120.; tb=48; main=127; var=[0]*48; voices=[]; tick=0.; now=0.
    ST=240; dt=ST/RATE; L=[]; Rr=[]; unk=set(); idle=0
    def vl(t):
        v=0
        while True:
            x=b[base+t.pc]; t.pc+=1; v=v<<7|x&127
            if not x&128: return v
    def u8(t): t.pc+=1; return b[base+t.pc-1]
    def s8(t): v=u8(t); return v-256 if v>127 else v
    def s16(t): v,=U('<h',b,base+t.pc); t.pc+=2; return v
    def u24(t): v=int.from_bytes(b[base+t.pc:base+t.pc+3],'little'); t.pc+=3; return v
    def step(t):
        nonlocal tempo,tb,main
        c=u8(t); ran=vr=iff=False
        if c==0xa2: iff=True; c=u8(t)
        if c==0xa0: ran=True; c=u8(t)
        elif c==0xa1: vr=True; c=u8(t)
        elif 0xa3<=c<=0xa5: c=u8(t); ran=False; t._tm=1
        tm=getattr(t,'_tm',0); t._tm=0
        def arg(f):
            if ran: lo=s16(t); hi=s16(t); return R.randint(min(lo,hi),max(lo,hi))
            if vr: return var[u8(t)]
            return f(t)
        ok=(not iff) or t.cmp
        def fin():
            if tm: s16(t)
        if c<0x80:
            v=u8(t); n=arg(vl); fin()
            if ok:
                k=c+t.tr; note(t,max(0,min(127,k)),v,n)
                if t.nw: t.wait=n; t.fin=(n==0)
            return
        if c==0x80: n=arg(vl); fin(); t.wait=n if ok else 0; return
        if c==0x81: n=arg(vl); fin(); 
        elif c in(0x88,): x=u8(t); y=u24(t); 
        elif c in(0x89,0x8a): y=u24(t)
        elif c in(0xb0,0xb1,0xb2,0xb4,0xb5,0xb6) or 0xbd<=c<=0xdf: n=arg(s8 if c in(0xc3,0xc4) else u8); fin()
        elif c==0xb3: s16(t); return
        elif 0xe0<=c<=0xe4: n=arg(s16); fin()
        elif c==0xf0: x=u8(t); y=u8(t) if (0x80<=x<=0x95) else None; n=arg(s16) if y is not None else arg(u8 if x<0xe0 else s16); fin()
        elif c in(0xfb,0xfc,0xfd,0xff): pass
        elif c==0xfe: s16(t); return
        else: unk.add(hex(c)); t.end=True; return
        if not ok: return
        if c==0x81: t.prg=n
        elif c==0x88: tr[x]=Track(y)
        elif c==0x89: t.jumps=getattr(t,'jumps',0)+1; t.pc=y
        elif c==0x8a: t.st.append(t.pc); t.pc=y
        elif c==0xfd: 
            if t.st: t.pc=t.st.pop()
        elif c==0xff: t.end=True
        elif c==0xd4: t.loop.append([t.pc,n])
        elif c==0xfc:
            if t.loop:
                l=t.loop[-1]
                if l[1]==0: t.pc=l[0]; t.jumps=getattr(t,'jumps',0)+1
                else:
                    l[1]-=1
                    if l[1]>0: t.pc=l[0]
                    else: t.loop.pop()
        elif c==0xb0: tb=n
        elif c==0xb6: t.bank=n
        elif c==0xc0: t.pan=n
        elif c==0xc1: t.vol=n
        elif c==0xc2: main=n
        elif c==0xc3: t.tr=n
        elif c==0xc4: t.bend=n
        elif c==0xc5: t.br=n
        elif c==0xc7: t.nw=bool(n)
        elif c==0xc8: t.tie=bool(n)
        elif c==0xc9: t.porta=n+t.tr
        elif c==0xce: t.porta=(t.last if t.last is not None else 60) if n else None
        elif c==0xcf: t.ptime=n
        elif 0xca<=c<=0xcd: m=list(t.mod); m[c-0xca]=n; t.mod=tuple(m)
        elif c==0xe0: m=list(t.mod); m[4]=n; t.mod=tuple(m)
        elif 0xd0<=c<=0xd3: t.env[c-0xd0]=n
        elif c==0xfb: t.env=[None]*4
        elif c==0xd5: t.vol2=n
        elif c==0xd8: t.lpf=n
        elif c==0xdc: t.ipan=n
        elif c==0xe1: tempo=float(n)
        elif c==0xe3: t.sweep=n
        elif c==0xf0:
            if 0x80<=x<=0x8b:
                f={0x80:lambda a,z:z,0x81:lambda a,z:a+z,0x82:lambda a,z:a-z,0x83:lambda a,z:a*z,0x84:lambda a,z:int(a/z) if z else a,0x85:lambda a,z:a<<z if z>=0 else a>>-z,0x86:lambda a,z:R.randint(min(0,z),max(0,z)),0x87:lambda a,z:a&z,0x88:lambda a,z:a|z,0x89:lambda a,z:a^z,0x8a:lambda a,z:~z,0x8b:lambda a,z:a%z if z else a}[x]; var[y%48]=f(var[y%48],n)
            elif 0x90<=x<=0x95: a=var[y%48]; t.cmp=[a==n,a>=n,a>n,a<=n,a<n,a!=n][x-0x90]
    def note(t,k,v,n):
        if t.bank>=len(bks): return      # a bank the sound does not have: the note stays silent, the rest goes on
        r=region(bks[t.bank],t.prg,k,v)
        if not r: unk.add('no instrument %d key %d'%(t.prg,k)); return
        e=list(r['env'])     # attack decay sustain hold release
        for i,j in ((0,0),(1,1),(2,2),(3,4)):
            if t.env[i] is not None: e[j]=t.env[i]
        w=wave(*r['wave']); sw=t.sweep/64.; 
        if t.porta is not None: sw+=t.porta-k
        ln=n*60/(tempo*tb) if n else None; st=ln if t.ptime==0 else t.ptime**2*abs(sw)*.005/ (4) if sw else 0
        voices.append(dict(t=t,w=w,r=r,k=k,v=v,pos=0.,env=-904.,ph=0,left=ln,e=e,sw=sw,st=st or 0,age=0.,y=0.,g=None)); t.last=k
        if t.porta is not None: t.porta=k
    while now<limit:
        tick+=dt*tempo*tb/60
        while tick>=1:
            tick-=1
            for i in sorted(tr):
                t=tr[i]
                if t.end: continue
                if t.wait>0: t.wait-=1
                if t.wait>0: continue
                g=0
                while not t.end and t.wait<=0 and g<2000: step(t); g+=1
                if getattr(t,'jumps',0)>400: t.end=True
        l=[0.]*ST; r2=[0.]*ST
        for x in voices[:]:
            t=x['t']; e=x['e']
            for ms in range(5):
                if x['ph']==0:
                    a=atk(e[0]); x['env']*=a
                    if x['env']>-1/32: x['env']=0.; x['ph']=1
                elif x['ph']==1:
                    sl=400*math.log10(e[2]/127) if e[2] else -904; x['env']-=rel(e[1])
                    if x['env']<=sl: x['env']=sl; x['ph']=2
                elif x['ph']==3: x['env']-=rel(e[4])
            if x['left'] is not None and not x['r']['noff']:
                x['left']-=dt
                if x['left']<=0 and x['ph']<3: x['ph']=3
            if x['env']<=-904+1e-3 and x['ph']>=2: voices.remove(x); continue
            sm,rate,lp,ls,n=x['w']; sw=x['sw']*(1-x['age']/x['st']) if x['st'] and x['age']<x['st'] else 0; md=0
            if t.mod[0] and t.mod[2]==0: md=math.sin(2*math.pi*x['age']*t.mod[1]*.390625)*t.mod[0]/127*t.mod[3]
            p=2**((x['k']-x['r']['key']+t.bend/127*t.br+sw+md)/12)*x['r']['pitch']*rate/RATE
            g=(x['v']/127*x['r']['vol']/127*t.vol/127*t.vol2/127*main/127)**2*10**(x['env']/200)*s['vol']/127/32768
            if t.mod[0] and t.mod[2]==1: g*=10**(math.sin(2*math.pi*x['age']*t.mod[1]*.390625)*t.mod[0]/127*t.mod[3]*6/20)
            pn=max(0,min(127,t.pan+t.ipan-64+x['r']['pan']-64))/127; gl=math.cos(pn*math.pi/2)*1.414; gr=math.sin(pn*math.pi/2)*1.414
            g0=x['g'] if x['g'] is not None else g; dg=(g-g0)/ST; x['g']=g; pos=x['pos']; y=x['y']; k=1. if t.lpf>=64 else 1-math.exp(-2*math.pi*16000*2**((t.lpf-64)/6.4)/RATE); gone=False
            for i in range(ST):
                j=int(pos)
                if j>=n-1:
                    if lp and n>ls+1: pos=ls+(pos-ls)%(n-ls-1); j=int(pos)
                    else: gone=True; break
                f=pos-j; a=sm[j]; a+=(sm[j+1]-a)*f; y+=(a-y)*k; z=y*g0; g0+=dg; l[i]+=z*gl; r2[i]+=z*gr; pos+=p
            x['pos']=pos; x['y']=y; x['age']+=dt
            if gone: voices.remove(x)
        L+=l; Rr+=r2; now+=dt
        if all(t.end for t in tr.values()) and not voices: break
        idle=idle+1 if not voices else 0
        if idle>200: break
    o=array.array('h',bytes(4*len(L))); pk=max(max(map(abs,L),default=0),max(map(abs,Rr),default=0)); 
    for i,(a,z) in enumerate(zip(L,Rr)): o[2*i]=int(max(-1,min(1,a))*32767); o[2*i+1]=int(max(-1,min(1,z))*32767)
    return o,s,pk,unk,any(getattr(t,'jumps',0) for t in tr.values()) and now>=limit
if __name__=='__main__':
    out,part,parts=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); os.makedirs(out,exist_ok=True)
    ids=[int(x)&0xffffff for x in sys.argv[4:]] or [i for i in range(2516) if any(A.sound(i)['name'].startswith(p) for p in ('SE_BossWw',))]
    for n,i in enumerate(ids):
        if n%parts!=part: continue
        s=A.sound(i)
        if s['type']!=0x2203: print(i,s['name'],'other kind',hex(s['type'])); continue
        try: o,s,pk,unk,lo=render(i)
        except Exception as e: print(i,s['name'],'FAILED',type(e).__name__,e); continue
        open(os.path.join(out,'%d.raw'%i),'wb').write(o.tobytes()); print(i,s['name'],'%.2f s'%(len(o)/2/RATE),'peak %.2f'%pk,'loops' if lo else '',sorted(unk) or '')
