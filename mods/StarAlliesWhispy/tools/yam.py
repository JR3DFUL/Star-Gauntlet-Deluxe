"""Settings files of the engine (yaml/**.bin): walk(b) lists every value with its byte offset, so single numbers can be changed in place."""
import struct
import sys

U = struct.unpack_from


def text(b, o):
    n, = U('<I', b, o)
    return b[o + 4:o + 4 + n].decode('utf-8', 'replace')


def walk(b, o=None, path=''):
    if o is None:
        at = b.find(b'YAML')
        o = at + 8
    t, = U('<I', b, o)
    if t == 1: yield path, o + 4, 'int', U('<i', b, o + 4)[0]
    elif t == 2: yield path, o + 4, 'float', round(U('<f', b, o + 4)[0], 5)
    elif t == 3: yield path, o + 4, 'bool', U('<I', b, o + 4)[0]
    elif t == 4: yield path, o + 4, 'text', text(b, U('<I', b, o + 4)[0])
    elif t == 5:
        for i in range(U('<I', b, o + 4)[0]):
            k, v = U('<2I', b, o + 8 + 8 * i)
            yield from walk(b, v, path + '/' + text(b, k))
    elif t == 6:
        for i in range(U('<I', b, o + 4)[0]):
            yield from walk(b, U('<I', b, o + 8 + 4 * i)[0], path + '/%d' % i)
    else: yield path, o, 'type %d' % t, None


if __name__ == '__main__':
    b = open(sys.argv[1], 'rb').read()
    for p, o, k, v in walk(b): print('%6x %-60s %-6s %s' % (o, p, k, v))
