"""Star Allies' stick enemy (StickEnemy; only Yggy drops it), his stick, and their animations: python port_surface.py port_stick.py <SA romfs> <DX romfs> <out romfs>"""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,port_whispy as p; from port_weapons import motions; from convert_whispy import pack
S,D,O=sys.argv[1:4]; H=S+r'\gfx\Common\Hero\StickEnemy'; dx=D+r'\gfx\Step\Chara\WhispyWoods'; host=fres.load(dx+r'\Model.bfres.cmp'); mo=fres.load(dx+r'\Motion.bfres.cmp')
def out(f,b): os.makedirs(os.path.dirname(O+f),exist_ok=True); open(O+f,'wb').write(pack(b)); print(f,len(b))
p.SCALE=1.; p.TURN=0.; p.SHIFT=(0.,0.,0.); p.HELPERS=[]; p.SEE_THROUGH={'FaceC'}; p.MATS.update({'BodyC':('WhispyC',.9),'EnemyHatC':('WhispyC',.9,'Whispy_partsC'),'FaceC':('EyeC',.01)})
import mdl; st=fres.load(H+r'\EnemyStick.bfres.cmp'); print('stick', mdl.M(st).mats, mdl.M(st).bones, fres.info(st)['frames'])
p.MATS.update({m:('WhispyC',.9,('WhispyC','Whispy_partsC','LeafOldC')[i]) for i,m in enumerate(mdl.M(st).mats) if m not in p.MATS})
print(mdl.M(fres.load(H+r'\Model.bfres.cmp')).bones)
out(r'\gfx\Step\Chara\StarStick\Model.bfres.cmp',p.port(host,fres.load(H+r'\Model.bfres.cmp'))); out(r'\gfx\Step\Chara\StarStickGear\Model.bfres.cmp',p.port(host,st))
sa=fres.load(H+r'\Motion.bfres.cmp'); n=[a for a in fres.info(sa)['frames'] if a.startswith('Enemy') or a in ('DamageEtc','Damage','Fall','Wait','Walk','Landing','Jump','JumpEnd','Death','DeathWait','LookAround','StandReadyL','StandReadyR','Faint')]
m,l=motions(mo,[('SA_'+a,sa,a) for a in n]); out(r'\gfx\Step\Chara\StarStick\Motion.bfres.cmp',m); print(len(l),'animations')
n=['EnemyStickAttackFrontStart','EnemyStickAttackFront','EnemyStickAttackFrontEnd']      # his own moves of the stick; at all other times it is just held
m,l=motions(mo,[('SA_'+a,st,a) for a in n]); out(r'\gfx\Step\Chara\StarStickGear\Motion.bfres.cmp',m); print('stick',l)
