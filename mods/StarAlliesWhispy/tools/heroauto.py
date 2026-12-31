# heroauto.py <Star Allies romfs> <folder with names.txt and star_natives.txt> <out hero_auto.h> : what an engine function of a player answers when nothing better is written: its return type decides
import re, sys
import mint
S, N, OUT = sys.argv[1:4]; mint.ROOT = S + '/mint'; O = mint.load(('App', 'Default', 'Step')); H = {int(l[:8], 16): l[9:] for l in open(N + '/names.txt', encoding='latin1').read().split('\n') if len(l) > 9}
val, called = set(), set()
for o in O.values():
    X = o.xref()
    for c, f, w in mint.funcs(o):
        for x in w:
            op, v = x & 255, x >> 16
            if op in (0x53, 0x4a, 0x4b, 0x4c) and v < len(X):
                t = H.get(X[v])
                if t and op == 0x53:
                    if ' ' not in t: val.add(t)
                elif t: called.add(t)
SZ={'Hel.Vector2':8,'Hel.Vector3':12,'Hel.Axis3':36,'Hel.Matrix34':48,'Hel.Geo.Aabb2':16,'Hel.Geo.Aabb3':24,'Hel.Util.Angle':4,'Util.Decimal':8,'GObj.MoveParamAccel':16,'GObj.MoveParamDecel':16,'GObj.MoveParamFall':16,'Snd.SeReqArg':32,'Hel.Util.FrameCounter':8,'G3D.NodeRef':16,'G3D.MaterialRef':16,'G3D.MeshRef':16,'G3D.ShaderParamRef':16,'Scn.Step.Hero.ObjPtr':16,'Scn.Step.Chara.ObjPtr':16,'Scn.Step.Item.ObjPtr':16}
BIG={'Scn.Step.CharaUtil.AttackInfo','Scn.Step.CharaUtil.DamageInfo','Scn.Step.CharaUtil.MapCollResult','Scn.Step.CharaUtil.RayCheckResult','Scn.Step.OColl.OwnerPtr','Scn.Step.OColl.OwnerIdList','Scn.Step.OColl.AttackBranchProxy','Scn.Step.OColl.HitBranchProxy'}
rows={}
for l in open(N+'/star_natives.txt',encoding='latin1'):
    p=l.rstrip('\n').split('\t')
    if len(p)<3: continue
    s=p[2]; i=s.index('(') if '(' in s else -1
    if i<0 or not re.match(r'(Scn\.Step|GObj|OColl|G3D|Hel|Dynamics|Lyt|MColl|Storage|Ui)\.',s): continue
    h=s[:i]; j=h.rfind(' ')
    if j<0: full=s; ret='void'; own=h[:h.rfind('.')]
    else:
        fn=h[j+1:]; t=h[:j]; best=None
        for full in called:          # filled below by index instead
            break
        rows.setdefault('_',[]).append((t,fn+s[i:])); continue
ix={}
for c in called:
    if '(' in c:
        i=c.index('('); k=c[:i].rfind('.'); 
        if ' ' not in c[:i]: ix.setdefault(c[k+1:],[]).append(c[:k])
out={}
for t,f in rows['_']:
    for own in ix.get(f,()):
        q=t.replace('const ','') if not t.startswith(own) else t
        if not t.startswith(own+'.'): continue
        ret=t[len(own)+1:].replace('const ','').replace('ref ','').strip()
        if ret=='void': k,n='n',0
        elif ret in('bool','int','uint','float','string'): k,n='z',0
        elif ret in SZ: k,n='v',SZ[ret]
        elif ret in BIG: k,n='v',128
        elif ret in val: k,n='v',8
        elif f.split('(')[1][0]!=')' and not 'const' in f and own.endswith('Util'): k,n='z',0
        else: k,n='s',0
        out[own+'.'+f]=(k,n)
with open(OUT,'w',newline='\n') as o:
    o.write('/* made by dev/heroauto.py: what an engine function answers when nothing better is written (s = the object itself, z = 0, n = nothing, v = an empty value of n bytes) */\nstatic const struct { const char *name; char k; short n; } hero_auto[] = {\n')
    for f,(k,n) in sorted(out.items()): o.write('{"%s",\'%s\',%d},\n'%(f,k,n))
    o.write('{0}};\n')
print(len(out)); import collections; print(collections.Counter(k for k,_ in out.values()))
