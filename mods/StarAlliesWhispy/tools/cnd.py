"""Reads and writes the scenery setting files (.cndbin) of both games: sections -> (Deluxe: groups ->) typed values.
read(b, groups) -> {'name', 'type', 'sections': [[name, type, flag, [[group, [[name, type, flag, data]...]]...]]...], 'objects': same}; strings are str."""
import struct
U = struct.unpack_from
FL = ('Float', 'Vec2', 'Vec3', 'Vec4')

def _s(b, o): n, = U('<I', b, o); return b[o + 4:o + 4 + n].decode('ascii')
def _list(b, o): n, = U('<I', b, o); return list(U('<%dI' % n, b, o + 4)) if n else []

def _value(b, o):
    n, t, z, size = U('<4I', b, o); t = _s(b, t)
    return [_s(b, n), t, z, _s(b, o + 16) if t == 'String' else bytes(b[o + 16:o + 16 + size])]

def _sections(b, o, groups):
    out = []
    for p in _list(b, o):
        n, t, z, g = U('<4I', b, p)
        out.append([_s(b, n), _s(b, t), z, [[_s(b, U('<I', b, x)[0]), [_value(b, v) for v in _list(b, U('<I', b, x + 4)[0])]] for x in _list(b, g)] if groups else [[None, [_value(b, v) for v in _list(b, g)]]]])
    return out

def read(b, groups):
    h = U('<8I', b, 0x10); return {'name': _s(b, h[6]), 'type': _s(b, h[7]), 'sections': _sections(b, h[2] and 0 or 0x34, groups), 'objects': _sections(b, h[4], groups)}

def show(v):
    n, t, z, d = v
    return '%s=%s' % (n, ' '.join('%g' % round(x, 4) for x in U('<%df' % (len(d) // 4), d)) if t in FL else repr(d) if t == 'String' else '%s:%s' % (t, d.hex()))

def write(c):
    """Deluxe's form (with groups)"""
    o = bytearray(b'XBIN\x34\x12\x04\x00' + bytes(0x2c)); fix = []
    def u32(v): o.extend(struct.pack('<I', v))
    def text(t): e = t.encode(); o.extend(struct.pack('<I', len(e)) + e + bytes(4 + -len(e) % 4))
    def ref(t): fix.append((len(o), t)); u32(0)
    def lst(items, put):
        a = len(o); u32(len(items)); o.extend(bytes(4 * len(items)))
        for i, x in enumerate(items): struct.pack_into('<I', o, a + 4 + 4 * i, len(o)); put(x)
    def value(v):
        ref(v[0]); ref(v[1]); u32(v[2])
        if v[1] == 'String': u32(0); text(v[3])
        else: u32(len(v[3])); o.extend(v[3])
    def group(g): ref(g[0]); u32(len(o) + 4); lst(g[1], value)
    def section(s): ref(s[0]); ref(s[1]); u32(s[2]); u32(len(o) + 4); lst(s[3], group)
    lst(c['sections'], section); obj = len(o); lst(c['objects'], section); a = len(o); text(c['name']); b = len(o); text(c['type'])
    for p, t in fix:
        struct.pack_into('<I', o, p, len(o)); text(t)
    end = len(o); struct.pack_into('<9I', o, 0x10, end, 0x2774, 0, 0x24, obj, 0, a, b, 0x34); o.extend(b'RLOC' + bytes(8)); last = len(fix[-1][1].encode()); struct.pack_into('<II', o, 8, end - -last % 4, 0xfde9); return bytes(o)
