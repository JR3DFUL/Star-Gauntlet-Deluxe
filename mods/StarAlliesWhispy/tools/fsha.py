"""Overview of a shader archive (FSHA) or container (BNSH) in an effect file: names, counts and options. No code."""
import sys, struct, re; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import fx
u16 = lambda b, o: struct.unpack_from('<H', b, o)[0]; u32 = lambda b, o: struct.unpack_from('<I', b, o)[0]; u64 = lambda b, o: struct.unpack_from('<Q', b, o)[0]
def st(b, o): return b[o + 2:o + 2 + u16(b, o)].decode('latin1') if o else ''
def grsn(d):
    for m, p, size, data, cnt in fx.top(d):
        if m == 'GRSN': return d[p + data:p + data + size]
def dic(b, o): return [st(b, u64(b, o + 8 + 16 * (i + 1) + 8)) for i in range(u32(b, o + 4))]
