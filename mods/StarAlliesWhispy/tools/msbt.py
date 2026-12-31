"""Game text files (.msbt): read(b) -> {label: raw utf-16 bytes}; replace(b, {label: raw}) -> new file."""
import struct
import sys

U = struct.unpack_from


def sections(b):
    assert b[:8] == b'MsgStdBn' and U('<H', b, 8)[0] == 0xfeff
    o, r = 32, []
    for _ in range(U('<H', b, 14)[0]):
        n, = U('<I', b, o + 4)
        r.append([b[o:o + 4], b[o + 8:o + 16], b[o + 16:o + 16 + n]])
        o += 16 + (n + 15 & ~15)
    return r


def texts(d):
    n, = U('<I', d)
    at = list(U('<%dI' % n, d, 4)) + [len(d)]
    return [d[at[i]:at[i + 1]] for i in range(n)]


def labels(d):
    r = {}
    for i in range(U('<I', d)[0]):
        c, o = U('<2I', d, 4 + 8 * i)
        for _ in range(c):
            n = d[o]
            r[d[o + 1:o + 1 + n].decode()] = U('<I', d, o + 1 + n)[0]
            o += 5 + n
    return r


def read(b):
    s = {x[0]: x[2] for x in sections(b)}
    t = texts(s[b'TXT2'])
    return {k: t[i] for k, i in labels(s[b'LBL1']).items()}


def replace(b, new):
    S = sections(b)
    ix = labels(next(x[2] for x in S if x[0] == b'LBL1'))
    body = b''
    for x in S:
        if x[0] == b'TXT2' and new:
            t = texts(x[2])
            for k, v in new.items():
                t[ix[k]] = v
            o, at = 4 + 4 * len(t), []
            for v in t:
                at.append(o)
                o += len(v)
            x[2] = struct.pack('<I%dI' % len(t), len(t), *at) + b''.join(t)
        body += x[0] + struct.pack('<I', len(x[2])) + x[1] + x[2] + b'\xab' * (-len(x[2]) % 16)
    h = bytearray(b[:32])
    struct.pack_into('<I', h, 18, 32 + len(body))
    return bytes(h) + body


if __name__ == '__main__':
    for k, v in read(open(sys.argv[1], 'rb').read()).items(): print(k, len(v))
