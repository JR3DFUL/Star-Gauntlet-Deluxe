"""Star Allies effect files (VFXB v22) as Deluxe effect files (VFXB v45), with Star Allies' OWN picture shaders, textures and shapes.
python port_effects.py <his .ptcl.cmp> <DX romfs> <out .ptcl.cmp> [set name ...]      (no names: all sets)
What changes is only where things lie: emitter data and shader constants move to Deluxe's places, the shader container is wrapped
into the archive form Deluxe expects (the archive's head comes from KirbyFighter.ptcl, none of its shaders are used).
Emitters whose movement ran in a compute shader (calculation type 2) run on the CPU path instead (type 0), same fields, same picture shader."""
import sys, os, struct, math, re
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H)
import fx, fxconv, bnsh, rlt, fxshape
from fxops import op
import lz4.frame
def pack(d):
    """as Deluxe packs its effect files: the unpacked size, then an lz4 frame of independent 1 MB blocks (its model files use zstd)"""
    return struct.pack('<I', len(d)) + lz4.frame.compress(d, compression_level=9, block_size=lz4.frame.BLOCKSIZE_MAX1MB, block_linked=False, content_checksum=False, store_size=False)
N = 0xffffffff; U = lambda d, f, o: struct.unpack_from('<' + f, d, o); P = struct.pack_into
SHELL = r'ptcl\Step\Chara\KirbyFighter.ptcl.cmp'; BIG = r'ptcl\Step\Chara\Mahoroa.ptcl.cmp';       # BIG has room for 276 shaders
SHAPES = r'ptcl\Step\Chara\KirbyCommon.ptcl.cmp'; SHAPES_BIG = r'ptcl\Step\Chara\MasterCrown.ptcl.cmp'      # room for 8 shapes, for 19
#
BLOCKS = ('emitter_option', 'View', 'Dynamic', 'Static', 'Field', 'Reserved', 'Plugin')


# ---------------------------------------------------------------- constants a shader reads
def place(bank, o):
    if bank == 9:                                                    # the emitter's own data: moves as fxconv moves it
        if o in (0xd8, 0xdc): return 0xfc if o == 0xd8 else 0xf8
        for a, b, s in fxconv.S:
            if a <= o < b: return o + s
        if o < 0x50: return o
        raise ValueError('emitter data %#x has no place' % o)
    if bank == 8: return o + 0xc0 if o >= 0xc0 else o                # the camera's data: 0xc0 bytes more in front of the second half
    return o
def patch(code, start, n, log):
    for o in range(start, start + n - 7, 8):
        if (o - start) % 32 == 0: continue
        w, = U(code, 'Q', o); nm = op(w)
        if nm == 'LDC':
            b, p, size, idx = w >> 36 & 31, w >> 20 & 0xffff, w >> 48 & 7, w >> 8 & 255; far = b == 9 and idx != 255          # an address made while running: his tables start at 0x120, 0x1b0, 0x3c0, 0x4c0, all in the part that lies 0x20 further
            q = p + 0x20 if far else place(b, p)
            if not far and size == 5 and place(b, p + 4) != q + 4: raise ValueError('pair read across a moved border %#x' % p)
            if b == 9 and idx != 255: log['indexed', hex(p)] = log.get(('indexed', hex(p)), 0) + 1
            w = w & ~(0xffff << 20) | q << 20
        elif 'cbuf' in nm or nm.endswith(('_cr', '_rc')):
            b, p = w >> 34 & 31, (w >> 20 & 0x3fff) * 4; w = w & ~(0x3fff << 20) | place(b, p) // 4 << 20
        else: continue
        P('<Q', code, o, w); log[nm] = log.get(nm, 0) + 1


