"""sa_names.py <dump folder of Star Allies (with romfs and exefs)> <out folder> : names.txt = the names behind the numbers in his scripts (needed by the runner), star_natives.txt = the engine's functions by name.
Scripts name things by a check number (CRC-32C) only. His own classes and functions carry their names in the script files; the engine's names stand in the program (exefs/main) as class name and function text."""
import sys, os, re, struct, collections
import lz4.block
import mint
T = []
for i in range(256):
    c = i
    for _ in range(8): c = c >> 1 ^ (0x82f63b78 if c & 1 else 0)
    T.append(c)
def run(c, b):
    for x in b: c = T[(c ^ x) & 255] ^ c >> 8
    return c
def crc(s): return run(0xffffffff, s.encode('latin1'))
def image(p):
    d = open(p, 'rb').read(); U = struct.unpack_from; img = b''; assert d[:4] == b'NSO0', 'not a program file: ' + p; fl = U('<I', d, 0xc)[0]; first = []
    for k in range(3):
        fo, mo, sz = U('<3I', d, 0x10 + 16 * k); cs = U('<I', d, 0x60 + 4 * k)[0]; raw = d[fo:fo + cs]; img = img.ljust(mo, b'\0') + (lz4.block.decompress(raw, uncompressed_size=sz) if fl >> k & 1 else raw[:sz]); first.append((mo, sz))
    return img, first
def own(O):
    H = {}
    for o in O.values():
        for c in o.list(o.cl):
            n = o.str(o.u(c)); H[o.u(c + 4)] = n
            for e in o.list(o.u(c + 8)): H[o.u(e + 4)] = n + '.' + o.str(o.u(e))
            for e in o.list(o.u(c + 12)): H[o.u(e + 4)] = n + '.' + o.str(o.u(e))
    return H
def bare(f): return re.sub(r'^(const )?(const ref |ref )?[\w.<>\[\]]+(?: ref)? (?=\w+\()', '', f)
def natives(img, first):
    """[(class, function text, address)]: a class is registered by code that forms the address of its name, then name + function pairs follow"""
    text, (ro, rn) = first[0][1] & ~3, first[1]; W = struct.unpack_from('<%dI' % (text // 4), img, 0); A = []
    def adr(i):
        w = W[i]; im = ((w >> 5 & 0x7ffff) << 2 | (w >> 29 & 3)); im -= (im >> 20 & 1) << 21; pg = (i * 4 & ~0xfff) + (im << 12); r = w & 31
        for j in range(i + 1, min(i + 14, len(W))):
            v = W[j]
            if (v & 0xffc00000) == 0x91000000 and (v >> 5 & 31) == r: return pg + (v >> 10 & 0xfff)
            if (v & 0x9f00001f) == (0x90000000 | r): return None
    A = [(i, adr(i)) for i, w in enumerate(W) if (w & 0x9f000000) == 0x90000000]; Y = []; cls = ''
    for k, (i, a) in enumerate(A):
        if a is None or not text <= a < ro + rn or img[a - 1]: continue
        e = img.find(b'\0', a); s = img[a:e].decode('latin1') if 0 < e - a < 160 else ''
        if re.match(r'^[A-Z]\w*(\.[A-Za-z0-9]\w*)+$', s) or s == 'Mint.VM': cls = s
        elif cls and '(' in s and s.endswith((')', 'const')) and ' ' in s: Y.append((cls, s, next((q for _, q in A[k + 1:k + 4] if q and q < text), 0)))
    return Y
def names(O, img, Y):
    H = own(O); need = {x for o in O.values() for x in o.xref()} - set(H); got = {}
    for c, s, _ in Y:
        for f in (bare(s), s, bare(s)[:-5] if s.endswith('const') else s):
            h = crc(c + '.' + f)
            if h in need: got.setdefault(h, c + '.' + f)
    direct = len(got); need -= set(got)      # what is left: every class with every function text of the program
    ST = {m[0].decode() for m in re.finditer(rb'[A-Za-z_][ -~]{2,220}', img)}; cls = {x for x in ST if re.fullmatch(r'[A-Z]\w*(\.\w+)*', x)}; F = sorted({bare(x) for x in ST if '(' in x and ')' in x})
    own_ = sorted({k for k in cls if '.' in k or k in ('Math', 'Hel')}); by = collections.defaultdict(list); [by[len(f)].append(f) for f in F]; cur = {k: run(0xffffffff, k.encode() + b'.') for k in own_}
    # the number of "class.function" is that of the class carried on over the function's text: carried on over as many zero bytes, both can be worked out alone
    for k in own_:
        if crc(k) in need: got.setdefault(crc(k), k)
    for L in range(1, max(by) + 1):
        cur = {k: T[c & 255] ^ c >> 8 for k, c in cur.items()}
        if L in by:
            inv = {c: k for k, c in cur.items()}
            for f in by[L]:
                z = run(0, f.encode())
                for n in need:
                    k = inv.get(n ^ z)
                    if k: got.setdefault(n, k + '.' + f)
    H.update(got); return H, need - set(got), direct
if __name__ == '__main__':
    d, out = sys.argv[1:3]; mint.ROOT = os.path.join(d, 'romfs', 'mint'); O = mint.load(('App', 'Default', 'Seq', 'Step')); img, seg = image(os.path.join(d, 'exefs', 'main')); Y = natives(img, seg); H, left, direct = names(O, img, Y)
    open(os.path.join(out, 'names.txt'), 'w', newline='\n', encoding='latin1').write('\n'.join('%08x %s' % x for x in H.items()) + '\n')
    open(os.path.join(out, 'star_natives.txt'), 'w', newline='\n', encoding='latin1').writelines('%08x\t%x\t%s\n' % (crc(c + '.' + s), a, c + '.' + s) for c, s, a in Y)
    print(len(H), 'names,', len(Y), 'engine functions,', direct, 'named directly,', len(left), 'numbers without one')
