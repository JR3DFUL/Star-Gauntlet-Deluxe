"""Makes the carrier model file: empty models with room for quads, whose vertices the DLL (src_dx/pix.h) writes while the game runs.

    python dx_carrier.py <Deluxe romfs> <output romfs>      -> gfx/Step/Weapon/PixCarrier/Model.bfres.cmp

Own geometry and own pictures; the material settings and the shader come out of the player's own Deluxe file of the star block,
so the output is game data: keep it on this PC, never commit it.

Every model: one bone, S shapes of the same size (only one is shown, the DLL writes into one that has not been on screen for a while).
A vertex is 24 bytes: place 4 half floats, normal 10:10:10:2, tangent and bitangent 4 signed bytes, picture place 2 x 16 bits.
The colour is a place in a picture that holds all 65536 RGB565 colours, one 4x4 block each: u = (high byte + .5) / 256, v = (low byte + .5) / 256.
Behind every shape's radius lies {address of its vertices, address of its indices, room in quads}: that is how the DLL finds them."""
import os
import struct
import sys
H = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [p for p in (os.path.join(H, '..', '..', 'StarAlliesWhispy', 'tools'), r'C:\Games\StarAllies\tools') if os.path.isdir(p)][:1]

import fres
import multi
from convert_whispy import pack
from port_whispy import Img, relocations

U, P = struct.unpack_from, struct.pack_into
# source file, its material, output file, changed material settings. "lit" = the star block's (lit and shadowed like any solid thing); "flat" = the shader of a blade's
# trail, which shows its picture without light or shadow; the trail is see-through and glows, here it covers what is behind it
KINDS = {'lit': (r'\gfx\Step\Gimmick\BlockStar\BlockStar.bfres.cmp', 'BlockStarC', r'\gfx\Step\Weapon\PixCarrier\Model.bfres.cmp', {}),
         'flat': (r'\gfx\Step\Effect\GigantEdge\GigantEdgeAttack.bfres.cmp', 'GigantEdgeEfC', r'\gfx\Step\Weapon\PixFlat\Model.bfres.cmp', {'blendEnabled': 0, 'depthWriteEnabled': 1, 'sourceColorBlendFactor': 'one', 'destinationColorBlendFactor': 'zero'})}
MAGIC = 0x3158495051554144                        # marks the block behind the radius ("DAUQPIX1")
# name, shapes, room in quads, middle and half size of the space it may fill, in pixels
MODELS = [('Fig%02d' % i, 3, 1024, (0, 12, 0), (32, 40, 24)) for i in range(24)] + [('Big%d' % i, 3, 4096, (0, 32, 0), (64, 64, 40)) for i in range(4)] \
    + [('Lev%02d' % i, 2, 4096, (24, -24, 0), (32, 32, 24)) for i in range(12)]


