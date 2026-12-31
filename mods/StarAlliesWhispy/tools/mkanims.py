"""mkanims.py <boss folder(s) under gfx/Step/Enemy> : anims_<first>.txt = notes/anims.txt without Whispy's + every motion of those folders"""
import sys,os,glob; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); from tools_anims import rows,G
out=[l for l in open(__import__('places').GEN + '/anims.txt').read().splitlines() if not l.startswith('Step/Enemy/Whispywoods')]; n0=len(out)
for f in sys.argv[2:]:
    for p in sorted(glob.glob(G+('' if f.split('/')[0] in ('Common','DemoExt') else 'Step\\')+f.replace('/','\\')+'\\**\\*.bfres.cmp',recursive=True)):
        r=os.path.relpath(p,G)[:-10].replace('\\','/')
        try: out+=['%s\t%s\t%d\t%d'%x[:4] for x in rows(r)]
        except Exception as e: print('no',r,repr(e)[:80])
open(sys.argv[1],'w',newline='\n').write('\n'.join(out)+'\n'); print(len(out)-n0,'new,',len(out))