# ---------------------------------------------------------------- shaders
# Deluxe's engine asks for two of the blocks by other names; under the old ones it finds nothing and the block is never bound
NAMES = {'sysEmitterDynamicUniformBlock': 'NnVfx2EmitterDynamicParam', 'sysViewUniformBlock': 'NnVfx2ViewParam'}
def rename(b, V):
    """the constant blocks of every stage get Deluxe's names: the strings in place (the new ones are shorter), the name trees anew"""
    from convert_whispy import res_dict
    D = {U(b, '5Q', r)[3] for v in V for r in (v['rv'], v['rf']) if r}; D.discard(0); S = set(); n = 0
    def tree_(names): return b''.join(struct.pack('<IHH', k & 0xffffffff, l, r) for k, l, r in res_dict(names))
    for o in sorted(D):
        c, = U(b, 'I', o + 4); old = bnsh.dic(b, o); was = b''.join(b[o + 8 + 16 * i:o + 16 + 16 * i] for i in range(c + 1)); assert tree_(old) == was, 'name tree %#x is built differently' % o
        T = tree_([NAMES.get(m, m) for m in old]); n += 1
        for i in range(c + 1):
            b[o + 8 + 16 * i:o + 16 + 16 * i] = T[8 * i:8 * i + 8]
            if i and old[i - 1] in NAMES: S.add((U(b, 'Q', o + 16 + 16 * i)[0], old[i - 1]))
    for s, m in S:
        w = NAMES[m].encode(); k, = U(b, 'H', s); assert k == len(m) >= len(w) and b[s + 2:s + 2 + k] == m.encode(); b[s:s + 2 + k] = struct.pack('<H', len(w)) + w.ljust(k, b'\0')
    return n
