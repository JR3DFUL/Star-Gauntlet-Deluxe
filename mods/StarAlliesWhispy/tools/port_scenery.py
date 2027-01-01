"""Ports Star Allies scenery (ground pieces, props, backgrounds) to Deluxe's model format 9.1.0: geometry, materials, textures and shaders stay
Star Allies' own. Shapes must be rigid (they are). Input and output are game data: keep them on this PC, never commit them.

    target = [(model name, [bone, ...], [shape, ...]), ...]
    bone   = (name, parent name or None, flags, 10 floats: scale 3, rotation 4, move 3)
    shape  = (Part, shape index, bone name)
"""
import struct

import fres
import multi
import port_whispy as pw
from port_whispy import INPUT, DX_BLOCKS, DX_SAMPLERS, PASS, SA_SYMBOL, SEE, Img, Shader, pointers, relocations

U, P = struct.unpack_from, struct.pack_into
SEEN = ('renderPass', 'blendEnabled', 'colorBlendFunction', 'sourceColorBlendFactor', 'destinationColorBlendFactor', 'channelMask', 'renderOrder', 'depthWriteEnabled', 'depthComparisonFunction')      # a see-through material's own settings


class Archive:
    """A shader archive (FSHA) inside a model file."""
    def __init__(s, d):
        f = d.find(b'FSHA'); s.b = d[f:]; s.new = U('<I', d, 8)[0] >> 16 >= 9; s.size = 0x100 if s.new else 0xe8; s.M = s.q(0x48); s.names = s.dic(s.q(0x50))
    def q(s, p): return U('<Q', s.b, p)[0]
    def st(s, p): return s.b[p + 2:p + 2 + U('<H', s.b, p)[0]].decode()
    def dic(s, p): return [s.st(s.q(p + 8 + 16 * (z + 1) + 8)) for z in range(U('<I', s.b, p + 4)[0])] if p else []
    def record(s, n): return s.M + s.size * s.names.index(n)
    def container(s, r):
        v = s.q(r + (0xa8 if s.new else 0x98)); g = next(p for p in range(v, 0, -0x100) if s.b[p:p + 4] == b'BNSH'); return s.b[g:g + U('<I', s.b, g + 0x1c)[0]]


