"""Star Allies' Parasol Waddle Dee as a player: all his animations and the parasol. python port_hero.py <SA romfs> <DX romfs> <out romfs>"""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,port_whispy as p; from port_weapons import motions; from convert_whispy import pack
S,D,O=sys.argv[1:4]; H=S+r'\gfx\Common\Hero'; dx=D+r'\gfx\Step\Chara\WhispyWoods'; host=fres.load(dx+r'\Model.bfres.cmp'); mo=fres.load(dx+r'\Motion.bfres.cmp')
def out(f,b): os.makedirs(os.path.dirname(O+f),exist_ok=True); open(O+f,'wb').write(b)
p.SCALE=1.; p.TURN=0.; p.SHIFT=(0.,0.,0.); p.HELPERS=[]; p.MATS.update({'ParasolC':('WhispyC',.9),'ParasolSpC':('WhispyC',.9,'Whispy_partsC')})
r=p.port(host,fres.load(H+r'\Kirby\Parasol\Parasol.bfres.cmp')); out(r'\gfx\Step\Chara\StarParasol\Model.bfres.cmp',p.pack(r)); print('parasol',len(r))
for name,src in (('StarWaddledee',H+r'\Waddledee\Motion.bfres.cmp'),('StarParasol',H+r'\Kirby\Parasol\Parasol.bfres.cmp')):
    sa=fres.load(src); m,l=motions(mo,[('SA_'+a,sa,a) for a in fres.info(sa)['frames']]); out(r'\gfx\Step\Chara\%s\Motion.bfres.cmp'%name,pack(m)); print(name,len(l),len(m))
