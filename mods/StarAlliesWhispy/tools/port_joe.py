"""Knuckle Joe as a player, from the person's own Star Allies files: model and all his animations. python port_joe.py <SA romfs> <DX romfs> <out romfs>. Output is game data: keep it on this PC."""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,port_whispy as p; from port_weapons import motions; from convert_whispy import pack
S,D,O=sys.argv[1:4]; H=S+r'\gfx\Common\Hero\Knucklejoe'; dx=D+r'\gfx\Step\Chara\WhispyWoods'; host=fres.load(dx+r'\Model.bfres.cmp'); mo=fres.load(dx+r'\Motion.bfres.cmp')
def out(f,b): os.makedirs(os.path.dirname(O+f),exist_ok=True); open(O+f,'wb').write(b); print(f,len(b))
p.SCALE=1.; p.TURN=0.; p.SHIFT=(0.,0.,0.); p.HELPERS=[]; p.MATS.update({'JoeC':('WhispyC',.9),'FaceC':('EyeC',.01)}); p.SEE_THROUGH={'FaceC'}
out(r'\gfx\Step\Chara\StarKnucklejoe\Model.bfres.cmp',p.pack(p.port(host,fres.load(H+r'\Model.bfres.cmp'))))
sa=fres.load(H+r'\Motion.bfres.cmp'); m,l=motions(mo,[('SA_'+a,sa,a) for a in fres.info(sa)['frames']]); out(r'\gfx\Step\Chara\StarKnucklejoe\Motion.bfres.cmp',pack(m)); print(len(l),'animations')
