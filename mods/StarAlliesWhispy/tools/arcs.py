"""arcs.py <arc.cmp> ... : lists a layout archive (names, sizes, first letters); sub-archives too"""
import sys,struct
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from lytfont import files
import zstandard,lz4.frame
def raw(p):
    r=open(p,'rb').read()
    i=r.find(b'\x04\x22\x4d\x18',0,64)
    if i>=0: return lz4.frame.LZ4FrameDecompressor().decompress(r[i:])
    i=r.find(b'\x28\xb5\x2f\xfd'); return zstandard.ZstdDecompressor().decompressobj().decompress(r[i:])
def allfiles(p):
    F=files(raw(p)); R=dict(F)
    for k,v in F.items():
        if v[:4]==b'SARC':
            for q,w in files(v).items(): R[k+'/'+q]=w
    return R
if __name__=='__main__':
    for p in sys.argv[1:]:
        print('==',p)
        for k,v in sorted(allfiles(p).items()): print('  %-70s %8d %r'%(k,len(v),v[:4]), hex(struct.unpack_from('<I',v,8)[0]) if v[:4] in(b'FLYT',b'FLAN') else '')
