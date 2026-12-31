"""mint_text.py <class regex> [function regex] : Star Allies' scripts as readable statements, for the check of the files (check_files.py) and for own notes. Output is game data: keep it on this PC."""
import sys,re,struct; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import mint
O=mint.load(('Step','Default','App')); H=mint.hashes()
FN={}
for o in O.values():
    for c in o.list(o.cl):
        n,V,M=mint.members(o,c)
        for name,h,a in M: FN[h]=(n,name)
def args(sig):
    s=sig[sig.index('(')+1:sig.rindex(')')]; d=0; n=0 if not s.strip() else 1
    for ch in s: d+=ch in '(<'; d-=ch in ')>'; n+=ch==',' and d==0
    return n
short=lambda s: re.sub(r'\b(?:Scn\.Step\.(?:Chara\.|CharaUtil\.|Component\b\.?|Core\.)?|GObj\.|Hel\.)','',s)
def val(D,v,flt=None):
    if v+4>len(D): return '?'
    i,=struct.unpack_from('<i',D,v); f,=struct.unpack_from('<f',D,v)
    if i==0: return '0'
    if -100000<i<100000: return str(i)
    if 1e-6<abs(f)<1e7: return '%g'%round(f,5)+('' if '.' in '%g'%round(f,5) else '.')
    return hex(i&0xffffffff)
def text(D,v): return repr(D[v:D.find(b'\0',v)].decode('latin1'))
BIN={0x16:'+',0x17:'-',0x18:'*',0x19:'/',0x1a:'%',0x1b:'*',0x1c:'/',0x1d:'%',0x21:'+',0x22:'-',0x23:'*',0x24:'/',0x28:'<',0x29:'<=',0x2a:'<',0x2b:'<=',0x2c:'==',0x2d:'!=',0x2e:'<',0x2f:'<=',0x30:'==',0x31:'!=',0x34:'==',0x35:'!=',0x36:'===',0x37:'!==',0x38:'eq',0x39:'ne',0x3d:'&',0x3e:'|',0x3f:'^',0x42:'<<',0x43:'>>'}
def info(o,X,D,q):
    """(uses, defs, kind)"""
    op,z,x,y,v=q&255,q>>8&255,q>>16&255,q>>24,q>>16; k=lambda *r:{a for a in r if a<128}
    if op in(1,2,3,4,8,0x0d,0x0e,0x0f): return set(),{z}
    if op in(5,9,0x0a,0x0b,0x0c,0x20,0x27,0x32,0x33,0x40,0x41,0x57,0x5f,0x60,0x61,0x62,0x63,0x64,0x66,0x6a): return {x},{z}
    if op==6: return k(x,y),{z,z+1}
    if op in(0x11,0x12,0x13,0x14): return {z,x},set()
    if op==0x15: return {z},set()
    if op in BIN: return k(x,y),{z}
    if op in(0x1e,0x1f,0x25,0x26,0x56,0x6b): return {z},{z}
    if op in(0x45,0x46): return {z},set()
    if op==0x48: return {y},set()
    if op in(0x49,0x4a,0x4b,0x4c):
        h=X[v]
        if op==0x49: c,n=FN.get(h,('?',H.get(h,'#%08x'%h))); full=n; void=n.split('(')[0].split(' ')[0]=='void' or ' ' not in n.split('(')[0];
        else: full=H.get(h,'#%08x'%h); void=op==0x4b
        na=args(full) if '(' in full else 3
        if op==0x49:
            base=z if void else z+1;
            # instance functions of script classes: 'this' first
            u=set(range(base,base+na+1)) ; st=not c.split('.')[-1][:1].islower() and is_static(c,n)
            u=set(range(base,base+na+(0 if st else 1)))
        elif op==0x4a: u=set(range(z+(0 if H.get(h,'').startswith('void') else 1),z+1+na))
        elif op==0x4b: u=set(range(z,z+1+na))
        else: u=set(range(z+1,z+2+na));
        return u,{z} if not void or op==0x4a else set()
    if op==0x4f: return {z},set()
    if op==0x50: return {z,x,y},set()
    if op==0x51: return {z,x},set()
    if op==0x52: return {z},set()
    if op in(0x53,0x54): return set(),{z}
    if op in(0x58,0x5c): return {z},{z}
    if op==0x59: return {z,x},{z}
    if op==0x5d: return {x,y,z},{z}
    if op==0x67: return set(),{z}
    if op==0x69: return {z},set()
    return set(),set()