def archive(dx, template, items):
    """items: [(new shading model name, Star Allies archive, its shading model name, third-target z)] -> bytes"""
    w = Img(dx.b[:0x80]); w.string(''); M = w.room(0x100 * len(items)); late = []; D = dx.record(template); q0, dic0 = dx.q, dx.dic; done = {}
    for i, (nm, sa, old, z3, see) in enumerate(items):
        S = sa.record(old); q1, dic1 = sa.q, sa.dic; m = M + 0x100 * i; w.o[m + 0xb0:m + 0x100] = dx.b[D + 0xb0:D + 0x100]
        key = (id(sa), old, z3, see); PS = SEE if see else PASS
        if key not in done: done[key] = pw.port_shader(sa.container(S), dx.container(D), z3, PS)
        bn, facts = done[key]; w.ptr(m, w.string(nm))
        op = q0(D + 0x18); r = w.put(dx.b[op:op + 0x50]); w.ptr(m + 0x18, r); on = dic0(q0(D + 0x20)); w.ptr(m + 0x20, w.table(on))
        for z in range(2): w.ptr(r + 0x28 * z, w.string(on[z])); w.ptr(r + 0x28 * z + 8, w.table(dic0(q0(op + 0x28 * z + 8))))
        an = dic1(q1(S + 0x30)); at = sa.b[q1(S + 0x28):][:2 * len(an)]; keep = [z for z, x in enumerate(an) if not x.startswith(('inst', 'eftinst'))]
        assert keep == list(range(len(keep))); an = an[:len(keep)]; at = bytes(v for z in keep for v in (at[2 * z], pw.place(an[z]))); w.ptr(m + 0x28, w.put(at)); w.ptr(m + 0x30, w.table([INPUT.get(x, x) for x in an])); loc = {at[2 * z + 1]: z for z in keep}
        sn = [x for x in dic1(q1(S + 0x40)) if x.startswith('albedo')]; sy = [('texture_a' + x[6:], x) for x in sn] + [(b, a) for a, b in DX_SAMPLERS]
        r = w.room(16 * len(sy)); w.ptr(m + 0x38, r); w.ptr(m + 0x40, w.table([x for _, x in sy]))
        for z in range(len(sy)): w.ptr(r + 16 * z, w.string('')); w.o[r + 16 * z + 8] = z
        r = w.put(dx.b[q0(D + 0x58):][:0x100]); w.ptr(m + 0x58, r); w.ptr(m + 0x60, w.table(DX_BLOCKS)); sm = q1(S + 0x48) + 32 * 4
        un = dic1(q1(sm + 8)); ua = w.put(sa.b[q1(sm):][:16 * len(un)]); size = U('<H', sa.b, sm + 26)[0]
        for z in range(len(un)): w.ptr(ua + 16 * z, w.string('')); w.o[ua + 16 * z + 14] = 2
        for z in range(8): w.o[r + 32 * z:r + 32 * z + 24] = bytes(24); w.ptr(r + 32 * z, ua)
        if un: w.ptr(r + 64 + 8, w.table(un))
        dv = q1(sm + 16); w.ptr(r + 64 + 16, w.put(sa.b[dv:dv + size] if dv else bytes(max(size, 16)), 16)); w.o[r + 64 + 24:r + 64 + 32] = sa.b[sm + 24:sm + 32]; w.o[r + 64 + 24] = 2
        w.ptr(m + 0x68, ua); w.ptr(m + 0x70, w.put(dx.b[q0(D + 0x70):][:32])); w.ptr(m + 0x78, w.table(['instance']))
        ks = q0(D + 0x90); w.ptr(m + 0x90, w.put(dx.b[ks:ks + 32])); w.ptr(m + 0x98, 0x38); e = w.string(''); s4 = w.room(32); w.ptr(m + 0xa0, s4)
        for x, L in ((0, [[e, e, w.string(a), e, e, e] for a, _ in sy]), (16, [[w.string(SA_SYMBOL[b]), e, w.string(SA_SYMBOL[b]), e, e, e] for b in DX_BLOCKS]), (24, [[w.string('InstanceArrayBlock'), e, e, e, e, e]])):
            a = w.room(48 * len(L)); w.ptr(s4 + x, a); [w.ptr(a + 48 * z + 8 * y, t) for z, l in enumerate(L) for y, t in enumerate(l)]
        pr = w.room(0x40 * 8); w.ptr(m + 0x88, pr)
        for k in range(8):
            R = facts[PS[k]]; p = pr + 0x40 * k; vs = dict(R[0][2]); six = lambda V, F: struct.pack('<6i', V, -1, F, -1, -1, -1); fs = dict(R[4][2]); vb, fb = dict(R[0][3]), dict(R[4][3])
            w.ptr(p, w.put(b''.join(six(vs.get(a, -1), fs.get(a, -1)) for a, _ in sy))); w.ptr(p + 16, w.put(b''.join(six(vb.get(SA_SYMBOL[b], -1), fb.get(SA_SYMBOL[b], -1)) for b in DX_BLOCKS))); w.ptr(p + 24, w.put(six(0, -1)))
            mask = sum(1 << loc[s] for _, s in R[0][0] if s >= 0); late.append((p + 32, i, k)); w.ptr(p + 40, m); P('<I6H', w.o, p + 48, mask, 0, len(sy), 0, 8, 1, 0)
        P('<I', w.o, m + 0xd8, len(un)); w.o[m + 0xec], w.o[m + 0xed] = len(an), len(sy); late.append((m + 0xa8, i, None)); late.append(bn)
    for x, t in ((0x20, 0x38), (0x48, M), (0x50, w.table([x[0] for x in items])), (0x38, w.string(dx.st(dx.q(0x38)))), (0x40, w.string(''))): w.ptr(x, t)
    c = next(x for x in (0x78, 0x7a) if U('<H', dx.b, x)[0] == len(dx.names)); P('<I', w.o, 0x10, U('<Q', w.o, 0x38)[0] + 2); P('<H', w.o, c, len(items))
    pool = w.put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16); w.ptr(0x28, pool); P('<Q', w.o, 0x30, 0x20); P('<H', w.o, 0x16, 0); cpu = len(w.o); at = [w.put(x, 0x1000) for x in late if isinstance(x, bytes)]
    for x in late:
        if not isinstance(x, bytes): p, i, k = x; w.ptr(p, at[i] + (Shader(w.o[at[i]:]).va + 0x40 * k if k is not None else 0))
    w.room(0, 0x1000); n = len(w.o); w.o += relocations(w.ptrs, [(0, cpu), (at[0], n - at[0])], n); P('<II', w.o, 0x18, n, len(w.o)); return bytes(w.o)


