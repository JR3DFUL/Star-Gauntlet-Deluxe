"""dupnat.py : original functions that two places of the port answer (the later one wins without a word)"""
import re,glob,os
import sys; D=(sys.argv[1].replace('/','\\')+'\\') if len(sys.argv)>1 else 'C:\\Games\\StarAllies\\fight\\'; src=open(D+'mint_vm.c',encoding='utf-8').read()
m=re.search(r'0x([0-9A-Fa-f]{8})',re.search(r'static void tab[^\n]*(?:\n[^\n]*){0,3}',src).group(0)); poly=int(m.group(1),16)
T=[]
for i in range(256):
    c=i
    for _ in range(8): c=(c>>1)^poly if c&1 else c>>1
    T.append(c)
def h(s):
    c=0xffffffff
    for x in s.encode(): c=T[(c^x)&255]^c>>8
    return c
mac={}; found={}
files=[f for f in glob.glob(D+'*.c')]
for f in files:
    s=open(f,encoding='utf-8').read()
    for m in re.finditer(r'#define (\w+)\((n(?:, k)?)\) *(?:NAT|NONE)\(([^\n]*?)\)(?: *\{[^\n]*)?$',s,re.M): mac[m.group(1)]=m.group(3)
def lit(e,arg):
    e=re.sub(r'\bn\b(?=(?:[^"]*"[^"]*")*[^"]*$)',arg,e); return e
def ev(e,depth=0):
    out=''
    for m in re.finditer(r'"((?:[^"\\]|\\.)*)"|(\w+)\(("[^"]*")\)',e):
        if m.group(1) is not None: out+=m.group(1)
        else:
            q={'SD':'"Scn.Step.Chara.SettingData." n'}.get(m.group(2)) or mac.get(m.group(2))
            if q is None: return None
            out+=ev(lit(q,m.group(3))) or ''
    return out
names=['NAT','NONE']+[k for k in mac]
for f in files:
    s=open(f,encoding='utf-8').read(); s2=re.sub(r'/\*.*?\*/',lambda m:' '*len(m.group(0)),s,flags=re.S)
    for m in re.finditer(r'\b('+'|'.join(names)+r')\(((?:"[^"]*"| |SD\("[^"]*"\)|,\s*\d+)+)\)',s2):
        ls=s2.rfind('\n',0,m.start())+1
        if s2[ls:m.start()].lstrip().startswith('#define'): continue
        e=m.group(2)
        n=ev(e) if m.group(1) in('NAT','NONE') else ev(lit(mac[m.group(1)],re.sub(r',\s*\d+$','',e)))
        if not n: continue
        k=int(n[1:],16) if n[0]=='#' else h(n); found.setdefault(k,[]).append((os.path.basename(f),s2.count('\n',0,m.start())+1,n))
print(len(found),'functions'); print('chkCapture %08x'%h('Scn.Step.CharaUtil.CaptureAttacker.chkCapture(int,Scn.Step.Capture.SlotKind,int,int,const ref Hel.Geo.Aabb3)'))
for k,v in found.items():
    if len(v)>1: print('%08x'%k,v)
