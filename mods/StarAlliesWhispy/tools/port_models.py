"""Whispy Woods and Waddle Dee exactly as Star Allies has them (size, stance): python port_models.py <SA romfs> <DX romfs> <out romfs>"""
import sys,os; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres,port_whispy as p; from which import W
S,D,O=sys.argv[1:4]; host=fres.load(D+r'\gfx\Step\Chara\WhispyWoods\Model.bfres.cmp'); p.SCALE=1.; p.TURN=0.; p.SHIFT=(0.,0.,0.); p.MATS['FaceLeafC']=('Leaf2C',.7,'LeafOldC')      # Yggy's leaves in the face
def out(f,r): os.makedirs(os.path.dirname(O+f),exist_ok=True); open(O+f,'wb').write(p.pack(r)); print(f,len(r))
out(r'\gfx\Step\Chara\WhispyWoods\Model.bfres.cmp',p.port(host,fres.load(S+'\\gfx\\Step\\Enemy\\Whispywoods\\%s.bfres.cmp'%W['model'])))
p.MATS.update({'BodyC':('WhispyC',.9),'FaceC':('EyeC',.01)}); p.HELPERS=[]; p.SEE_THROUGH={'FaceC'}
out(r'\gfx\Step\Chara\StarWaddledee\Model.bfres.cmp',p.port(host,fres.load(S+r'\gfx\Common\Hero\Waddledee\Model.bfres.cmp')))