def textures(dx, sources):
    """One texture container with the named textures. sources: [(Star Allies container bytes, set of names)]"""
    w = Img(dx[:0x198]); L = []; w.o[0x28:0x48] = bytes(32)
    for b, want in sources:
        q = lambda o: U('<Q', b, o)[0]; a = q(0x28); st = lambda p: b[p + 2:p + 2 + U('<H', b, p)[0]].decode()
        L += [(b, q(a + 8 * i), n) for i in range(U('<I', b, 0x24)[0]) for n in [st(q(q(a + 8 * i) + 0x60))] if n in want]
    assert len({x[2] for x in L}) == len(L) == sum(len(x[1]) for x in sources), 'textures missing or double'
    arr = w.room(8 * len(L)); w.ptr(0x28, arr); w.ptr(0x38, w.table([x[2] for x in L])); w.ptr(0x40, 0x58); data = bytearray(16); mips = []
    for i, (b, r, n) in enumerate(L):
        q = lambda o: U('<Q', b, o)[0]; mt = q(r + 0x70); nm = U('<H', b, r + 0x16)[0]; size, al = U('<II', b, r + 0x50); p = w.put(b[r:r + 0xa0], 16); w.ptr(arr + 8 * i, p); P('<Q', w.o, p + 0x78, 0); P('<Q', w.o, p + 0x90, 0)
        t = w.room(8 * nm); first = q(mt); data += bytes(-(len(data) - 16) % max(al, 0x200)); at = len(data); data += b[first:first + size]
        for k in range(nm): mips.append((t + 8 * k, at + q(mt + 8 * k) - first))
        for o, x in ((0x60, w.string(n)), (0x68, 0x20), (0x70, t), (0x80, w.room(0x100, 16)), (0x88, w.room(0x100, 16))): w.ptr(p + o, x)
        P('<II', w.o, p + 4, 0, 0x2f0)
    name = w.string('Data'); P('<I', w.o, 0x10, name + 2); P('<H', w.o, 0x16, 0); P('<I', w.o, 0x24, len(L)); cpu = len(w.o); w.o += bytes((-cpu - 16) % 0x1000); D = len(w.o); data += bytes(-(len(data) - 16) % 0x1000)
    P('<4sIQ', data, 0, b'BRTD', 0, len(data)); w.o += data; low = list(w.ptrs); w.ptr(0x30, D); hi = [0x30]
    for t, x in mips: w.ptr(t, D + x); hi.append(t)
    n = len(w.o); e, tab = [], []                              # pointers are listed under the part they point into
    for A, (lo, sz) in ((sorted(low), (0, cpu)), (sorted(hi), (D, n - D))):
        first, i = len(e), 0
        while i < len(A):
            k = 1
            while i + k < len(A) and A[i + k] == A[i] + 8 * k and k < 255: k += 1
            e.append((A[i], k)); i += k
        tab.append((lo, sz, first, len(e) - first))
    w.o += struct.pack('<4sIII', b'_RLT', n, 2, 0) + b''.join(struct.pack('<QIIII', 0, *x) for x in tab) + b''.join(struct.pack('<IHBB', x, 1, k, 0) for x, k in e); P('<II', w.o, 0x18, n, len(w.o)); return bytes(w.o)


def pictures(b):
    """the names of all pictures in a container"""
    q = lambda o: U('<Q', b, o)[0]; return [b[p + 2:p + 2 + U('<H', b, p)[0]].decode() for i in range(U('<I', b, 0x24)[0]) for p in [q(q(q(0x28) + 8 * i) + 0x60)]]


