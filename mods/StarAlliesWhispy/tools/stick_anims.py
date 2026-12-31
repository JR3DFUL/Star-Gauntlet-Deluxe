import sys,struct; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,mdl
H=__import__('places').SA + r'\gfx\Common\Hero\StickEnemy'; d=fres.load(H+r'\EnemyStick.bfres.cmp'); g=fres.F(d); q=g.q; names=g.dic(q(0x40)); s0=q(0x38)
import multi; P=list(multi.parts(d)[1].values())[0]; print([(b,P.bones[P.parent[i]] if P.parent[i]>=0 else None,[ [round(x,2) for x in v] if isinstance(v,(list,tuple)) else v for v in P.srt(i)]) for i,b in enumerate(P.bones)])
seen={}
for i,n in enumerate(names):
    s=s0+0x60*i; nb=struct.unpack_from('<H',d,s+0x58)[0]; sb=q(s+0x30); k=[]
    for b in range(nb):
        r=sb+0x28*b; fl=struct.unpack_from('<Q',d,r+0x18)[0]; v=struct.unpack_from('<10f',d,q(r+16)); k.append((g.str(q(r)),fl>>48&255,tuple(round(x,2) for x in v)))
    seen.setdefault(tuple(k),[]).append(n)
for k,v in seen.items(): print(v[:6],len(v)); [print('    ',x) for x in k if x[1] or v[0].startswith('EnemyStickAttackFront') or 'Wait' in v]