STAT={}
def is_static(c,n):
    """a function of a class without 'this': guessed from its first call's use of register"""
    k=(c,n)
    if k in STAT: return STAT[k]
    m=c.split('.')[-1]; fn=n.split('(')[0].split(' ')[-1]
    STAT[k]=fn[:1].isupper(); return STAT[k]
def dec(c,f,w,o):
    X,D=o.xref(),o.sdata(); N=len(w); nm=lambda v:(H.get(X[v]) or '#%08x'%X[v]) if v<len(X) else '?'
    ent={0}; succ={}
    for i,q in enumerate(w):
        op=q&255; off=struct.unpack('<h',struct.pack('<H',q>>16))[0]
        if op==0x44: succ[i]=[i+off]; ent|={i+off,i+1}
        elif op in(0x45,0x46): succ[i]=[i+1,i+off]; ent|={i+off,i+1}
        elif op==0x48: succ[i]=[]; ent.add(i+1)
        else: succ[i]=[i+1]
    ent={e for e in ent if 0<=e<N}; I=[info(o,X,D,q) for q in w]; live=[set() for _ in range(N+1)]; ch=True
    while ch:
        ch=False
        for i in range(N-1,-1,-1):
            s=set()
            for j in succ[i]:
                if 0<=j<=N: s|=live[j]
            s=(s-I[i][1])|I[i][0]
            if s!=live[i]: live[i]=s; ch=True
    out=[]; R={}; tn=0; lastuse={}
    stat=is_static(c,f); void=f.split('(')[0].split(' ')[0]=='void' or ' ' not in f.split('(')[0]
    b=0 if void else 1; names=re.sub(r'const |ref ','',f[f.index('(')+1:f.rindex(')')]).split(','); base={}
    if not stat: base[b]='this'; b+=1
    for a in names:
        if a.strip(): base[b]=(a.strip().split('.')[-1][:1].lower() or 'a')+a.strip().split('.')[-1][1:3].lower()+str(b); b+=1
    R=dict(base); g=lambda r:R.get(r,'r%d'%r)
    def flush(i):       # what lives on past this block
        for r in sorted(R):
            if r in live[i] and R[r]!='r%d'%r and not(R[r]==base.get(r)): out.append('      r%d = %s'%(r,R[r]))
        R.clear()
    refd={}
    fixed={r for r in base if not any(r in I[i][1] for i in range(N))}
    for i,q in enumerate(w):
        if i in ent and i:
            if succ.get(i-1)==[i]: flush(i)
            else: R.clear()
            for r in fixed: R[r]=base[r]
            out.append('L%d:'%i)
        if not i: pass
        op,z,x,y,v=q&255,q>>8&255,q>>16&255,q>>24,q>>16; kx=lambda r: g(r) if r<128 else val(D,(r-128)*4); off=struct.unpack('<h',struct.pack('<H',v))[0]; put=lambda s: out.append('      '+s)
        fld=lambda n: n.split('.')[-1]
        if op==1: R[z]='0'
        elif op==2: R[z]='1'
        elif op==3: R[z]=val(D,v)
        elif op==4: R[z]=text(D,v)
        elif op in(5,0x60,0x61,0x66): R[z]=g(x)
        elif op==6: a,b_=kx(x),None; R[z]=a; R[z+1]=kx(y)
        elif op in(8,0x0e): R[z]=short(nm(v))
        elif op in(9,0x0b): R[z]=g(x) if g(x).startswith('&') is False else g(x)[1:]
        elif op in(0x0a,0x0c,0x57): R[z]=g(x)+'.'+fld(nm(y))
        elif op==0x56: R[z]=g(z)+'.'+fld(nm(v))
        elif op in(0x11,0x13): put('%s = %s'%(g(z),g(x)))
        elif op in(0x12,0x14): put('%s.%s = %s'%(g(z),fld(nm(y)),g(x)))
        elif op==0x15: put('%s = %s'%(short(nm(v)),g(z)))
        elif op in BIN: R[z]='(%s %s %s)'%(kx(x),BIN[op],kx(y)) if op not in(0x38,0x39) else '(%s %s %s)'%(g(x) if x<128 else text(D,(x-128)*4),BIN[op],g(y) if y<128 else text(D,(y-128)*4))
        elif op==0x1e or op==0x25: R[z]='(%s+1)'%g(z)
        elif op==0x1f or op==0x26: R[z]='(%s-1)'%g(z)
        elif op in(0x20,0x27): R[z]='-'+g(x)
        elif op==0x41: R[z]='!'+g(x)
        elif op==0x40: R[z]='~'+g(x)
        elif op==0x32: R[z]='(%s < 0)'%g(x)
        elif op==0x33: R[z]='(%s <= 0)'%g(x)
        elif op in(0x5f,0x62): R[z]='int(%s)'%g(x)
        elif op in(0x63,0x64): R[z]='flt(%s)'%g(x) if not re.fullmatch(r'-?\d+',g(x)) else g(x)
        elif op in(0x44,0x45,0x46):
            t=i+off; cond={0x44:'',0x45:'if %s '%g(z),0x46:'if not %s '%g(z)}[op]
            if op==0x44: flush(t if t<N else N)
            else:
                keep=dict(R); L=live[i+1]|live[min(t,N)]
                for r in sorted(R):
                    if r in L and R[r]!='r%d'%r and R[r]!=base.get(r): out.append('      r%d = %s'%(r,R[r]))
            put('%sgoto L%d'%(cond,t))
        elif op==0x48: put('return'+('' if void else ' '+g(y)))
        elif op in(0x49,0x4a,0x4b,0x4c):
            h=X[v]; u,d=I[i]; A=[g(r) for r in sorted(u)]
            if op==0x49: C,n=FN.get(h,('?','?')); st=is_static(C,n); n=n.split('(')[0].split(' ')[-1]; own=C
            else: full=nm(v); n=full.split('(')[0]; own,n=(n.rsplit('.',1)+[''])[:2] if '.' in n else ('',n); st=n[:1].isupper() or op==0x4a or n.startswith('#') or not own
            own=short(own); own=re.sub(r'^'+re.escape(short(c.rsplit('.',2)[0]))+r'\.','~',own) if own else own
            if n=='this': s='%s(%s)'%(own.split('.')[-1],', '.join(A[1:])); (out.append('      #B '+s) if op==0x4b and 'Aabb' in s else None);
            elif st: s='%s.%s(%s)'%(own,n,', '.join(A))
            else: s='%s.%s(%s)'%(A[0] if A else '?',n,', '.join(A[1:]))
            s=s.replace('.opSub(',' .-(').replace('.opAdd(',' .+(').replace('.opMul(',' .*(')
            if n=='this' and op==0x4b: R[min(u)]=s; refd[min(u)]=s;
            elif d:
                if len(s)>150: tn+=1; put('t%d = %s'%(tn,s)); s='t%d'%tn
                elif op==0x49 and i+1<N: tn+=1; put('t%d = %s'%(tn,s)); s='t%d'%tn
                R[z]=s
            else: put(s)
        elif op==0x4f: put('WAIT %s'%g(z))
        elif op==0x50: put('copy %s <- %s (%s)'%(g(z),g(x),g(y)))
        elif op==0x51:
            if g(z).startswith('buf'):
                k=g(z)
                for r in list(R):
                    if R[r]==k: R[r]=g(x)
            else: put('%s := %s'%(g(z),g(x)))
        elif op==0x52:
            if not g(z).startswith('buf'): put('%s := 0'%g(z))
        elif op in(0x53,0x54): R[z]='buf%d_%s'%(i,short(nm(v)).split('.')[-1])
        elif op in(0x58,0x5c): R[z]='list[%s]'%g(z)
        elif op==0x59: R[z]='%s[%s]'%(g(z),g(x))
        elif op==0x5d: R[z]='%s[%s]'%(g(z),g(x))
        elif op==0x67: R[z]='new '+short(nm(v))
        elif op==0x0d: R[z]='size'
        elif op==0x0f: R[z]='type '+short(nm(v))
        elif op==0x6a: R[z]='classname(%s)'%g(x)
        elif op==0x6b: R[z]='name(%s)'%g(z)
        elif op in(0,0x47,0x55,0x65,0x68,0x69,0x5a,0x5e): pass
        else: put('?? %02x z%d x%d y%d'%(op,z,x,y))
    # drop unused labels
    used=set(re.findall(r'goto (L\d+)','\n'.join(out))); return [l for l in out if not l.endswith(':') or l[:-1] in used]
if __name__=='__main__':
    rc=re.compile(sys.argv[1]); rf=re.compile(sys.argv[2]) if len(sys.argv)>2 else None
    for o in O.values():
        if not rc.search(o.name): continue
        for c,f,w in mint.funcs(o):
            if rf and not rf.search(f): continue
            print('## %s :: %s'%(short(c),short(f))); print('\n'.join(l[:260] for l in dec(c,f,w,o)))
