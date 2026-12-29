"""lostcheck.py <base> <theirs> <ours> <merged> : words that theirs or ours added (or took out) and the merge has not"""
import sys,os,re
from collections import Counter
B,T,U,X=sys.argv[1:5]
def c(d,f):
    p=os.path.join(d,f); return Counter(re.findall(r'[A-Za-z0-9_]+|[^\sA-Za-z0-9_]',open(p,encoding='utf-8').read())) if os.path.exists(p) else Counter()
for f in sorted(x for x in os.listdir(X) if x.endswith(('.c','.h'))):
    b,t,u,x=(c(d,f) for d in (B,T,U,X)); w={}
    for k in set(b)|set(t)|set(u)|set(x):
        want=b[k]+(t[k]-b[k])+(u[k]-b[k])
        if x[k]!=want: w[k]=x[k]-want
    if w: print(f,dict(sorted(w.items(),key=lambda q:-abs(q[1]))[:25]))
