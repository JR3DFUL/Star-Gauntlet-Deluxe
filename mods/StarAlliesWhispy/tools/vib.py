"""vib.py <Star Allies romfs> <out file> : the shaking of the controllers that the scripts of the fights ask for by name (Hid.Vibration.RequestAllFile, RequestAllYaml)
VIB1, how many, then for each: name (48 bytes), where, how long, 0 = a recorded one (bnvib, the same kind of file in both games) or 1 = one that is described in steps. The steps are the same lists in both games, only that Star
Allies counts its places from the start of the file and Deluxe from the place itself; so that is what is changed here"""
import sys, os, struct
YAML = ('LastBossHeartBeat', 'LastBossShedding', 'MetaKnightRock', 'WhispyApple')


def steps(d):
    d = bytearray(d)
    u = lambda o: struct.unpack_from('<I', d, o)[0]
    assert d[:4] == b'XBIN' and d[20:24] == b'YAML' and u(24) == 2, 'not a list of steps'
    seen = set()

    def turn(o):
        t = u(o)
        if t not in (5, 6) or o in seen:
            return
        seen.add(o)
        for i in range(u(o + 4)):
            for p in (o + 8 + 8 * i, o + 12 + 8 * i) if t == 5 else (o + 8 + 4 * i,):
                q = u(p)
                assert q < len(d)
                if t == 6 or (p - o) % 8 == 4:
                    turn(q)
                struct.pack_into('<i', d, p, q - p)
    turn(28)
    return bytes(d)


def main(romfs, out):
    a, b = os.path.join(romfs, 'hidvib', 'Scn', 'Step'), os.path.join(romfs, 'yaml', 'Scn', 'Step', 'Hid', 'Vibration')
    L = [(n[:-6], open(os.path.join(a, n), 'rb').read(), 0) for n in sorted(os.listdir(a)) if n.endswith('.bnvib')] + [(n, steps(open(os.path.join(b, n + '.bin'), 'rb').read()), 1) for n in YAML]
    at, head, body = 8 + 60 * len(L), b'VIB1' + struct.pack('<I', len(L)), b''
    at += -at % 16
    first = at
    for n, d, k in L:
        assert len(n) < 48
        head += n.encode().ljust(48, b'\0') + struct.pack('<3I', at + len(body), len(d), k)
        body += d + bytes(-len(d) % 16)
    with open(out, 'wb') as f:
        f.write(head.ljust(first, b'\0') + body)
    print('%d shakes, %d bytes' % (len(L), first + len(body)))


main(*sys.argv[1:3])
