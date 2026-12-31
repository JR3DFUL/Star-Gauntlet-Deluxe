"""flan.py <arc.cmp> <part of file name> : what a layout animation changes (names, keys), numbers only"""
import sys,struct,re
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from arcs import allfiles
from flyt import cs
U=struct.unpack_from
def show(v):
    print('  head',U('<4sHHIIHH',v,0)); n,=U('<H',v,16); o=U('<H',v,6)[0]
    for i in range(n):
        t,s=U('<4sI',v,o); x=v[o:o+s]
        if t==b'pat1':
            a=U('<HHIIHHB',x,8); print('  pat1',s,'order,groups,name,grps,start,end,child',a,cs(x[U('<I',x,12)[0]:]), [cs(x[a[3]+k*36:]) for k in range(a[1])])
        elif t==b'pai1':
            fr,lp,_,nt,ne,eo=U('<HBBHHI',x,8); tx=[cs(x[20+U('<I',x,20+4*k)[0]:]) for k in range(nt)]
            print('  pai1',s,'frames',fr,'loop',lp,tx)
            for e in U('<%dI'%ne,x,eo):
                nm=cs(x[e:e+28]); nt2,ty=U('<BB',x,e+28); L=[]
                for g in U('<%dI'%nt2,x,e+32):
                    g+=e; m=x[g:g+4]; k=x[g+4]
                    for z in U('<%dI'%k,x,g+8):
                        z+=g; idx,tgt,cv,_,nk,_,ko=U('<BBBBHHI',x,z); K=[]
                        for q in range(nk): K.append(tuple(round(w,2) for w in U('<fff',x,z+ko+12*q)) if cv==2 else U('<fhh',x,z+ko+8*q)[:2] if cv==1 else U('<f',x,z+ko+4*q))
                        L.append((m.decode(),idx,tgt,cv,K))
                print('    ',nm,'mat' if ty else 'pane',L if len(str(L))<900 else str(L)[:900])
        else: print('  ',t,s)
        o+=s
if __name__=='__main__':
    for k,v in allfiles(sys.argv[1]).items():
        if k.endswith('.bflan') and re.search(sys.argv[2],k): print(k); show(v)
