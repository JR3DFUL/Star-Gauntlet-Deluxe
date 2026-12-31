import re,struct
T=[(int(a,16),int(b,16),c) for a,b,c in re.findall(r'\{0x([0-9a-f]+)ull, 0x([0-9a-f]+)ull, MXOP_(\w+)\}',open(r'E:\Github\Star-Gauntlet-Deluxe\runtime\mx_ops.h').read())]
C={}
def op(w):
    k=w>>48
    if k not in C: C[k]=next((c for a,b,c in T if w&a==b),'?') if all((a&0xffffffffffff)==0 for a,b,c in T) else None
    return C[k] if C[k] is not None else next((c for a,b,c in T if w&a==b),'?')
def ins(code,start=0x80,end=None):
    """(offset, word, name) of every instruction; every fourth word holds the scheduling"""
    for o in range(start,(end or len(code))-7,8):
        if (o-start)%32: w,=struct.unpack_from('<Q',code,o); yield o,w,op(w)