def deswizzled_blocks(blocks_w, blocks_h, bpb, block):
    """block-linear picture of w x h compressed blocks -> (bytes, block height exponent); block(x, y) gives its bytes."""
    e = 4
    while e and blocks_h <= 8 << (e - 1): e -= 1
    bh = 1 << e; pitch = (blocks_w * bpb + 63) // 64; rows = (blocks_h + 8 * bh - 1) // (8 * bh); out = bytearray(pitch * rows * 512 * bh)
    for y in range(blocks_h):
        for x in range(blocks_w):
            X = x * bpb; o = (y // (8 * bh)) * pitch * 512 * bh + (X // 64) * 512 * bh + (y % (8 * bh)) // 8 * 512; a, b = X % 64, y % 8
            o += (a // 32) * 256 + b // 2 * 64 + (a % 32) // 16 * 32 + b % 2 * 16 + a % 16; out[o:o + bpb] = block(x, y)
    return bytes(out), e


def pictures(dx, want):
    """dx: the block star's picture container; want: {name: (w, h, bytes, block height exponent)} for each of its pictures, one level each."""
    q = lambda o: U('<Q', dx, o)[0]; st = lambda p: dx[p + 2:p + 2 + U('<H', dx, p)[0]].decode(); w = Img(dx[:0x198]); w.o[0x28:0x48] = bytes(32); a = q(0x28); L = []
    for i in range(U('<I', dx, 0x24)[0]): r = q(a + 8 * i); L.append((r, st(q(r + 0x60))))
    if len(want) > len(L): L = [(L[0][0], n) for n in want]                           # pictures of our own, each made after the first one
    assert sorted(want) == sorted(n for _, n in L), [n for _, n in L]
    arr = w.room(8 * len(L)); w.ptr(0x28, arr); w.ptr(0x38, w.table([n for _, n in L])); w.ptr(0x40, 0x58); data = bytearray(16); mips = []
    for i, (r, n) in enumerate(L):
        W, H, b, e = want[n][:4]; p = w.put(dx[r:r + 0xa0], 16); w.ptr(arr + 8 * i, p); P('<Q', w.o, p + 0x78, 0); P('<Q', w.o, p + 0x90, 0)
        P('<H', w.o, p + 0x16, 1); P('<II', w.o, p + 0x24, W, H); P('<I', w.o, p + 0x34, U('<I', dx, r + 0x34)[0] & ~7 | e); P('<II', w.o, p + 0x50, len(b), 0x200)
        if len(want[n]) > 4: P('<I', w.o, p + 0x1c, want[n][4])
        if len(want[n]) > 5: w.o[p + 0x58:p + 0x5c] = want[n][5]                       # which of its channels are red, green, blue and cover
        t = w.room(8); data += bytes(-(len(data) - 16) % 0x200); mips.append((t, len(data))); data += b
        for o, x in ((0x60, w.string(n)), (0x68, 0x20), (0x70, t), (0x80, w.room(0x100, 16)), (0x88, w.room(0x100, 16))): w.ptr(p + o, x)
        P('<II', w.o, p + 4, 0, 0x2f0)
    name = w.string('Data'); P('<I', w.o, 0x10, name + 2); P('<H', w.o, 0x16, 0); cpu = len(w.o); w.o += bytes((-cpu - 16) % 0x1000); D = len(w.o); data += bytes(-(len(data) - 16) % 0x1000)
    P('<4sIQ', data, 0, b'BRTD', 0, len(data)); w.o += data; low = list(w.ptrs); w.ptr(0x30, D); hi = [0x30]
    for t, x in mips: w.ptr(t, D + x); hi.append(t)
    n = len(w.o); e, tab = [], []
    for A, (lo, sz) in ((sorted(low), (0, cpu)), (sorted(hi), (D, n - D))):      # pointers are listed under the part they point into
        first, i = len(e), 0
        while i < len(A):
            k = 1
            while i + k < len(A) and A[i + k] == A[i] + 8 * k and k < 255: k += 1
            e.append((A[i], k)); i += k
        tab.append((lo, sz, first, len(e) - first))
    w.o += struct.pack('<4sIII', b'_RLT', n, 2, 0) + b''.join(struct.pack('<QIIII', 0, *x) for x in tab) + b''.join(struct.pack('<IHBB', x, 1, k, 0) for x, k in e); P('<II', w.o, 0x18, n, len(w.o)); return bytes(w.o)


def halves(r, g, b): return struct.pack('<4e', *(min(max(v, 0), 60000) for v in (r, g, b, 1)))


def build(dxd, MAT, change, colour=None, MODELS=MODELS, own=None):
    """own: one entry a model, (its changed material settings, its picture's name, the picture as pictures() wants it): every model has a picture of its own, whose address lies behind the room in quads"""
    f, parts = multi.parts(dxd); q, s = f.q, f.str; hit = [(p, i) for p in parts.values() for i in range(8) if i < U('<H', dxd, p.mo + 0x6c)[0] and s(q(p.ma + 0xa8 * i + 8)) == MAT]; src, im = hit[0]; D = src.ma + 0xa8 * im; w = Img(dxd[:0xf0]); o = w.o; o[0x20:0xd8] = bytes(0xb8); o[0xe0:0xf0] = bytes(16)
    room, ptr, string, table, put = w.room, w.ptr, w.string, w.table, w.put; string(''); N = len(MODELS); mo = room(0x78 * N); info = room(0x20); ext = room(0x20)
    index, vertex, pool, marks, textures = bytearray(), bytearray(), [], [], []; nri = U('<H', dxd, D + 0x9a)[0]; nt = dxd[D + 0x9c]; assert nt == dxd[D + 0x9d]
    big = max(c for _, _, c, _, _ in MODELS); index += b''.join(struct.pack('<6H', *(4 * i + k for k in (0, 1, 2, 0, 2, 3))) for i in range(big))      # one list of indices for all
    T = [s(q(q(D + 0x30) + 8 * z)) for z in range(nt)]; attrs = [('_p0', 0x1505, 0), ('_n0', 0xe02, 8), ('_t0', 0xb02, 12), ('_b0', 0xb02, 16), ('_u0', 0x1201, 20)]; STRIDE = 24
    x0 = src.shape(0); extra = {a[0]: a[5] for a in x0['attrs']}
    def material(r0, mname, mat, change=change, T=T):
        o[r0:r0 + 8] = dxd[D:D + 8]; ptr(r0 + 8, string(mat)); r = room(24 * nri); names = f.dic(q(D + 0x18))
        for z in range(nri):
            a, b, c = U('<QQQ', dxd, q(D + 0x10) + 24 * z); k, ty = c & 0xffff, c >> 16 & 255; ptr(r + 24 * z, string(s(a))); new = change.get(s(a)); P('<Q', o, r + 24 * z + 16, c)
            ptr(r + 24 * z + 8, w.names([s(q(b + 8 * y)) if new is None else new for y in range(k)]) if ty == 2 else put(dxd[b:b + 4 * k] if new is None else struct.pack('<i', new)))
        ptr(r0 + 0x10, r); ptr(r0 + 0x18, table(names)); d8 = q(D + 0x20); g = room(0x48); ptr(g, string(s(q(d8)))); ptr(g + 8, string(s(q(d8 + 8))))      # the archive and the shader in it: the block star's
        an, sn = f.dic(q(d8 + 0x18)), f.dic(q(d8 + 0x28))
        ptr(g + 0x10, w.names([s(q(q(d8 + 0x10) + 8 * z)) for z in range(len(an))])); ptr(g + 0x18, table(an)); ptr(g + 0x20, w.names([s(q(q(d8 + 0x20) + 8 * z)) for z in range(len(sn))])); ptr(g + 0x28, table(sn))
        assert not q(d8 + 0x30) and not q(d8 + 0x38); o[g + 0x40:g + 0x48] = dxd[d8 + 0x40:d8 + 0x48]; ptr(r0 + 0x20, g)
        for a, t in ((0x28, room(8 * nt)), (0x30, w.names(T)), (0x38, room(0x78 * nt)), (0x40, put(dxd[q(D + 0x40):][:32 * nt])), (0x48, table(f.dic(q(D + 0x48)))), (0x78, put(dxd[q(D + 0x78):][:8])), (0x88, put(dxd[q(D + 0x88):][:8 * nt])), (0x90, put(dxd[q(D + 0x90):][:8 * nt]))): ptr(r0 + a, t)
        pn = f.dic(q(D + 0x58)); pa, size = q(D + 0x50), U('<H', dxd, D + 0xa2)[0]; r = put(dxd[pa:pa + 32 * len(pn)])
        for z, x in enumerate(pn): assert s(q(pa + 32 * z + 8)) == x; ptr(r + 32 * z + 8, string(x))
        ptr(r0 + 0x50, r); ptr(r0 + 0x58, table(pn)); ptr(r0 + 0x60, put(dxd[q(D + 0x60):][:size], 16)); o[r0 + 0x98:r0 + 0xa8] = dxd[D + 0x98:D + 0xa8]
    for mi, (mname, ns, cap, mid, half) in enumerate(MODELS):
        m = mo + 0x78 * mi; o[m:m + 8] = dxd[src.mo:src.mo + 8]; ks = room(0x40); o[ks:ks + 8] = dxd[src.sk:src.sk + 8]; bo = room(96); ptr(bo, string('TopL')); o[bo + 0x28:bo + 0x60] = dxd[src.bo + 0x28:src.bo + 0x60]; P('<4hHH', o, bo + 0x28, 0, -1, -1, -1, 0xffff, 0)
        ptr(ks + 8, table(['TopL'])); ptr(ks + 0x10, bo); P('<HHH', o, ks + 0x38, 1, 0, 0); vt, sh = room(0x58 * ns), room(0x60 * ns); names = ['Q%d__%s' % (i, MAT) for i in range(ns)]; radius = sum(x * x for x in half) ** .5 + sum(x * x for x in mid) ** .5
        for i in range(ns):
            v, h = vt + 0x58 * i, sh + 0x60 * i; ar = room(16 * len(attrs))
            for j, (n, fm, off) in enumerate(attrs): ptr(ar + 16 * j, string(n)); P('<IHBB', o, ar + 16 * j + 8, fm, off, 0, extra[n])
            size = 4 * cap * STRIDE; vertex += bytes(-len(vertex) % 0x100); vo = len(vertex); vertex += bytes(size); P('<4s', o, v, b'FVTX'); bs, st = room(16), room(16); P('<I', o, bs, size); P('<I', o, st, STRIDE)
            for a, t in ((8, ar), (0x10, table([a[0] for a in attrs])), (0x20, room(0x48)), (0x28, room(8)), (0x30, bs), (0x38, st)): ptr(v + a, t)
            pool += [v + 0x18, (v + 0x48, vo)]; P('<BBHIHH', o, v + 0x4c, len(attrs), 1, i, 4 * cap, 0, 8)
            me = room(0x38); isz = room(16); P('<I', o, isz, 12 * cap)
            for a, t in ((0, put(struct.pack('<II', 0, 6 * cap))), (0x10, room(0x48)), (0x18, isz)): ptr(me + a, t)
            pool.append(me + 8); P('<6I', o, me + 0x20, 0, 3, 1, 6 * cap, 0, 1); box = struct.pack('<6f', *mid, *half); ra = put(struct.pack('<fIQ', radius, 0, MAGIC) + bytes(40 if own else 24)); P('<Q', o, ra + 32, cap); marks.append((ra + 16, vo)); marks.append((ra + 24, None)); textures.append((ra + 40, mi))
            o[h:h + 8] = dxd[src.sh:src.sh + 8]
            for a, t in ((8, string(names[i])), (0x10, v), (0x18, me), (0x38, put(box * 2)), (0x40, ra)): ptr(h + a, t)
            P('<5HBB', o, h + 0x50, i, 0, 0, i, 0, 0, 1)
        ma = room(0xa8); material(ma, mname, MAT, *((own[mi][0], [own[mi][1]] * nt) if own else ()))
        for a, t in ((8, string(mname)), (0x10, string('')), (0x18, ks), (0x20, vt), (0x28, sh), (0x30, table(names)), (0x38, ma), (0x48, table([MAT]))): ptr(m + a, t)
        P('<HHH', o, m + 0x68, ns, ns, 1)
    for a, t in ((0x20, string('Model')), (0x28, mo), (0x30, table([x[0] for x in MODELS])), (0xb0, info), (0xb8, ext), (0xc0, table(['Data.bfsha', 'Data.bntx'])), (0xd0, put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16))): ptr(a, t)
    P('<IH', o, 0xd8, 0x20, N); P('<H', o, 0xec, 2); cpu = len(o); base = room(0, 0x1000); o += index; o += bytes(-len(o) % 0x100); vb = len(o) - base; o += vertex; ge = len(o); work = room(0x120, 0x1000); room(0, 0x1000)
    for x in pool:
        if isinstance(x, tuple): P('<I', o, x[0], vb + x[1])
        else: ptr(x, work)
    for at, vo in marks: ptr(at, base if vo is None else base + vb + vo)
    h = dxd.find(b'FSHA'); fsha = dxd[h:h + U('<I', dxd, h + 0x1c)[0]]; b = dxd.find(b'BNTX'); old = dxd[b:b + U('<I', dxd, b + 0x1c)[0]]; solid = lambda c: struct.pack('<HHI', c, c, 0); flat = {}
    for n in T if not own else []:
        if colour: flat[n] = (256, 256) + deswizzled_blocks(256, 256, 8, lambda x, y: colour(x << 8 | y)) + (0x1505,)      # one point a colour, 4 half floats
        elif 'BaseColor' in n: flat[n] = (1024, 1024) + deswizzled_blocks(256, 256, 8, lambda x, y: solid(x << 8 | y))
        elif 'MRA' in n: flat[n] = (32, 32) + deswizzled_blocks(8, 8, 8, lambda x, y: solid(0 << 11 | 60 << 5 | 31))      # no metal, rough, no shade of its own
        else: flat[n] = (32, 32) + deswizzled_blocks(8, 8, 16, lambda x, y: bytes(16))
    if own: flat = {n: x for _, n, x in own}
    tx = pictures(old, flat); fp = put(fsha, 0x1000); t = put(tx, 0x1000); room(0, 0x1000); ptr(0xa8, work)
    if own:
        q8 = lambda x: U('<Q', tx, x)[0]; names = {}
        for i in range(len(own)): x = q8(q8(0x28) + 8 * i); k = q8(x + 0x60); names[tx[k + 2:k + 2 + U('<H', tx, k)[0]].decode()] = q8(q8(x + 0x70))
        for at, mi in textures: ptr(at, t + names[own[mi][1]]); P('<II', o, at + 8, *own[mi][2][:2])
    P('<II', o, info, U('<I', dxd, q(0xb0))[0], work - base); ptr(info + 8, base); ptr(ext, fp); P('<Q', o, ext + 8, len(fsha)); ptr(ext + 16, t); P('<Q', o, ext + 24, len(tx)); n = len(o); P('<I', o, 0x10, U('<Q', o, 0x20)[0] + 2); P('<H', o, 0x16, 0)
    o += relocations(w.ptrs, [(0, cpu), (base, vb), (base + vb, ge - base - vb), (work, 0x120), (fp, n - fp)], n); P('<II', o, 0x18, n, len(o))
    print('  carrier: %d models, room for %d quads, %d bytes unpacked (geometry %d)' % (N, sum(a * c for _, a, c, _, _ in MODELS), len(o), ge - base)); return bytes(o)


def level(l, top):
    """brightness of step l of 0..top in the table for measuring"""
    return 0 if not l else 2 ** (-7 + 7.5 * l / top)


def grid(v): return halves(level(v >> 11, 31), level(v >> 5 & 63, 63), level(v & 31, 31))


if __name__ == '__main__':
    DX, O = sys.argv[1:3]
    TAB = open(os.environ.get('DX_TABLE') or os.path.join(H, 'dx_table.bin'), 'rb').read() if sys.argv[3:] != ['measure'] else None      # by dx_table.py: the brightness that looks like colour v
    if TAB: KINDS['flat'] += (lambda v: halves(*U('<3f', TAB, 12 * v)),)
    if sys.argv[3:] == ['measure']: KINDS = {'flat': KINDS['flat'] + (grid,)}      # brightnesses instead of colours, see src_dx/dx_cal.c
    for kind, (SRC, MAT, OUT, change, *colour) in KINDS.items():
        r = build(fres.load(DX + SRC), MAT, change, *colour); os.makedirs(os.path.dirname(O + OUT), exist_ok=True); z = pack(r); open(O + OUT, 'wb').write(z); print('  %s: %s, %d bytes' % (kind, OUT, len(z)))