def archive(sa, shell, keep=None):
    """his shader container -> Deluxe archive: program i is his variation i, or keep[i] when only some of them are wanted"""
    b = bytearray(sa); log = {}; V = bnsh.variations(b); done = set()
    for v in V:
        for k in ('vs', 'fs'):
            c, ks, dt, cs = v[k]
            if dt in done: continue
            done.add(dt); patch(b, dt + 0x80, U(b, 'I', c + 0x6f8)[0] - 0x50, log)       # the size counts from the program header at +0x30
    log['names'] = rename(b, V)
    P('<I', b, 8, 0x2010c); q = U(shell, '24Q', 0x80); at = q[21]; assert shell[at:at + 4] == b'BNSH'
    keep = keep or list(range(len(V))); n = min(U(shell, 'H', 0x80 + 160 + 72)[0], (q[18] - q[17]) // 64); assert n >= len(keep), 'the shell has room for %d shaders only' % n
    o = bytearray(shell[:at]); va, = U(b, 'Q', 0x60 + 0x20)
    for i in range(n):
        j = keep[i] if i < len(keep) else keep[0]; p = q[17] + 64 * i; P('<Q', o, p + 32, at + va + 64 * j); t, = U(o, 'Q', p + 16); T = [-1] * 42
        for st, r in ((0, V[j]['rv']), (2, V[j]['rf'])):
            for (kind, nm), s in bnsh.bind(b, r).items():
                if kind == 'cb':
                    m = next(k for k, x in enumerate(BLOCKS) if k and x in nm); T[6 * m + st] = s
        P('<42i', o, t, *T)
    o += b; o += bytes(-len(o) % 0x1000); rl, = U(shell, 'I', 0x18); S, E, _ = rlt.read(shell, rl); S[1][1:3] = [at, len(o) - at]
    r = rlt.write(len(o), S, E); P('<II', o, 0x18, len(o), len(o) + len(r)); return bytes(o) + r, len(keep), log


# ---------------------------------------------------------------- shapes
def shapes(sa, dx):
    """his primitive shapes in Deluxe's model format: they take the place of the first ones of a Deluxe shape file"""
    f, A = fxshape.models(sa); g, B = fxshape.models(dx); assert len(A) <= len(B), 'more shapes (%d) than the container has room for (%d)' % (len(A), len(B)); rl, = U(dx, 'I', 0x18); S, E, _ = rlt.read(dx, rl); L = []
    for i, s in enumerate(S):
        for e in E[s[3]:s[3] + s[4]]: L += [(i, p) for p in rlt.places([e])]
    o = bytearray(dx[:S[0][2]]); new = []; bi = g.q(0xb0); pool0 = g.q(bi + 8); work0 = g.q(0xa8)
    def room(n, al=8): o.extend(bytes(-len(o) % al)); p = len(o); o.extend(bytes(n)); return p
    def ptr(at, to, s=0): P('<Q', o, at, to); new.append((s, at))
    from convert_whispy import res_dict
    strings = {}; empty = g.q(g.q(0x30) + 16)
    def string(n):
        if n not in strings: e = n.encode(); p = room(3 + len(e), 2); P('<H', o, p, len(e)); o[p + 2:p + 2 + len(e)] = e; strings[n] = p
        return strings[n]
    def mkdict(names):
        D = res_dict(names); p = room(8 + 16 * len(D)); P('<II', o, p, 0, len(names))
        for i, (b, l, r) in enumerate(D): P('<IHH', o, p + 8 + 16 * i, b, l, r); ptr(p + 16 + 16 * i, empty if i == 0 else string(names[i - 1]))
        return p
    idx, ver, fix = bytearray(), bytearray(), []; keep = []
    for i, m in enumerate(B):
        x = fxshape.shape(sa, f, A[i]) if i < len(A) else fxshape.shape(dx, g, m); keep.append(x)
    old = {}
    for i, m in enumerate(B):                                        # Deluxe's own (after ours) keep their records, only the buffers move
        x = keep[i]; v, h = m[2], m[3]
        if i >= len(A): continue
        assert x['nb'] == 1 and x['nmesh'] == 1 and x['mesh'][2] == 1
        x['fo'] = len(idx); idx += x['idx']; idx += bytes(-len(idx) % 8); x['vo'] = len(ver); ver += x['bufs'][0]; ver += bytes(-len(ver) % 8)
        n = x['na']; at = room(16 * n)
        for j, a in enumerate(x['attrs']): ptr(at + 16 * j, string(a[0])); P('<HHHBB', o, at + 16 * j + 8, *a[1:])
        rt, up, bs, st = room(0x48), room(8), room(16), room(16); P('<I', o, bs, x['sizes'][0]); P('<I', o, st, x['strides'][0])
        ptr(v + 8, at); ptr(v + 16, mkdict([a[0] for a in x['attrs']])); ptr(v + 32, rt); ptr(v + 40, up); ptr(v + 48, bs); ptr(v + 56, st)
        fix.append((v + 0x48, x['vo'])); P('<BB', o, v + 0x4c, n, 1); P('<I', o, v + 0x50, x['vc'])
        me, bb, rad, sub, ib, isz = room(0x38), room(48), room(8), room(8), room(0x48), room(16); mesh = x['mesh']
        o[bb:bb + 48] = sa[x['bb']:x['bb'] + 48]; o[rad:rad + 4] = sa[x['rad']:x['rad'] + 4]; P('<II', o, sub, 0, mesh[3]); P('<I', o, isz, len(x['idx']))
        ptr(me, sub); fix.append(me + 8); ptr(me + 0x10, ib); ptr(me + 0x18, isz); P('<6I', o, me + 0x20, x['fo'], mesh[1], mesh[2], mesh[3], 0, 1)
        ptr(h + 0x18, me); ptr(h + 0x38, bb); ptr(h + 0x40, rad); o[h + 0x5b] = 1
    cpu = len(o); room(0, 0x1000); pool = len(o); old_pool = dx[pool0:work0]; o += old_pool; o += bytes(-len(o) % 8); shift = len(o) - pool; o += idx; vb = len(o) - pool; o += ver
    end = len(o); room(0, 0x1000); work = len(o); room(S[3][2] or 0x120)
    for i, x in enumerate(keep[:len(A)]): me, = U(o, 'Q', B[i][3] + 0x18); P('<I', o, me + 0x20, shift + x['fo'])
    for t in fix:
        if isinstance(t, tuple): P('<I', o, t[0], vb + t[1])
        else: ptr(t, work, 3)
    P('<I', o, bi + 4, work - pool)
    for s, p in L:                                                   # every pointer into the moved parts of the Deluxe file
        z, = U(o, 'Q', p)
        if (s, p) in new or (3, p) in new or (0, p) in new: continue
        if pool0 <= z < work0 and s in (1, 2): P('<Q', o, p, z - pool0 + pool)
        elif work0 <= z < work0 + S[3][2] and s == 3: P('<Q', o, p, z - work0 + work)
        elif s in (1, 2, 3, 4): raise ValueError('pointer %#x -> %#x' % (p, z))
    nr = len(o); X = sorted(set(L) | set(new)); assert len({p for _, p in X}) == len(X); ent, tab = [], []; mid = pool + min(x['mesh'][0] * 0 + U(dx, 'I', B[-1][2] + 0x48)[0] for x in keep[:1])
    for s, (a, z) in enumerate([(0, cpu), (pool, end - pool), (end, work - end), (work, nr - work), (nr, 0)]):
        Q = [p for t, p in X if t == s]; first = len(ent); i = 0
        while i < len(Q):
            n = 1
            while i + n < len(Q) and Q[i + n] == Q[i] + 8 * n and n < 255: n += 1
            ent.append((Q[i], 1, n, 0)); i += n
        tab.append((0, a, z, first, len(ent) - first))
    o += rlt.write(nr, tab, ent); P('<II', o, 0x18, nr, len(o)); return bytes(o)


# ---------------------------------------------------------------- the smaller parts behind an emitter
ANIM = {'FRND': (18,), 'FRN1': (7,), 'FMAG': (8,), 'FCOV': (8,), 'FPAD': (7,), 'FSPN': (6, 43)}     # word where a key table begins: one more word (third) in Deluxe
SAME = ('EAA0', 'EAA1', 'EAC0', 'EAC1', 'EADV', 'EAER', 'EAPL', 'EAES', 'EAET', 'EAGV', 'EAOV', 'EASL', 'EASS', 'EATR', 'EP01', 'FCLN', 'FCOL')
# CADP names the small model a particle is drawn with; these have another place or name in Deluxe (Leaf.bfres is made by port_fxmodels.py)
MODEL = {b'Step/Effect/EffectPrimitives/NW4F/Leaf/TopL.fmdb': b'Step/Effect/EffectPrimitives/NW4F/Leaf/Leaf01.fmdb', b'Common/ParticlePointLight/NW4F/TopL.fmdb': b'Step/Effect/Common/NW4F/ParticlePointLight/TopL.fmdb'}
SIZE = {'FRND': 212, 'FRN1': 168, 'FMAG': 180, 'FCOV': 172, 'FPAD': 168, 'FSPN': 316, 'CADP': 1040, 'EP03': 108, 'EP04': 76, 'EP02': 84}
def part(m, b):
    if m in SAME: return b
    w = [b[i:i + 4] for i in range(0, len(b), 4)]; z = bytes(4)
    if m in ANIM:
        for a in sorted(ANIM[m], reverse=True): w.insert(a + 2, z)
    elif m == 'CADP':
        for i in range(0, len(w) - 31):                              # names lie in fields of 128 bytes
            t = b''.join(w[i:i + 32]).split(b'\0')[0]
            if t in MODEL: w[i:i + 32] = [MODEL[t].ljust(128, b'\0')[k:k + 4] for k in range(0, 128, 4)]
        w = w[:1] + [z, z] + w[1:]
    elif m == 'EP04': assert w[19] == z; w = w[:19]
    elif m == 'EP02': w = w[:11] + [z, z] + w[11:]                       # the ribbon: Deluxe knows two settings more, 0 in its own files
    elif m == 'EP03': assert not any(map(any, w[27:])), 'EP03'; w = w[:27]      # the super ribbon: the same 27 settings, Star Allies' file has 6 more that are 0 in all of its files
    elif m == 'CSDP': assert not b, 'CSDP'; return struct.pack('<2f', 1, 0)      # numbers for a shader of the game's own: Star Allies' are always empty (17 of 17); Deluxe reads two there, and these are the ones that change nothing (645 of its own 968)
    else: raise ValueError('no rule for the part ' + m)
    r = b''.join(w); r += bytes(max(0, SIZE[m] - len(r))); assert len(r) == SIZE[m], (m, len(r)); return r


# ---------------------------------------------------------------- the file
def sec(m, size, ch, nx, sub, data, cnt, x=0): return struct.pack('<4s6IHH', m.encode(), size, ch, nx, sub, data, 0, cnt, x)
def tree(d, o):
    """[(emitter name, data, parts, children, section)]"""
    R = []
    for m, p, size, ch, nx, sub, data, cnt in fx.sections(d, o):
        assert m == 'EMTR'; a = p + data; S = [(t[0], d[t[1] + t[6]:t[1] + t[6] + (t[2] - t[6] if t[2] > 0x20 else 0)]) for t in fx.sections(d, p + sub)] if sub != N else []
        R.append((fx.cstr(d[a + 16:a + 80]), d[a:a + 2752], S, tree(d, p + ch) if ch != N else []))
    return R
def convert(d, romfs, names=None):
    T = {t[0]: t for t in fx.top(d)}; out = bytearray(d[:0x40]); out[8:16] = bytes.fromhex('00042d00fffe0c40'); info = []; load = lambda f: fx.vfx.load(os.path.join(romfs, f))
    want = [s for s in fx.sets(d) if not names or s[0] in names]; assert not names or len(want) == len(names), set(names) - {s[0] for s in want}
    esta = len(out); out += bytes(0x20)
    places = []
    def emit(L):
        for i, (nm, e, S, C) in enumerate(L):
            p = len(out); a = p + 0x20 + (-(p + 0x20)) % 256; o = fxconv.conv(e, nm); P('<I', o, 0x9b4, N); calc = o[0x7f2]
            if calc == 2: o[0x7f2] = 0; P('<I', o, 0x9b8, N)
            info.append((nm, calc, U(o, 'I', 0x9ac)[0], [s[0] for s in S])); places.append(a + 0x9ac); out.extend(bytes(a - p)); out.extend(o); sub = len(out) - p if S else N
            for j, (m, b) in enumerate(S):
                b = part(m, b); out.extend(sec(m, 0x20 + len(b), N, 0x20 + len(b) if j < len(S) - 1 else N, N, 0x20, 0)); out.extend(b)
            size = len(out) - p; ch = size if C else N
            if C: emit(C)
            out[p:p + 0x20] = sec('EMTR', size, ch, len(out) - p if i < len(L) - 1 else N, sub, a - p, len(C))
    for k, (nm, q, dt, E) in enumerate(want):
        p = len(out); out += bytes(0xd8); P('<I', out, p + 0x20 + 112, U(d, 'I', q + dt + 80)[0]); out[p + 0x30:p + 0x90] = nm.encode()[:95].ljust(96, b'\0'); L = tree(d, q + U(d, 'I', q + 8)[0]); k0 = len(info); emit(L)
        out[p:p + 0x20] = sec('ESET', len(out) - p, 0xd8, len(out) - p if k < len(want) - 1 else N, N, 0x20, len(L)); info[k0:] = [(nm,) + x for x in info[k0:]]
    size = len(out) - esta; out += bytes(-len(out) % 16); out[esta:esta + 0x20] = sec('ESTA', size, 0x20, len(out) - esta, N, 0x20, len(want))
    out += sec('ESFT', 0x990, N, 0x9b0, N, 0x20, 0) + bytes(0x990)
    def block(m, child, body, cnt, last=False, tail=None):
        p = len(out); a = p + 0x20 + len(child) + (-(p + 0x20 + len(child))) % 0x1000; out.extend(bytes(0x20) + child); out.extend(bytes(a - len(out))); out.extend(body); out.extend(bytes(-len(out) % 16))
        out[p:p + 0x20] = sec(m, len(body), 0x20 if child else 0, N if last else len(out) - p, N, a - p, cnt)
    def body(m): _, p, size, data, cnt = T[m]; return d[p + data:p + data + size]
    def child(m): _, p, size, data, cnt = T[m]; q = p + 0x20; return d[q:q + 0x20 + U(d, 'I', q + 4)[0]], cnt
    t = bytearray(body('GRTF')); P('<I', t, 8, 0x40100); c, n = child('GRTF'); block('GRTF', c, bytes(t), n)
    out += sec('PRMA', 0, N, 0x20, N, N, 0) + sec('TRMA', 0, N, 0x20, N, N, 0)
    if T.get('G3PR', (0, 0, 0))[2] == 0: out += sec('G3PR', 0, N, 0x20, N, N, 1)         # no shapes, as Deluxe writes it
    else:
        k = load(SHAPES if len(fxshape.models(body('G3PR'))[1]) <= 8 else SHAPES_BIG); g = next(t for t in fx.top(k) if t[0] == 'G3PR'); fr = shapes(body('G3PR'), k[g[1] + g[3]:g[1] + g[3] + g[2]])
        def ids(b, o):
            e = o + U(b, 'I', o + 20)[0]; R = []
            while True:
                i, nx, ln = U(b, 'QII', e); R.append(b[e:e + 8] + b[e + 12:e + 16 + ln]); e += nx
                if not nx: return R
        mine = ids(d, T['G3PR'][1] + 0x20); r = mine + [x for x in ids(k, g[1] + 0x20)[len(mine):] if x[:8] not in {y[:8] for y in mine}]; own = len(ids(k, g[1] + 0x20)); i = 0
        while len(r) < own: i += 1; r.append(struct.pack('<QI', 0x5A110000 + i, 8) + bytes(8))        # shapes nobody asks for keep an entry
        e = b''.join(x[:8] + struct.pack('<I', len(x) + 4 if j < len(r) - 1 else 0) + x[8:] for j, x in enumerate(r)); block('G3PR', sec('G3NT', len(e), N, 0x20 + len(e), N, 0x20, 0) + e, fr, 1)
    nv = len(bnsh.variations(bytearray(body('GRSN')))); keep = None
    if nv > 276:      # more pictures than Deluxe's largest container has room for: only those of the sets wanted, numbered anew
        keep = sorted({U(out, 'I', p)[0] for p in places}); [P('<I', out, p, keep.index(U(out, 'I', p)[0])) for p in places]; assert keep[-1] < nv
    k = load(SHELL if (len(keep) if keep else nv) <= 125 else BIG); g = next(t for t in fx.top(k) if t[0] == 'GRSN'); arc, ns, log = archive(body('GRSN'), k[g[1] + g[3]:g[1] + g[3] + g[2]], keep); block('GRSN', b'', arc, 0, True)
    P('<I', out, 0x1c, len(out)); return bytes(out), info, ns, log

def groups(path, only=None, limit=270):
    """the sets of a file, so many together as one converted file has room for"""
    d = fx.vfx.load(path); R = [[]]; have = set()
    def nums(L): return {U(e, 'I', 0x914)[0] for _, e, _, _ in L} | {x for *_, C in L for x in nums(C)}
    for nm, q, dt, E in fx.sets(d):
        if only and not re.search(only, nm): continue      # a pattern: only the sets whose name fits
        s = nums(tree(d, q + U(d, 'I', q + 8)[0]))
        if len(have | s) > limit: R.append([]); have = set()
        have |= s; R[-1].append(nm)
    return R

if __name__ == '__main__':
    d = fx.vfx.load(sys.argv[1]); r, info, ns, log = convert(d, sys.argv[2], sys.argv[4:]); os.makedirs(os.path.dirname(sys.argv[3]), exist_ok=True); z = pack(r); open(sys.argv[3], 'wb').write(z)
    print('%s: %d sets, %d emitters, %d shaders, %d bytes, %d packed' % (os.path.basename(sys.argv[3]), len({i[0] for i in info}), len(info), ns, len(r), len(z)))
    print('  constants moved:', {k: v for k, v in log.items() if isinstance(k, tuple) or k in ('LDC', 'FMUL_cbuf', 'FFMA_cr', 'FFMA_rc')}); print('  movement from a compute shader, now on the CPU path:', ', '.join('%s/%s' % i[:2] for i in info if i[2] == 2))