def own_pictures(tex):
    """The picture sources without repeats: a picture of the same name in two files must be the same picture, and is taken once."""
    import texs
    seen, L = {}, []
    for key, (b, want) in tex.items():
        if not want: continue
        have = {t['name']: b[t['data']:t['data'] + t['size']] for t in texs.tex(b)}
        for n in want: assert seen.get(n, have[n]) == have[n], 'two different pictures named ' + n
        L.append((b, want - set(seen))); seen.update({n: have[n] for n in want})
    return [x for x in L if x[1]]


def infos(f, d, p, n):
    """render settings -> {name: values}, type"""
    out = {}
    for z in range(n):
        a, b, c = U('<QQQ', d, p + 24 * z); k, ty = c & 0xffff, c >> 16 & 255; out[f.str(a)] = (ty, [f.str(f.q(b + 8 * y)) for y in range(k)] if ty == 2 else list(U('<%d%s' % (k, 'i' if ty == 0 else 'f'), d, b)))
    return out


def skeletal(w, sources):
    """every skeletal animation of [Star Allies file, ...] into the file being written: (records, names). Every curve goes over unchanged (as port_motion.py does it)"""
    from port_motion import curve_bytes
    o = w.o; L = []; shared = {}
    for sad in sources:
        g = fres.F(sad); L += [(nm, sad, g, g.q(0x38) + 0x60 * i) for i, nm in enumerate(g.dic(g.q(0x40)))]
    if not L: return 0, []
    sk = w.room(0x50 * len(L))
    def data(sad, p, n):
        k = (id(sad), p, n)
        if k not in shared: shared[k] = w.put(sad[p:p + n])
        return shared[k]
    for i, (nm, sad, g, s) in enumerate(L):
        sq = g.q; t = sk + 0x50 * i; assert sad[s:s + 4] == b'FSKA'; frames, curves, baked = U('<3I', sad, s + 0x4c); nb = U('<H', sad, s + 0x58)[0]
        P('<4sI', o, t, b'FSKA', U('<I', sad, s + 0x48)[0]); w.ptr(t + 8, w.string(nm)); w.ptr(t + 0x10, w.string('')); w.ptr(t + 0x20, w.put(sad[sq(s + 0x28):][:2 * nb])); ba = w.room(0x38 * nb); w.ptr(t + 0x28, ba)
        P('<IIIH', o, t + 0x40, frames, curves, baked, nb); sb = sq(s + 0x30); total = 0
        for b in range(nb):
            r, z = sb + 0x28 * b, ba + 0x38 * b; w.ptr(z, w.string(g.str(sq(r)))); flags, info = U('<QQ', sad, r + 0x18); P('<QQ', o, z + 0x28, flags, info); nc = flags >> 48 & 0xff; w.ptr(z + 0x10, data(sad, sq(r + 16), 0x28))
            if not nc: assert not sq(r + 8); continue
            cu = w.room(0x30 * nc); w.ptr(z + 8, cu); total += nc
            for c in range(nc): cs = sq(r + 8) + 0x30 * c; a, k = curve_bytes(sad, cs); o[cu + 0x30 * c + 16:cu + 0x30 * c + 48] = sad[cs + 16:cs + 48]; w.ptr(cu + 0x30 * c, data(sad, sq(cs), a)); w.ptr(cu + 0x30 * c + 8, data(sad, sq(cs + 8), k))
        assert total == curves, (nm, total, curves)
    return sk, [x[0] for x in L]


