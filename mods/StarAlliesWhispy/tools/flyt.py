"""flyt.py <arc.cmp> <part of file name> : what a layout file holds (panes, pictures, words' style, groups), numbers only"""
import sys,struct,re
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from arcs import allfiles
U=struct.unpack_from
cs=lambda b:b.split(b'\0')[0].decode('latin1')
def secs(v):
    n,=U('<H',v,16); o=U('<H',v,6)[0]; R=[]
    for i in range(n):
        s,=U('<I',v,o+4); R.append((v[o:o+4].decode('latin1'),o,s)); o+=s
    return R
def show(v):
    print('  head',U('<4sHHIIHH',v,0)); d=0
    for t,o,s in secs(v):
        x=v[o:o+s]; a=''
        if t in('pan1','pic1','txt1','wnd1','bnd1','prt1','ali1','scr1'):
            fl,ori,al,mg=U('<4B',x,8); a='%s fl%x or%x a%d xyz%s r%s s%s wh%s'%(cs(x[12:36]),fl,ori,al,[round(q,2) for q in U('<3f',x,44)],[round(q,2) for q in U('<3f',x,56)],[round(q,3) for q in U('<2f',x,68)],[round(q,2) for q in U('<2f',x,76)])
            if t=='pic1': a+=' col%s mat%d tc%d'%(x[84:100].hex(),*U('<HB',x,100))
            if t=='txt1': a+=' len%s mat%d font%d ali%d'%(U('<2H',x,84),*U('<HHB',x,88))
            if t=='prt1': a+=' parts %s'%re.findall(rb'[\w]{4,}',x[84:])[:6]
        elif t in('txl1','fnl1'): n,=U('<I',x,8); a=str([cs(x[12+U('<I',x,12+4*i)[0]:]) for i in range(n)])
        elif t=='mat1': n,=U('<I',x,8); a=str([cs(x[U('<I',x,12+4*i)[0]:][:28]) for i in range(n)])
        elif t=='lyt1': a=str(U('<4B',x,8))+str(U('<4f',x,12))+cs(x[28:])
        elif t=='grp1': n,=U('<H',x,12+33-0) if 0 else (0,); a=str(re.findall(rb'[\w]{2,}',x[8:]))
        elif t in('pas1',): d+=1
        elif t=='pae1': d-=1
        if t in('pas1','pae1','grs1','gre1'): continue
        print('  '*(d+1),t,s,a)
if __name__=='__main__':
    for k,v in allfiles(sys.argv[1]).items():
        if k.endswith('.bflyt') and sys.argv[2] in k: print(k); show(v)
