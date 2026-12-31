"""Star Allies' Como (the spider only Yggy drops, late in the fight), his thread when it has come loose, and his animations: python port_surface.py port_como.py <SA romfs> <DX romfs> <out romfs>"""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,port_whispy as p; from port_weapons import motions; from convert_whispy import pack
S,D,O=sys.argv[1:4]; H=S+r'\gfx\Common\Hero\Como'; dx=D+r'\gfx\Step\Chara\WhispyWoods'; host=fres.load(dx+r'\Model.bfres.cmp'); mo=fres.load(dx+r'\Motion.bfres.cmp')
def out(f,b): os.makedirs(os.path.dirname(O+f),exist_ok=True); open(O+f,'wb').write(pack(b)); print(f,len(b))
p.SCALE=1.; p.TURN=0.; p.SHIFT=(0.,0.,0.); p.HELPERS=[]; p.SEE_THROUGH={'EyeC'}; p.MATS.update({'BodyC':('WhispyC',.9),'EyeC':('EyeC',.01),'ComoThreadC':('WhispyC',.9)})
p.TEX_FROM=fres.load(S+r'\gfx\Common\Hero\StickEnemy\EnemyStick.bfres.cmp')      # the thread has no texture at all
out(r'\gfx\Step\Chara\StarComo\Model.bfres.cmp',p.port(host,fres.load(H+r'\Model.bfres.cmp')))
out(r'\gfx\Step\Chara\StarComoThread\Model.bfres.cmp',p.port(host,fres.load(H+r'\Thread.bfres.cmp')))
sa=fres.load(H+r'\Motion.bfres.cmp'); n=['EnemyWait','EnemyMove','EnemyMoveRot','EnemyDamage','EnemyDamage2','EnemyDamageEtc','DamageEtc','Damage','Wait','Fall','Landing']
m,l=motions(mo,[('SA_'+a,sa,a) for a in n]); out(r'\gfx\Step\Chara\StarComo\Motion.bfres.cmp',m); print(l)