def build(dxd, target, opaque, z3=1.0, facts=None, moves=(), other={}, anims=(), turns=()):
    """dxd: a Deluxe scenery file for the engine-side records; opaque: (model, material) of a plain material in it.
    anims: port_moves.py. A shape may have a fourth value: its material is then one of its own of that name.
    turns: [(name, Star Allies file, its name)], material animations that exchange pictures (faces.py). Deluxe looks for those pictures ("<number of the shader>.<two digits>") in the file the animation is in
    (8856e4: no picture list there, and the game ends), so they stand beside the model as in Star Allies, with every picture they can name, not only the first one, which the material itself has.
    other: {model name: (render settings to replace, (picture container, picture name, sampler record) or None)}"""
    df, DM = multi.parts(dxd); tm = DM[opaque[0]]; D = tm.ma + 0xa8 * tm.mats.index(opaque[1]); q = df.q; A0 = Archive(dxd); w = Img(dxd[:0xf0]); o = w.o; o[0x20:0xd8] = bytes(0xb8); o[0xe0:0xf0] = bytes(16)
    room, ptr, string, table, put = w.room, w.ptr, w.string, w.table, w.put; string(''); N = len(target); mo = room(0x78 * N); info = room(0x20); ext = room(0x20); SA = {}
    index, vertex, pool, items, tex = bytearray(), bytearray(), [], [], {}; di = infos(df, dxd, q(D + 0x10), U('<H', dxd, D + 0x9a)[0]); keep_ = {}
    for mi, (mname, bones, shapes) in enumerate(target):
        m = mo + 0x78 * mi; at = {b[0]: i for i, b in enumerate(bones)}; assert len(at) == len(bones) and shapes, mname; o[m:m + 8] = dxd[tm.mo:tm.mo + 8]
        ks = room(0x40); P('<4sI', o, ks, b'FSKL', U('<I', dxd, tm.sk + 4)[0]); bo = room(96 * len(bones))
        for i, (n, par, fl, srt) in enumerate(bones):
            ptr(bo + 96 * i, string(n)); sp_ = shapes[0][0]; z = U('<H', sp_.d, sp_.bo + 96 * sp_.bones.index(n) + 0x30)[0] if fl & 0x70000 and n in sp_.bones else 0xffff      # whose turn to the camera a bone shares: without it the game stops at a bone that only follows another
            P('<4hHHI10f', o, bo + 96 * i + 0x28, i, at[par] if par else -1, -1, -1, at.get(sp_.bones[z], 0xffff) if z < len(sp_.bones) else 0xffff, 0, fl, *srt)
        ptr(ks + 8, table([b[0] for b in bones])); ptr(ks + 0x10, bo); P('<HHH', o, ks + 0x38, len(bones), 0, 0)
        mats, names = [], []; K = len(shapes); vt, sh = room(0x58 * K), room(0x60 * K); multi_src = len({id(s[0]) for s in shapes}) > 1
        for i, (sp, si, bone, *own) in enumerate(shapes):
            x = sp.shape(si); sad = sp.d; sq = sp.f.q; key = (own[0] if own else sp.name + '_' if multi_src else '') + sp.mats[x['mat']]
            if key not in [k for k, _, _ in mats]: mats.append((key, sp, x['mat']))
            mat = [k for k, _, _ in mats].index(key); nm = bone + '_%d__' % i + key; names.append(nm); s8, v8 = sp.sh + 0x70 * si, sp.vt + 0x60 * x_vtx(sp, si); v, h = vt + 0x58 * i, sh + 0x60 * i; assert x['skin'] == 0
            nb = len(x['sizes']); ar = room(16 * len(x['attrs']))
            for j, a in enumerate(x['attrs']): ptr(ar + 16 * j, string(a[0])); P('<IHBB', o, ar + 16 * j + 8, a[1], a[3], a[4], a[5])
            base = sp.pool + int(x['bufoff'], 16); vertex += bytes(-len(vertex) % 8); vo = len(vertex); vertex += sad[base:base + sum((z + 7) // 8 * 8 for z in x['sizes'])]
            P('<4s', o, v, b'FVTX'); bs, st = room(16 * nb), room(16 * nb); [P('<I', o, bs + 16 * j, z) for j, z in enumerate(x['sizes'])]; [P('<I', o, st + 16 * j, z) for j, z in enumerate(x['strides'])]
            for a, t in ((8, ar), (0x10, table([a[0] for a in x['attrs']])), (0x20, room(0x48 * nb)), (0x28, room(8 * nb)), (0x30, bs), (0x38, st)): ptr(v + a, t)
            pool += [v + 0x18, (v + 0x48, vo)]; P('<BBHIHH', o, v + 0x4c, len(x['attrs']), nb, i, x['vc'], 0, 8)
            fo, prim, fmt, cnt, first = x['mesh']; assert (prim, fmt, first) == (3, 1, 0); index += bytes(-len(index) % 8); io = len(index); index += sad[sp.pool + int(fo, 16):][:2 * cnt]
            sm = sq(s8 + 0x20); nsub = U('<H', sad, sm + 0x34)[0]; me = room(0x38); isz = room(16); P('<I', o, isz, 2 * cnt)
            for a, t in ((0, put(sad[sq(sm):sq(sm) + 8 * nsub])), (0x10, room(0x48)), (0x18, isz)): ptr(me + a, t)
            pool.append(me + 8); P('<6I', o, me + 0x20, io, prim, fmt, cnt, 0, nsub); bb, ra = sq(s8 + 0x40), sq(s8 + 0x48); P('<4sI', o, h, b'FSHP', U('<I', sad, s8 + 0x58)[0])
            for a, t in ((8, string(nm)), (0x10, v), (0x18, me), (0x38, put(sad[bb:bb + 24 * (nsub + 1)])), (0x40, put(sad[ra:ra + 4]))): ptr(h + a, t)
            P('<5HBB', o, h + 0x50, i, mat, at[bone], i, 0, 0, 1)
        ma = room(0xa8 * len(mats))
        for i, (key, sp, z0) in enumerate(mats):
            sad, sf = sp.d, sp.f; sq, ss = sf.q, sf.str; S, r0 = sp.ma + 0xb8 * z0, ma + 0xa8 * i; old = sp.name + '_' + sp.mats[z0]; new = mname + '_' + key
            if id(sad) not in SA: SA[id(sad)] = Archive(sad); b = sad.find(b'BNTX'); tex[id(sad)] = (sad[b:b + U('<I', sad, b + 0x1c)[0]], set())
            nt = sad[S + 0xa9]; assert sad[S + 0xa8] == nt; P('<4sI', o, r0, *U('<4sI', dxd, D)); ptr(r0 + 8, string(key))
            si_ = infos(sf, sad, sq(S + 0x18), U('<H', sad, S + 0xa6)[0]); I = dict(di)
            see = si_['renderPass'][1] == ['xlu']; items.append((new, SA[id(sad)], old, z3, see))
            for k in ('displayFace',) + SEEN * see: I[k] = si_[k]
            for k, v in other.get(mname, ({},))[0].items(): I[k] = (I[k][0], v)
            if see and 'IsShadowCastDisable' in I: I['IsShadowCastDisable'] = (I['IsShadowCastDisable'][0], [1])
            r = room(24 * len(I))
            for z, (k, (ty, L)) in enumerate(I.items()): ptr(r + 24 * z, string(k)); P('<Q', o, r + 24 * z + 16, len(L) | ty << 16); ptr(r + 24 * z + 8, w.names(L) if ty == 2 else put(struct.pack('<%d%s' % (len(L), 'i' if ty == 0 else 'f'), *L)))
            ptr(r0 + 0x10, r); ptr(r0 + 0x18, table(list(I))); a8, d8 = sq(S + 0x28), q(D + 0x20); g = room(0x48); ptr(g, string(df.str(q(d8)))); ptr(g + 8, string(new))
            an, sn = sf.dic(sq(a8 + 0x18)), sf.dic(sq(a8 + 0x28)) if nt else []; ptr(g + 0x10, w.names([ss(sq(sq(a8 + 0x10) + 8 * z)) for z in range(len(an))])); ptr(g + 0x18, table(an))
            if sn: ptr(g + 0x20, w.names([ss(sq(sq(a8 + 0x20) + 8 * z)) for z in range(len(sn))])); ptr(g + 0x28, table(sn))
            P('<IBBH', o, g + 0x40, U('<I', dxd, d8 + 0x40)[0], len(an), len(sn), 0); ptr(r0 + 0x20, g)
            if nt:
                T = [ss(sq(sq(S + 0x38) + 8 * z)) for z in range(nt)]; swap = other.get(mname, (0, None))[1]
                if swap: assert nt == 1; T = [swap[1]]; tex[id(swap[0])] = (swap[0], {swap[1]})
                else: tex[id(sad)][1].update(T); tex[id(sad)][1].update(n for n in pictures(tex[id(sad)][0]) for t in T if turns and t.startswith('_TP_') and n[:-2] == t[:-2])
                for a, t in ((0x28, room(8 * nt)), (0x30, w.names(T)), (0x38, room(0x78 * nt)), (0x40, put(swap[2] if swap else sad[sq(S + 0x48):][:32 * nt])), (0x48, table(sf.dic(sq(S + 0x50)))), (0x88, put(dxd[q(D + 0x88):][:8] * nt)), (0x90, put(dxd[q(D + 0x90):][:8] * nt))): ptr(r0 + a, t)
            pn = sf.dic(sq(S + 0x60)) if sq(S + 0x60) else []; pa, size = sq(S + 0x58), U('<H', sad, S + 0xae)[0]
            if pn:
                r = put(sad[pa:pa + 32 * len(pn)])
                for z, x in enumerate(pn): assert ss(sq(pa + 32 * z + 8)) == x; ptr(r + 32 * z + 8, string(x))
                ptr(r0 + 0x50, r); ptr(r0 + 0x58, table(pn))
            if size: ptr(r0 + 0x60, put(sad[sq(S + 0x68):][:size], 16))
            ptr(r0 + 0x78, put(dxd[q(D + 0x78):][:8])); P('<HHBBH', o, r0 + 0x98, i, len(I), nt, nt, len(pn)); P('<HHI', o, r0 + 0xa0, U('<H', dxd, D + 0xa0)[0], size, 0)
        for a, t in ((8, string(mname)), (0x10, string('')), (0x18, ks), (0x20, vt), (0x28, sh), (0x30, table(names)), (0x38, ma), (0x48, table([k for k, _, _ in mats]))): ptr(m + a, t)
        P('<HHH', o, m + 0x68, K, K, len(mats))
    sk_, sn_ = skeletal(w, moves)
    if sn_: ptr(0x58, sk_); ptr(0x60, table(sn_)); P('<H', o, 0xe2, len(sn_))
    if anims: import port_moves; port_moves.write(w, anims)
    if turns: import faces; assert not anims; P('<H', o, 0xe4, faces.into(w, turns))
    for a, t in ((0x20, string('Model')), (0x28, mo), (0x30, table([t[0] for t in target])), (0xb0, info), (0xb8, ext), (0xc0, table(['Data.bfsha', 'Data.bntx'])), (0xd0, put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16))): ptr(a, t)
    P('<IH', o, 0xd8, 0x20, N); P('<H', o, 0xec, 2); cpu = len(o); base = room(0, 0x1000); o += index; o += bytes(-len(o) % 8); vb = len(o) - base; o += vertex; ge = len(o); work = room(0x120, 0x1000); room(0, 0x1000)
    for x in pool:
        if isinstance(x, tuple): P('<I', o, x[0], vb + x[1])
        else: ptr(x, work)
    fsha = archive(A0, opaque[0] + '_' + opaque[1], items); b = dxd.find(b'BNTX'); tx = textures(dxd[b:b + 0x200], own_pictures(tex)); f = put(fsha, 0x1000); t = put(tx, 0x1000); room(0, 0x1000); ptr(0xa8, work)
    P('<II', o, info, U('<I', dxd, q(0xb0))[0], work - base); ptr(info + 8, base); ptr(ext, f); P('<Q', o, ext + 8, len(fsha)); ptr(ext + 16, t); P('<Q', o, ext + 24, len(tx)); n = len(o); P('<I', o, 0x10, U('<Q', o, 0x20)[0] + 2); P('<H', o, 0x16, 0)
    o += relocations(w.ptrs, [(0, cpu), (base, vb), (base + vb, ge - base - vb), (work, 0x120), (f, n - f)], n); P('<II', o, 0x18, n, len(o))
    print('  %d models, %d shapes, %d materials; geometry %d, shaders %d, textures %d bytes (%d pictures)' % (N, sum(len(t[2]) for t in target), len(items), ge - base, len(fsha), len(tx), sum(len(x[1]) for x in tex.values()))); return bytes(o)


def x_vtx(sp, si): return U('<H', sp.d, sp.sh + 0x70 * si + 0x62)[0]
