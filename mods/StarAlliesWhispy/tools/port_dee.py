"""Star Allies' Waddle Dee: all his animations under their own names. python port_dee.py <SA romfs> <DX romfs> <out file>"""
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fres; from port_weapons import motions; from convert_whispy import pack
sa=fres.load(sys.argv[1]+r'\gfx\Common\Hero\Waddledee\Motion.bfres.cmp'); n=[a for a in fres.info(sa)['frames'] if a.startswith('Enemy') or a in('DamageEtc','Damage','Fall','Wait','Walk','Landing','Jump','Death','DeathWait')]
m,l=motions(fres.load(sys.argv[2]+r'\gfx\Step\Chara\WhispyWoods\Motion.bfres.cmp'),[('SA_'+a,sa,a) for a in n]); open(sys.argv[3],'wb').write(pack(m)); print(l)
