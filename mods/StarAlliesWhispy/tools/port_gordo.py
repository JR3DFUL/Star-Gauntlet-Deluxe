"""Star Allies' Gordo (only Yggy drops it), model and animation: python port_gordo.py <SA romfs> <DX romfs> <out romfs>"""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,port_whispy as p; from port_weapons import motions; from convert_whispy import pack
S,D,O=sys.argv[1:4]; host=fres.load(D+r'\gfx\Step\Chara\WhispyWoods\Model.bfres.cmp'); p.SCALE=1.; p.TURN=0.; p.SHIFT=(0.,0.,0.); p.MATS.update({'BodyC':('WhispyC',.9),'NeedleC':('WhispyC',.5,'Whispy_partsC')}); p.HELPERS=[]
sa=fres.load(S+r'\gfx\Step\Enemy\Gordo.bfres.cmp'); F=O+r'\gfx\Step\Chara\StarGordo'; os.makedirs(F,exist_ok=True)
r=p.port(host,sa); open(F+r'\Model.bfres.cmp','wb').write(p.pack(r))
m,l=motions(fres.load(D+r'\gfx\Step\Chara\WhispyWoods\Motion.bfres.cmp'),[('SA_'+a,sa,a) for a in fres.info(sa)['frames']]); open(F+r'\Motion.bfres.cmp','wb').write(pack(m)); print(len(r),l)
