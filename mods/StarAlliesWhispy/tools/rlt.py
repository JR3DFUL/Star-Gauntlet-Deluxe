import struct
def read(b, o):
    m, pos, n, _ = struct.unpack_from('<4sIII', b, o); S = []; E = []; p = o + 16; tot = 0
    for i in range(n): ptr, off, size, idx, cnt = struct.unpack_from('<QIIII', b, p + 24 * i); S.append([ptr, off, size, idx, cnt]); tot += cnt
    p += 24 * n
    for i in range(tot): E.append(list(struct.unpack_from('<IHBB', b, p + 8 * i)))   # position, struct count, offset count, padding count
    return S, E, p + 8 * tot - o
def write(o, S, E):
    r = struct.pack('<4sIII', b'_RLT', o, len(S), 0)
    for s in S: r += struct.pack('<QIIII', *s)
    for e in E: r += struct.pack('<IHBB', *e)
    return r
def places(E):
    for p, sc, oc, pc in E:
        for i in range(sc):
            for j in range(oc): yield p + 8 * j
            p += 8 * (oc + pc)
