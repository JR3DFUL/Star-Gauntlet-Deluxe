"""Star Allies' colour grading of the arena ("Grass_01": two colour tables, near and far) in place of the one Deluxe uses for the room ("Log").
python port_grading.py <SA romfs> <DX romfs> <out romfs>"""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,cnd,texs; from convert_whispy import pack
S,D,O=sys.argv[1:4]
def out(p,b): os.makedirs(os.path.dirname(O+p),exist_ok=True); open(O+p,'wb').write(b); print(p,len(b))
P=r'\gfx\Step\Rendering\ColorGrading.bfres.cmp'; a=fres.load(S+P); b=bytearray(fres.load(D+P)); T={t['name']:t for t in texs.tex(a)}; U={t['name']:t for t in texs.tex(bytes(b))}
for new,old in (('Grass_01','Log_1'),('Grass_02','Log_2')):
    s,d=T[new],U[old]; assert [s[k] for k in('fmt','w','h','size')]==[d[k] for k in('fmt','w','h','size')]; b[d['data']:d['data']+d['size']]=a[s['data']:s['data']+s['size']]
out(P,pack(bytes(b)))
q=r'\cinemoparam\Step\Rendering\ColorGrading.cndbin'; c=cnd.read(open(D+q,'rb').read(),True); s=cnd.read(open(S+r'\param\Step\Rendering\ColorGrading.cndbin','rb').read(),False)
src={v[0]:v[3] for x in s['objects'] if x[0]=='Grass_01' for _,V in x[3] for v in V}; assert cnd.read(cnd.write(c),True)==c
for x in c['objects']:
    if x[0]=='Log':
        for _,V in x[3]:
            for v in V:
                if v[0] in ('FarZ','NearZ'): v[3]=src[v[0]]
                if v[0]=='Type': v[3]=(6).to_bytes(4,'little') # his type 1 is Deluxe's 2, read from both games' code: tools/port_gradetype.py puts it in
out(q,cnd.write(c))
q=r'\cinemoparam\Step\Decoration\Log\LandProp.cndbin'; c=cnd.read(open(O+q,'rb').read(),True)
for x in c['sections']:
    if x[0]=='@ColorGrading':
        for _,V in x[3]:
            for v in V:
                if v[0]=='ColorGradingParam': v[3]='Log'
out(q,cnd.write(c))
