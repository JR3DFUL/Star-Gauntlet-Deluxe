"""python port_faces.py <Star Allies romfs> <ported Motion.bfres.cmp> <character> <material's new name>: adds the character's face animations (SA_<name>_tp) to his ported motion file"""
import sys,struct; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,faces; from convert_whispy import pack
S,F,C,N=sys.argv[1:5]; sa=bytes(fres.load(S+r'\gfx\Common\Hero'+'\\'+C+r'\Motion.bfres.cmp')); b=bytes(fres.load(F)); f=fres.F(b); mine=set(f.dic(f.q(0x60)))
if f.q(0x70): sys.exit('has faces already')
names=[n for n in faces.heads(sa)[1] if 'SA_'+n[:-3] in mine or n.startswith('FaceSub')]; w,n=faces.add(b,[('SA_'+x,sa,x) for x in names],{'FaceC':N}); d=faces.finish(w,n,0xe4)
open(F,'wb').write(pack(d)); print(C,n,'of',len(faces.heads(sa)[1]),'face animations;',len(mine),'body animations')
