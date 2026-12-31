"""dx_fn.py <hex> ... : the whole function around an address of the Deluxe program, short: strings shown, saves/restores left out"""
import sys, struct, re; sys.path.insert(0, r'C:\Games\DreamLand1\tools'); from dx_dis import dis
f = open(r'C:\Games\KirbyRedream\build\binaries\1.0.0\main.elf', 'rb').read(); w = lambda a: struct.unpack_from('<I', f, a + 0x1000)[0]
def bounds(a):
    s = a
    while not (w(s - 4) in (0xd65f03c0, 0) or (w(s - 4) >> 26 == 5 and (w(s) & 0xffc07fff in (0xa9807bfd,) or w(s) & 0xff8003ff == 0xd10003ff))): s -= 4
    e = a
    while w(e) != 0xd65f03c0: e += 4
    return s, e + 4
def s_at(a):
    b = f[a + 0x1000:a + 0x1000 + 60].split(b'\0')[0]; return b.decode('latin1') if len(b) > 3 and all(31 < c < 127 for c in b) else ''
for a in sys.argv[1:]:
    lo, hi = bounds(int(a, 16)) if '-' not in a else [int(x, 16) for x in a.split('-')]; page = {}; o = []
    for ad, op, x in dis('dx', lo, hi):
        if op in ('stp', 'ldp') and 'sp' in x: continue
        if op == 'adrp': r, p = x.split(', @'); page[r] = int(p, 16); continue
        m = re.match(r'(\w+), (\w+), #(\d+)$', x)
        if op == 'add' and m and m[2] in page: t = page[m[2]] + int(m[3]); o.append('%x %s=%x%s' % (ad, m[1], t, ' "%s"' % s_at(t) if s_at(t) else '')); continue
        m = re.match(r'(\w+), \[(\w+), #(\d+)\]$', x)
        if op.startswith('ldr') and m and m[2] in page and page[m[2]]: o.append('%x %s=[%x]' % (ad, m[1], page[m[2]] + int(m[3]))); page.pop(m[1], 0); continue
        o.append('%x %s %s' % (ad, op, x))
    print('== %x-%x' % (lo, hi)); print('; '.join(o))
