import sys, os, struct, collections, zstandard, lz4.frame
from concurrent.futures import ThreadPoolExecutor
def head(p):
    b = open(p, 'rb').read(1 << 17); m = b[4:8]
    try:
        if b[:4] == b'FRES': h = b[:64]
        elif m == b'\x28\xb5\x2f\xfd': h = zstandard.ZstdDecompressor().decompressobj().decompress(b[4:])[:64] if len(b) < 1 << 17 else zstandard.ZstdDecompressor().stream_reader(open(p, 'rb').read()[4:]).read(64)
        elif m == b'\x04\x22\x4d\x18': h = lz4.frame.LZ4FrameDecompressor().decompress(b[4:], max_length=64)
        else: return p, 'packing ' + m.hex()
    except Exception as e: return p, type(e).__name__
    return p, '%08x' % struct.unpack_from('<I', h, 8)[0] if h[:4] == b'FRES' else 'magic %r' % h[:4]
for name, root in (('DELUXE', r'C:\Games\KirbyRedream\build\dump\romfs\gfx'), ('STAR ALLIES', r'C:\Games\StarAllies\dump\romfs\gfx')):
    fs = [os.path.join(d, f) for d, _, n in os.walk(root) for f in n if '.bfres' in f]
    with ThreadPoolExecutor(6) as ex: r = list(ex.map(head, fs))
    c = collections.Counter(v for _, v in r); print(name, len(fs), dict(c))
    for v, n in c.items():
        if n < 400: print('   ', v, [p[len(root) + 1:] for p, x in r if x == v][:8])
