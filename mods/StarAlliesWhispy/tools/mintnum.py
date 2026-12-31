"""Number table of a Star Allies script class: python mintnum.py <Star Allies romfs> <class> ..."""
import re
import struct
import sys

U = struct.unpack_from


def find(b, want):
    for m in re.finditer(b'XBIN4\x12', b):
        p = m.start()
        for o in U('<3I', b, p + 16):
            if p + o + 4 < len(b) and U('<I', b, p + o)[0] == len(want) and b[p + o + 4:p + o + 4 + len(want)] == want.encode():
                return p, U('<5I', b, p + 16)


if __name__ == '__main__':
    b = open(sys.argv[1] + r'\mint\Step.bin', 'rb').read()
    for w in sys.argv[2:]:
        r = find(b, w)
        if not r: print(w, 'not here'); continue
        p, h = r; s = p + h[1]; n, = U('<I', b, s)
        print(w, n, [(o, U('<i', b, s + 4 + o)[0] if abs(U('<i', b, s + 4 + o)[0]) < 100000 else round(U('<f', b, s + 4 + o)[0], 3)) for o in range(0, min(n, 200) - 3, 4)])
