"""Ports the Star Allies Whispy Woods model as it is (geometry, materials, textures, shaders) to Deluxe's model format 9.1.0.

    python port_whispy.py <Deluxe Model.bfres.cmp> <Star Allies Model.bfres.cmp> <output Model.bfres.cmp>

From Deluxe: only the container layout, material and shading model names, engine-facing records. The shaders are Star Allies' own;
they get three small additions: the placement matrix comes from Deluxe's instance buffer, the light number from its new place, and
the geometry buffer's third target is written as fractions instead of packed bits.
Input and output are game data: keep them on this PC, never commit them.
"""
import os
import struct
import sys

import fres
import mdl
from convert_whispy import ADJUST, HELPERS, SCALE, SHIFT, TURN, pack, res_dict

U = struct.unpack_from
P = struct.pack_into
# Star Allies material -> (Deluxe material it takes the place of, third-target z value of that Deluxe material)
MATS = {'FaceParts': ('EyeMaskC', 0.01), 'FacePartsMain': ('EyeC', 0.01), 'LeafBig': ('Leaf1C', 0.7), 'LeafSmall': ('Leaf2C', 0.7),
        'LeafStar': ('Leaf3C', 0.7), 'WoodRotation': ('WhispyC', 0.9), 'core': ('Leaf2shadowC', 0.7)}
# a third entry is the name the material gets, where two of one model would take the same Deluxe material's place: the game finds materials AND their shaders by name,
# two of the same name both get the first one's shader (Yggy: the crown drawn with the face leaves' shader wrote not-a-number, which the depth blur and the bloom spread as black blocks)
NEW = lambda m: MATS[m][2] if len(MATS[m]) > 2 else MATS[m][0]
KEEP_SA = ('displayFace', 'depthComparisonFunction', 'stencilReadMask', 'stencilWriteMask')      # render settings of the face taken from Star Allies
KEEP_ALL = ()      # render settings taken from Star Allies for every material (boss_models.py)
PASS = (1, 1, 2, 3, 4, 1, 1, 2)      # Deluxe pass -> Star Allies pass (1 geometry buffer, 2 depth, 3 dotted picture, 4 its lines; 0, lit at once, would only serve the mirror floor of the last fight, which is not drawn yet). Deluxe's drawing by passes takes no place 3 or 4 (table 1328000 + 676)
if os.environ.get('SA_BOSS') in ('void', 'voidex'): PASS = (0,) + PASS[1:]      # the last fight's mirror floor draws the models lit at once
SEE_THROUGH = set()                                          # materials drawn see-through over the finished picture, by Star Allies' name
SEEN = ('displayFace', 'renderPass', 'blendEnabled', 'colorBlendFunction', 'sourceColorBlendFactor', 'destinationColorBlendFactor', 'channelMask', 'renderOrder', 'depthWriteEnabled', 'depthComparisonFunction', 'stencilTestEnabled')
SEE = (0, 3, 2, 1, 4, 0, 1, 2)                               # the same for see-through materials: 0 is Star Allies' own drawing over the finished picture; Deluxe never draws those with 1
DX_BLOCKS = ['shape', 'skeleton', 'material', 'model', 'view', 'light', 'fog', 'sss']
SA_BLOCK = {'shape': 'shape', 'skeleton': 'bone', 'material': 'material', 'model': 'model', 'view': 'view', 'light': 'light', 'fog': 'fog'}
SA_SYMBOL = {'shape': 'Shapes', 'skeleton': 'Bones', 'material': 'Materials', 'model': 'Models', 'view': 'Views', 'light': 'Lights', 'fog': 'Fog', 'sss': 'SssBlock'}
DX_SAMPLERS = [('shadowMapDecoBg', 'SamplerShadowMapDecoBg'), ('shadowMapDecoLand', 'SamplerShadowMapDecoLand'), ('shadowMapChara', 'SamplerShadowMapChara'),
               ('refractionColorBuffer', 'SamplerRefractionColor'), ('refractionDepthBuffer', 'SamplerRefractionDepth'), ('reflection', 'SamplerReflection'),
               ('diffuseEnv', 'SamplerDiffuseEnv'), ('specularEnv', 'SamplerSpecularEnv'), ('solvedFroxel', 'SolvedFroxel')]


class Img:
    """A file being written: bytes, pointers for its relocation table, shared strings, name tables."""
    def __init__(s, start=b''): s.o, s.ptrs, s.strs = bytearray(start), [], {}
    def room(s, n, al=8): s.o.extend(bytes(-len(s.o) % al)); p = len(s.o); s.o.extend(bytes(n)); return p
    def put(s, b, al=8): p = s.room(len(b), al); s.o[p:p + len(b)] = b; return p
    def ptr(s, at, to): P('<Q', s.o, at, to); s.ptrs.append(at)
    def string(s, t):
        if t not in s.strs: e = t.encode(); s.strs[t] = s.put(struct.pack('<H', len(e)) + e + b'\0', 2)
        return s.strs[t]
    def table(s, names):
        N = res_dict(names); p = s.room(8 + 16 * len(N)); P('<II', s.o, p, 0, len(names))
        for i, (b, l, r) in enumerate(N): P('<IHH', s.o, p + 8 + 16 * i, b, l, r); s.ptr(p + 16 + 16 * i, s.string(names[i - 1] if i else ''))
        return p
    def names(s, L):
        p = s.room(8 * len(L))
        for i, t in enumerate(L): s.ptr(p + 8 * i, s.string(t))
        return p


def relocations(ptrs, spans, pos):
    """The _RLT block for pointers (sorted into the spans by position), written at pos."""
    entries, table, A = [], [], sorted(set(ptrs))
    for lo, size in spans:
        L = [p for p in A if lo <= p < lo + size]; first, i = len(entries), 0
        while i < len(L):
            n = 1
            while i + n < len(L) and L[i + n] == L[i] + 8 * n and n < 255: n += 1
            entries.append((L[i], n)); i += n
        table.append((lo, size, first, len(entries) - first))
    assert sum(1 for p in A if any(lo <= p < lo + z for lo, z in spans)) == len(A), 'a pointer lies outside every section'
    return struct.pack('<4sIII', b'_RLT', pos, len(spans), 0) + b''.join(struct.pack('<QIIII', 0, *t) for t in table) + b''.join(struct.pack('<IHBB', p, 1, n, 0) for p, n in entries)


def pointers(d):
    """[(section, position)] of a block's relocation table."""
    r, = U('<I', d, 0x18); n, = U('<I', d, r + 8); e = r + 16 + 24 * n; out = []
    for s in range(n):
        _, _, _, first, cnt = U('<QIIII', d, r + 16 + 24 * s)
        for k in range(first, first + cnt):
            p, sc, oc, pc = U('<IHBB', d, e + 8 * k); out += [(s, p + 8 * (a * (oc + pc) + b)) for a in range(sc) for b in range(oc)]
    return out


# ------------------------------------------------------------------ shader machine code (Maxwell)
SCHED, NOP, EXIT = 0x001F8000FC0007E0, 0x50B0000000070F00, 0xE30000000007000F
PLACED = 'vInstance', 'vEftInst'      # where the model stands, how old the particle is: not from the model's own corners
INPUT = {'tangent': 'tangent0', 'color': 'color0'}          # Deluxe's names of two vertex inputs
# Deluxe gives every vertex input a fixed place by its name (_p0, _n0, _i0, _i1, _w0, _w1, _c0-2, _u0-4, _t0-1: the program's 0x888020)
PLACE = {n: i for i, n in enumerate('position normal index index1 weight weight1 color0 color1 color2 uv0 uv1 uv2 uv3 uv4 tangent0 tangent1'.split())}


def place(name):
    """i_uv0, uv0, color, i_index0 ... -> Deluxe's place."""
    n = name[2:] if name.startswith('i_') else name
    n = {'position0': 'position', 'normal0': 'normal', 'index0': 'index', 'weight0': 'weight'}.get(n, n)
    return PLACE[INPUT.get(n, n)]


def no_particle(code):
    """A material that can also be a particle's reads the particle's age (eftinst0.w, input 15). A model has none (46e3c gives it three rows only): an input that is not bound is 0, 0, 0, 1."""
    code = bytearray(code)
    for p in words(code):
        w, = U('<Q', code, p); a = w >> 20 & 0x3ff
        if w >> 51 == 0xefd8 >> 3 and 0x170 <= a < 0x180: assert w >> 47 & 3 == 0; P('<Q', code, p, imm(w & 255, bits(1.0 if a == 0x17c else 0.0)))
    P('<I', code, 0x1c, U('<I', code, 0x1c)[0] & 0x0FFFFFFF); return code


def move_inputs(code, to):
    """Vertex inputs from their Star Allies places to Deluxe's: every load, and the 4-bit masks in the program header."""
    code = bytearray(code); n = 0
    for p in words(code):
        w, = U('<Q', code, p); a = w >> 20 & 0x3ff
        if w >> 51 == 0xefd8 >> 3 and 0x80 <= a < 0x180:
            assert w >> 8 & 255 == 255, 'an indexed input load'
            b = 0x80 + 16 * to[a - 0x80 >> 4] + (a & 15); P('<Q', code, p, w & ~(0x3ff << 20) | b << 20); n += 1
    m, = U('<Q', code, 0x18); r = 0
    for k in range(16):
        v = m >> 4 * k & 15
        if v: r |= v << 4 * to[k]
    P('<Q', code, 0x18, r); return code, n


mov = lambda rd, rb: 0x5C98078000070000 | rb << 20 | rd
imm = lambda rd, v: 0x010000000007F000 | v << 20 | rd
bits = lambda v: struct.unpack('<I', struct.pack('<f', v))[0]
shl = lambda rd, ra, n: 0x3848000000070000 | n << 20 | ra << 8 | rd
add = lambda rd, ra, rb: 0x5C10000000070000 | rb << 20 | ra << 8 | rd
addi = lambda rd, ra, v: 0x1C00000000070000 | v << 20 | ra << 8 | rd
bfe = lambda rd, ra, at, n: 0x3800000000070000 | (at | n << 8) << 20 | ra << 8 | rd
u2f = lambda rd, rb: 0x5CB8000000070000 | 2 << 10 | 2 << 8 | rb << 20 | rd
fmuli = lambda rd, ra, v: 0x1E00000000070000 | bits(v) << 20 | ra << 8 | rd
bra = lambda at, to: 0xE24000000007000F | (to - at - 8 & 0xffffff) << 20
ldg4 = lambda rd, ra, off: 0xEED0000000070000 | 6 << 48 | 1 << 45 | off << 20 | ra << 8 | rd


def cadd(rd, ra, byte, carry_out=0, carry_in=0): return 0x4C10000000070000 | carry_out << 47 | carry_in << 43 | byte // 4 << 20 | ra << 8 | rd      # + c0[byte]


def words(code): return [p for p in range(0x50, len(code), 8) if (p - 0x50) % 32]


def append(code, ins):
    """Adds instructions (functions of their own address, or words) after the code; returns the address of the first."""
    assert (len(code) - 0x50) % 32 == 0; first = len(code) + 8
    for i in range(0, len(ins), 3):
        code += struct.pack('<Q', SCHED)
        for w in (ins[i:i + 3] + [NOP] * 3)[:3]: code += struct.pack('<Q', w(len(code)) if callable(w) else w)
    return first


def move_light(code, slot):
    """The light number: byte 0x240 of the light block in Star Allies, 0x228 in Deluxe."""
    n = 0
    for p in words(code):
        w, = U('<Q', code, p); top = w >> 56
        if w >> 51 == 0xef90 >> 3 and w >> 36 & 31 == slot and w >> 20 & 0xffff == 0x240 and w >> 8 & 255 == 255: P('<Q', code, p, w & ~(0xffff << 20) | 0x228 << 20); n += 1
        elif (0x48 <= top < 0x50 or top in (0x51, 0x52, 0x53)) and w >> 34 & 31 == slot and w >> 20 & 0x3fff == 0x90: P('<Q', code, p, w & ~(0x3fff << 20) | 0x8a << 20); n += 1
    return n


SAMPLER = {'sDiffuseEnv': 'SamplerDiffuseEnv', 'sSpecularEnv': 'SamplerSpecularEnv', 'samplerRefractionColor': 'SamplerRefractionColor', 'samplerRefractionDepth': 'SamplerRefractionDepth',
           'samplerShadowMapChara': 'SamplerShadowMapChara', 'samplerShadowMapFar': 'SamplerShadowMapDecoBg', 'samplerShadowMapNear': 'SamplerShadowMapDecoLand'}


def forward_light(code, slot, turn=0.0):
    """See-through materials light themselves. The colours and directions of the light block lie where Star Allies has them; the rest is written into the code:
    0x1a0 shadows on: no (Deluxe draws none on see-through things either); 0x1e0/0x210 limits of the sky and ground colour: 90 and -90 degrees in every zone of the
    arena; 0x244 turn of the surroundings picture."""
    half, n = 1.5707963, 0
    for p in words(code):
        w, = U('<Q', code, p); top = w >> 56
        if w >> 51 == 0xef90 >> 3 and w >> 36 & 31 == slot and w >> 20 & 0xffff in (0x1e0, 0x210):
            assert w >> 48 & 7 == 4; P('<Q', code, p, imm(w & 255, bits(half if w >> 20 & 0xffff == 0x1e0 else -half)) & ~0xf0000 | w & 0xf0000); n += 1
        elif (0x48 <= top < 0x50 or top in (0x51, 0x52, 0x53)) and w >> 34 & 31 == slot:
            o = (w >> 20 & 0x3fff) * 4
            if o == 0x1a0: assert w >> 52 == 0x4b6, hex(w >> 48); P('<Q', code, p, w & ~(0xff << 56 | 0x7ffff << 20) | 0x5b << 56 | 255 << 20); n += 1
            elif o == 0x244: assert w >> 48 & 0xfff8 == 0x4c90, hex(w >> 48); v = bits(turn); P('<Q', code, p, w & ~(0xff << 56 | 0x7ffff << 20) | (0x39 if v >> 31 else 0x38) << 56 | (v >> 12 & 0x7ffff) << 20); n += 1
    return n


def patch_vertex(code):
    """The rows of the placement matrix came as vertex inputs 12-14; Deluxe keeps them in storage buffer 0, 80 bytes per instance."""
    code = bytearray(code); ald = 0; n = 0
    for p in words(code):
        w, = U('<Q', code, p)
        if w >> 51 == 0xefd8 >> 3 and 0x140 <= w >> 20 & 0x3ff < 0x170:
            assert w >> 47 & 3 == 0 and w >> 16 & 7 == 7, 'an instance load of another kind'
            ald = w; P('<Q', code, p, mov(w & 255, 228 + ((w >> 20 & 0x3ff) - 0x140) // 4)); n += 1
    assert n == 12, n
    first, = U('<Q', code, 0x58); assert first >> 52 not in (0xe24, 0xe29, 0xe2a), 'the first instruction jumps'
    inst = ald & ~(0x3ff << 20 | 255) | 0x2f8 << 20 | 250
    at = append(code, [inst, cadd(250, 250, 0x644), shl(251, 250, 6), shl(250, 250, 4), add(250, 250, 251), cadd(250, 250, 0x110, carry_out=1), cadd(251, 255, 0x114, carry_in=1),
                       ldg4(228, 250, 0), ldg4(232, 250, 16), ldg4(236, 250, 32), first, lambda a: bra(a, 0x60)])
    P('<Q', code, 0x58, bra(0x58, at)); P('<I', code, 0x1c, U('<I', code, 0x1c)[0] & 0xF000FFFF); P('<I', code, 0x28, 0x40000000); return code


def patch_geometry(code, z):
    """Third target: Star Allies packs roughness (5 bits), light number (2 bits) and a flag into bits; Deluxe wants fractions. Fifth target: none."""
    code = bytearray(code); ex = [p for p in words(code) if U('<Q', code, p)[0] == EXIT]; assert len(ex) == 1, 'one end expected, found %d' % len(ex)
    at = append(code, [bfe(8, 11, 3, 5), bfe(11, 11, 1, 2), u2f(8, 8), fmuli(8, 8, 1 / 31), shl(11, 11, 2), addi(11, 11, 33), u2f(11, 11), fmuli(11, 11, 1 / 255),
                       imm(9, 0), imm(10, bits(z)), imm(16, 0), imm(17, 0), imm(18, 0), imm(19, 0), EXIT])
    P('<Q', code, ex[0], bra(ex[0], at)); P('<I', code, 0x48, 0xfffff); return code


def patch_plain(code):
    """The shading model 'simple': one plain colour (black behind the walls of the castle), painted after the light is done, with one pass only. Deluxe paints everything solid into the geometry
    buffer, so its picture shader writes there: colour black, facing the viewer, rough, nothing that shines by itself."""
    code = bytearray(code); ex = [p for p in words(code) if U('<Q', code, p)[0] == EXIT]; assert ex
    at = append(code, [imm(r, bits(v)) for r, v in enumerate((0, 0, 0, 0, .5, .5, 1, 0, 1, 0, .7, 33 / 255, 0, 0, 0, 0, 0, 0, 0, 0))] + [EXIT])
    for e in ex: P('<Q', code, e, bra(e, at))
    P('<I', code, 0x48, 0xfffff); return code

# the dotted picture (passes 3 and 4) has a block and a picture of its own: they take the places of two things these passes do not have, the fog and the characters' shadows (halfpic.c puts them there while it draws)
DOTS = {'halftoneDot': 'SamplerShadowMapChara'}


# ------------------------------------------------------------------ one shader container (BNSH)
class Shader:
    def __init__(s, c):
        s.c = c; s.q = lambda p: U('<Q', c, p)[0]; s.va = s.q(c.find(b'grsc') + 0x20)
    def program(s, v): return s.q(s.va + 0x40 * v + 0x10)
    def stage(s, v, k):                                       # k: 0 vertex, 4 fragment -> (control, code, constants)
        i = s.q(s.program(v) + 8 + 8 * k); ct, da = s.q(i + 8), s.q(i + 16); n, cs, co = U('<III', s.c, ct + 0x6f8); return ct, s.c[da + 0x30:da + 0x30 + n], s.c[da + co:da + co + cs], s.c[da:da + 0x30]
    def text(s, p): return s.c[p + 2:p + 2 + U('<H', s.c, p)[0]].decode()
    def names(s, p): return [s.text(s.q(p + 8 + 16 * (z + 1) + 8)) for z in range(U('<I', s.c, p + 4)[0])] if p else []
    def reflection(s, v, k):                                  # -> [(name, slot)] of inputs, outputs, samplers, blocks, storage buffers
        r = s.q(s.q(s.program(v) + 0x78) + 8 * k)
        if not r: return [[], [], [], [], []]
        D = [s.names(s.q(r + 8 * j)) for j in range(5)]; sl = s.q(r + 0x38); out, n = [], 0
        for L in D: out.append([(x, U('<i', s.c, sl + 4 * (n + j))[0]) for j, x in enumerate(L)]); n += len(L)
        return out


def port_shader(sa_bnsh, dx_bnsh, z, passes=PASS):
    """The Star Allies container with patched stages -> (bytes, {pass: slots by kind})."""
    S = Shader(sa_bnsh); c = bytearray(sa_bnsh); rl, = U('<I', c, 0x18); ptrs = pointers(c); ns, = U('<I', c, rl + 8); sec = [U('<QIIII', c, rl + 16 + 24 * i) for i in range(ns)]
    new, facts = {}, {}; one = U('<I', c, c.find(b'grsc') + 0x1c)[0] == 1      # 'simple' materials have a single pass
    for v in sorted(set(passes)):
        R = {k: S.reflection(0 if one else v, k) for k in (0, 4)}; facts[v] = R; blk = {k: dict(R[k][3]) for k in R}
        for k in (0, 4):
            ct, code, cd, head = S.stage(0 if one else v, k); code = bytearray(code)
            if 'Lights' in blk[k]:
                if v == 0 and k: forward_light(code, blk[k]['Lights'] + 3)
                move_light(code, blk[k]['Lights'] + 3)
            if k == 0: code, _ = move_inputs(patch_vertex(no_particle(code) if any(x == 'vEftInst0' for x, _ in R[0][0]) else code), {y: place(x) for x, y in R[0][0] if y >= 0 and not x.startswith(PLACED)})
            elif v == 1 and one: code = patch_plain(code); R[4][1] = [('outColor%d' % j, j) for j in range(4)]
            elif v == 1 and R[4][1]: code = patch_geometry(code, z)
            new[v, k] = (ct, head, bytes(code), cd)
        R[0][0] = [(x, place(x)) for x, _ in R[0][0] if not x.startswith(PLACED)] + [('gl_InstanceID', -1)]; R[0][4] = [('InstanceArrayBlock', 0)]
        if v == 1 and R[4][1]: R[4][1] = R[4][1] + [('outColor4', 4)]
        R[4][2] = [(DOTS.get(x) or SAMPLER.get(x, x), y) for x, y in R[4][2]]
        for k in (0, 4): R[k][3] = [('Fog' if x == 'Halftone' else x, y) for x, y in R[k][3]]
    # code goes right after the old code, everything behind it moves
    end = sec[4][1] + sec[4][2]; blob, where = bytearray(), {}
    for key, (ct, head, code, cd) in new.items():
        blob += bytes(-len(blob) % 0x100); a = end + len(blob); blob += head + code; co = (len(blob) - (a - end) + 0xff) // 0x100 * 0x100 if cd else 0
        if cd: blob += bytes(a - end + co - len(blob)) + cd
        where[key] = (a, len(code), co, len(cd))
    blob += bytes(-len(blob) % 0x1000); delta = len(blob); tail = c[end:rl]; w = Img(c[:end] + blob + tail)
    for s, p in ptrs:
        t, = U('<Q', c, p); at = p + delta if p >= end else p
        if t: w.ptr(at, t + delta if t >= end else t)
    info, refl = {}, {}
    for (v, k), (a, n, co, cs) in where.items():
        ctl = bytearray(c[new[v, k][0]:new[v, k][0] + 0x848]); P('<4I', ctl, 0x6f8, n, cs, co or (n + 0x30 + 0xff) // 0x100 * 0x100, (co + cs if cs else (n + 0x30 + 0xff) // 0x100 * 0x100)); cp = w.put(ctl)
        i = w.room(0x40); w.ptr(i + 8, cp); w.ptr(i + 16, a); P('<II', w.o, i + 24, U('<I', ctl, 0x704)[0], 0x848); info[v, k] = i
        r = w.room(0x60); n = 0; starts, slots = [], []
        for j, L in enumerate(facts[v][k]):
            if j: starts.append(n)
            if L: w.ptr(r + 8 * j, w.table([x for x, _ in L]))
            slots += [y for _, y in L]; n += len(L)
        P('<4i', w.o, r + 0x28, *starts); w.ptr(r + 0x38, w.put(struct.pack('<%di' % max(1, n), *(slots or [0])))); P('<I', w.o, r + 0x4c, n); refl[v, k] = r
    P8 = [S.program(k) for k in range(1 if one else 8)]
    if one:                                                   # eight entries for the one it has: each its own copy
        g = c.find(b'grsc'); w.room(0, 8); arr = w.room(0x40 * 8); w.ptr(g + 0x20, arr); P('<I', w.o, g + 0x1c, 8); p0 = P8[0]; at_ = [p for _, p in ptrs]; P8 = []
        for k in range(8):
            q = w.room(0xa0); w.o[q:q + 0xa0] = w.o[p0:p0 + 0xa0]; e = arr + 0x40 * k; w.o[e:e + 0x40] = w.o[S.va:S.va + 0x40]; P8.append(q)
            for a, b, n in ((p0, q, 0xa0), (S.va, e, 0x40)):
                for x in at_:
                    if a <= x < a + n and U('<Q', w.o, x)[0]: w.ptr(b + x - a, U('<Q', w.o, x)[0])
            w.ptr(e + 0x10, q); w.ptr(q + 0x70, e)
    for k in range(8):
        p = P8[k]; v = passes[k]; rr = w.room(0x40); w.ptr(rr, refl[v, 0]); w.ptr(rr + 32, refl[v, 4])
        for o, t in ((8, info[v, 0]), (0x28, info[v, 4]), (0x78, rr)): w.ptr(p + o, t)
    w.room(0, 8); g = c.find(b'grsc'); o = w.o; o[8:12] = dx_bnsh[8:12]; o[g + 0x18:g + 0x1c] = dx_bnsh[g + 0x18:g + 0x1c]; o[g + 0x30:g + 0x38] = dx_bnsh[g + 0x30:g + 0x38]
    for x in (4, 8): P('<I', o, g + x, U('<I', c, g + x)[0] + delta)
    if U('<I', c, 0x10)[0] >= end: P('<I', o, 0x10, U('<I', c, 0x10)[0] + delta)
    n = len(o); spans = [(x[1], x[2]) for x in sec[:4]] + [(sec[4][1], sec[4][2] + delta), (end + delta, n - end - delta)]; o += relocations(w.ptrs, spans, n); P('<II', o, 0x18, n, len(o)); return bytes(o), facts


# ------------------------------------------------------------------ the shader archive (FSHA)
def port_archive(dx, sa):
    A = [d[d.find(b'FSHA'):] for d in (dx.d, sa.d)]; q = [lambda p, f=f: U('<Q', f, p)[0] for f in A]
    st = lambda g, p: A[g][p + 2:p + 2 + U('<H', A[g], p)[0]].decode(); dic = lambda g, p: [st(g, q[g](p + 8 + 16 * (z + 1) + 8)) for z in range(U('<I', A[g], p + 4)[0])] if p else []
    w = Img(A[0][:0x80]); w.string(''); names = [NEW(m) for m in sa.mats]; assert len(set(names)) == len(names), 'two materials of one name: %s' % names; M = w.room(0x100 * len(names)); late = []
    for i, (mat, nm) in enumerate(zip(sa.mats, names)):
        dn = MATS[mat][0]; D, S = 0x80 + 0x100 * dx.mats.index(dn), 0x80 + 0xe8 * i; m = M + 0x100 * i; o = w.o; o[m + 0xb0:m + 0x100] = A[0][D + 0xb0:D + 0x100]
        assert st(0, q[0](D)) == 'TopL_' + dn and st(1, q[1](S)) == 'TopL_' + mat
        db = q[0](D + 0xa8); sb = q[1](S + 0x98); cut = lambda f, p: f[p:p + U('<I', f, p + 0x1c)[0]]
        g0 = next(p for p in range(db, 0, -0x1000) if A[0][p:p + 4] == b'BNSH'); g1 = next(p for p in range(sb, 0, -0x1000) if A[1][p:p + 4] == b'BNSH')
        bn, facts = port_shader(cut(A[1], g1), cut(A[0], g0), MATS[mat][1], SEE if mat in SEE_THROUGH else PASS); w.ptr(m, w.string('TopL_' + nm))
        op = q[0](D + 0x18); r = w.put(A[0][op:op + 0x50]); w.ptr(m + 0x18, r); on = dic(0, q[0](D + 0x20)); w.ptr(m + 0x20, w.table(on))
        for z in range(2): w.ptr(r + 0x28 * z, w.string(on[z])); w.ptr(r + 0x28 * z + 8, w.table(dic(0, q[0](op + 0x28 * z + 8))))
        an = dic(1, q[1](S + 0x30)); at = A[1][q[1](S + 0x28):][:2 * len(an)]; keep = [z for z, x in enumerate(an) if not x.startswith(('inst', 'eftinst'))]
        assert keep == list(range(len(keep))); an = an[:len(keep)]; at = bytes(v for z in keep for v in (at[2 * z], place(an[z]))); w.ptr(m + 0x28, w.put(at)); w.ptr(m + 0x30, w.table([INPUT.get(x, x) for x in an])); loc = {at[2 * z + 1]: z for z in keep}
        sn = [x for x in dic(1, q[1](S + 0x40)) if x.startswith('albedo')]; sy = [('texture_a' + x[6:], x) for x in sn] + [(b, a) for a, b in DX_SAMPLERS]
        r = w.room(16 * len(sy)); w.ptr(m + 0x38, r); w.ptr(m + 0x40, w.table([x for _, x in sy]))
        for z in range(len(sy)): w.ptr(r + 16 * z, w.string('')); w.o[r + 16 * z + 8] = z
        # engine blocks in Deluxe's order; the material block carries Star Allies' parameters
        r = w.put(A[0][q[0](D + 0x58):][:0x100]); w.ptr(m + 0x58, r); w.ptr(m + 0x60, w.table(DX_BLOCKS)); sm = q[1](S + 0x48) + 32 * 4; un = dic(1, q[1](sm + 8)); ua = w.put(A[1][q[1](sm):][:16 * len(un)]); size = U('<H', A[1], sm + 26)[0]
        for z in range(len(un)): w.ptr(ua + 16 * z, w.string('')); w.o[ua + 16 * z + 14] = 2
        for z in range(8): w.o[r + 32 * z:r + 32 * z + 24] = bytes(24); w.ptr(r + 32 * z, ua)
        w.ptr(r + 64 + 8, w.table(un)); dv = q[1](sm + 16); w.ptr(r + 64 + 16, w.put(A[1][dv:dv + size] if dv else bytes(size), 16)); w.o[r + 64 + 24:r + 64 + 32] = A[1][sm + 24:sm + 32]; w.o[r + 64 + 24] = 2
        w.ptr(m + 0x68, ua); w.ptr(m + 0x70, w.put(A[0][q[0](D + 0x70):][:32])); w.ptr(m + 0x78, w.table(['instance']))
        ks = q[0](D + 0x90); w.ptr(m + 0x90, w.put(A[0][ks:ks + 32])); w.ptr(m + 0x98, 0x38)
        e = w.string(''); s4 = w.room(32); w.ptr(m + 0xa0, s4)
        for x, L in ((0, [[e, e, w.string(a), e, e, e] for a, _ in sy]), (16, [[w.string(SA_SYMBOL[b]), e, w.string(SA_SYMBOL[b]), e, e, e] for b in DX_BLOCKS]), (24, [[w.string('InstanceArrayBlock'), e, e, e, e, e]])):
            a = w.room(48 * len(L)); w.ptr(s4 + x, a); [w.ptr(a + 48 * z + 8 * y, t) for z, l in enumerate(L) for y, t in enumerate(l)]
        pr = w.room(0x40 * 8); w.ptr(m + 0x88, pr)
        for k in range(8):
            R = facts[(SEE if mat in SEE_THROUGH else PASS)[k]]; p = pr + 0x40 * k; six = lambda V, F: struct.pack('<6i', V, -1, F, -1, -1, -1); fs = dict(R[4][2]); vb, fb = dict(R[0][3]), dict(R[4][3])
            w.ptr(p, w.put(b''.join(six(-1, fs.get(a, -1)) for a, _ in sy))); w.ptr(p + 16, w.put(b''.join(six(vb.get(SA_SYMBOL[b], -1), fb.get(SA_SYMBOL[b], -1)) for b in DX_BLOCKS))); w.ptr(p + 24, w.put(six(0, -1)))
            mask = sum(1 << loc[s] for _, s in R[0][0] if s >= 0); late.append((p + 32, i, k)); w.ptr(p + 40, m); P('<I6H', w.o, p + 48, mask, 0, len(sy), 0, 8, 1, 0)
        P('<I', w.o, m + 0xd8, len(un)); w.o[m + 0xec], w.o[m + 0xed] = len(an), len(sy); late.append((m + 0xa8, i, None)); late.append(bn)
    for x, t in ((0x20, 0x38), (0x48, M), (0x50, w.table(['TopL_' + x for x in names])), (0x38, w.string(st(0, q[0](0x38)))), (0x40, w.string(''))): w.ptr(x, t)
    P('<I', w.o, 0x10, U('<Q', w.o, 0x38)[0] + 2); P('<H', w.o, 0x7a if U('<H', A[0], 0x78)[0] != 18 else 0x78, len(names))
    pool = w.put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16); w.ptr(0x28, pool); P('<Q', w.o, 0x30, 0x20); P('<H', w.o, 0x16, 0); cpu = len(w.o); at = []
    for x in late:
        if isinstance(x, bytes): at.append(w.put(x, 0x1000))
    for x in late:
        if not isinstance(x, bytes): p, i, k = x; w.ptr(p, at[i] + (Shader(w.o[at[i]:]).va + 0x40 * k if k is not None else 0))
    w.room(0, 0x1000); n = len(w.o); w.o += relocations(w.ptrs, [(0, cpu), (at[0], n - at[0])], n); P('<II', w.o, 0x18, n, len(w.o)); return bytes(w.o)


# ------------------------------------------------------------------ the model file (FRES)
TEX_FROM = b''      # a model without any texture still needs a valid texture block, or the game stops when it is made: it is taken from this file
def port(dxd, sad):
    dx, sa = mdl.M(dxd), mdl.M(sad); q, sq = dx.f.q, sa.f.q; ds, ss = dx.f.str, sa.f.str; w = Img(dxd[:0x208]); o = w.o; head = {}
    for s, p in pointers(dxd):
        if p < 0x208 and s != 3 and q(p): head[p] = q(p)
    room, ptr, string, table = w.room, w.ptr, w.string, w.table
    fsha = port_archive(dx, sa); td = sad if b'BNTX' in sad else TEX_FROM; b = td.find(b'BNTX'); assert b >= 0, 'no textures: name a file in TEX_FROM'; tex = bytearray(td[b:b + U('<I', td, b + 0x1c)[0]]); tex[8:12] = dxd[dxd.find(b'BNTX') + 8:][:4]
    # skeleton: Star Allies' bones under one still bone that turns and scales them to Deluxe's stance, plus the names the fight looks up
    sbo = sq(sa.sk + 0x18); ns_, nr_ = U('<HH', sad, sa.sk + 0x4e); names, recs = [], []; W = {}; ROOT = sa.bones[0]
    for i, n in enumerate(sa.bones):
        r = sbo + 96 * i; par, = U('<h', sad, r + 0x2a); pn = sa.bones[par] if par >= 0 else None; pn = ADJUST if pn == ROOT else pn
        names.append(n); recs.append((pn, U('<hh', sad, r + 0x2c), sad[r + 0x34:r + 0x60]))
        if i == 0: names.append(ADJUST); recs.append((ROOT, (-1, -1), struct.pack('<I10f', 0x01001001, SCALE, SCALE, SCALE, 0, TURN, 0, 1, *SHIFT)))
    bill = {n: sa.bones[z] for i, n in enumerate(sa.bones) for z in U('<H', sad, sbo + 96 * i + 0x30) if z < len(sa.bones)}      # whose turn to the camera a bone shares: without it the game stops at a bone that only follows another
    import geo
    kd = geo.skel(dx)
    for n, follow in HELPERS:
        t = (0, 0, 0) if follow else tuple(kd['W'][dx.bones.index(n)][r][3] for r in range(3)); names.append(n); recs.append((follow or ROOT, (-1, -1), struct.pack('<I10f', 0x0f001001 if follow else 0x07001001, 1, 1, 1, 0, 0, 0, 1, *t)))
    at = {n: i for i, n in enumerate(names)}; assert len(at) == len(names); ks = room(0x40); P('<4sI', o, ks, b'FSKL', U('<I', dxd, dx.sk + 4)[0]); bo = room(96 * len(names))
    for i, (n, (pn, idx, body)) in enumerate(zip(names, recs)):
        assert pn is None or at[pn] < i, n; ptr(bo + 96 * i, string(n)); P('<4hHH', o, bo + 96 * i + 0x28, i, at[pn] if pn else -1, *idx, at[bill[n]] if n in bill else 0xffff, 0); o[bo + 96 * i + 0x34:bo + 96 * i + 0x60] = body
    old = U('<%dH' % (ns_ + nr_), sad, sq(sa.sk + 0x20)); ks_ = geo.skel(sa); inv = ks_['inv']
    for a, b_ in ((8, table(names)), (0x10, bo), (0x18, w.put(struct.pack('<%dH' % len(old), *(at[sa.bones[x]] for x in old)))), (0x20, w.put(sad[inv:inv + 48 * ns_]))): ptr(ks + a, b_)
    P('<HHH', o, ks + 0x38, len(names), ns_, nr_)
    # shapes: records rewritten, vertex and index bytes untouched
    N = len(sa.shapes); vt, sh = room(0x58 * N), room(0x60 * N); index, vertex, pool = bytearray(), bytearray(), []
    for i, nm in enumerate(sa.shapes):
        x = sa.shape(i); s8, v8 = sa.sh + 0x70 * i, sa.vt + 0x60 * i; v, h = vt + 0x58 * i, sh + 0x60 * i; bone, mat = nm.split('__'); nb = len(x['sizes']); ar = room(16 * len(x['attrs']))
        for j, a in enumerate(x['attrs']): ptr(ar + 16 * j, string(a[0])); P('<IHBB', o, ar + 16 * j + 8, a[1], a[3], a[4], a[5])
        base = sa.pool + int(x['bufoff'], 16); vertex += bytes(-len(vertex) % 8); vo = len(vertex); vertex += sad[base:base + sum((z + 7) // 8 * 8 for z in x['sizes'])]
        P('<4s', o, v, b'FVTX'); bs, st = room(16 * nb), room(16 * nb); [P('<I', o, bs + 16 * j, z) for j, z in enumerate(x['sizes'])]; [P('<I', o, st + 16 * j, z) for j, z in enumerate(x['strides'])]
        for a, t in ((8, ar), (0x10, table([a[0] for a in x['attrs']])), (0x20, room(0x48 * nb)), (0x28, room(8 * nb)), (0x30, bs), (0x38, st)): ptr(v + a, t)
        pool += [v + 0x18, (v + 0x48, vo)]; P('<BBHIHH', o, v + 0x4c, len(x['attrs']), nb, i, x['vc'], x['skin'], 8)
        fo, prim, fmt, cnt, first = x['mesh']; assert (prim, fmt, first) == (3, 1, 0) and x['nmesh'] >= 1, x; index += bytes(-len(index) % 8); io = len(index); index += sad[sa.pool + int(fo, 16):][:2 * cnt]
        sm = sq(s8 + 0x20); nsub = U('<H', sad, sm + 0x34)[0]; me = room(0x38); isz = room(16); P('<I', o, isz, 2 * cnt)
        for a, t in ((0, w.put(sad[sq(sm):sq(sm) + 8 * nsub])), (0x10, room(0x48)), (0x18, isz)): ptr(me + a, t)
        pool.append(me + 8); P('<6I', o, me + 0x20, io, prim, fmt, cnt, 0, nsub); bb, ra = sq(s8 + 0x40), sq(s8 + 0x48)
        P('<4sI', o, h, b'FSHP', U('<I', sad, s8 + 0x58)[0]); new = NEW(mat)
        for a, t in ((8, string(bone + '__' + new)), (0x10, v), (0x18, me), (0x38, w.put(sad[bb:bb + 24 * (nsub + 1)])), (0x40, w.put(sad[ra:ra + 4]))): ptr(h + a, t)
        if x['pal']: ptr(h + 0x20, w.put(struct.pack('<%dH' % len(x['pal']), *(at[sa.bones[z]] for z in x['pal']))))
        P('<5HBB', o, h + 0x50, i, x['mat'], at[sa.bones[x['bone']]], i, len(x['pal']), x['skin'], 1)
    # materials
    K = len(sa.mats); ma = room(0xa8 * K); mats = [NEW(m) for m in sa.mats]; arch = None
    for i, (sm_, nm) in enumerate(zip(sa.mats, mats)):
        D, S, m = dx.ma + 0xa8 * dx.mats.index(MATS[sm_][0]), sa.ma + 0xb8 * i, ma + 0xa8 * i; nt = sad[S + 0xa9]; assert sad[S + 0xa8] == nt; P('<4sI', o, m, *U('<4sI', dxd, D)); ptr(m + 8, string(nm))
        def info(d, st_, p, n): return {st_(a): (st_, d, b_, c & 0xffff, c >> 16 & 0xff) for a, b_, c in (U('<QQQ', d, p + 24 * z) for z in range(n))}
        di, si = info(dxd, ds, q(D + 0x10), U('<H', dxd, D + 0x9a)[0]), info(sad, ss, sq(S + 0x18), U('<H', sad, S + 0xa6)[0]); r = room(24 * len(di))
        for z, (k, val) in enumerate(di.items()):
            st_, d, p, n, ty = si[k] if k in si and (k in SEEN if sm_ in SEE_THROUGH else (sm_.startswith('Face') and k in KEEP_SA or k in KEEP_ALL)) else val; ptr(r + 24 * z, string(k)); P('<Q', o, r + 24 * z + 16, n | ty << 16)
            ptr(r + 24 * z + 8, w.names([st_(U('<Q', d, p + 8 * y)[0]) for y in range(n)]) if ty == 2 else w.put(d[p:p + 4 * n]))
        ptr(m + 0x10, r); ptr(m + 0x18, table(list(di))); a8, d8 = sq(S + 0x28), q(D + 0x20); g = room(0x48); ptr(g, string(ds(q(d8)))); ptr(g + 8, string('TopL_' + nm))
        an, sn = sa.f.dic(sq(a8 + 0x18)), sa.f.dic(sq(a8 + 0x28)) if nt else []; ptr(g + 0x10, w.names([ss(sq(sq(a8 + 0x10) + 8 * z)) for z in range(len(an))])); ptr(g + 0x18, table(an))
        if sn: ptr(g + 0x20, w.names([ss(sq(sq(a8 + 0x20) + 8 * z)) for z in range(len(sn))])); ptr(g + 0x28, table(sn))
        P('<IBBH', o, g + 0x40, U('<I', dxd, d8 + 0x40)[0], len(an), len(sn), 0); ptr(m + 0x20, g)
        if nt:
            for a, t in ((0x28, room(8 * nt)), (0x30, w.names([ss(sq(sq(S + 0x38) + 8 * z)) for z in range(nt)])), (0x38, room(0x78 * nt)), (0x40, w.put(sad[sq(S + 0x48):][:32 * nt])), (0x48, table(sa.f.dic(sq(S + 0x50)))),
                         (0x88, w.put(dxd[q(D + 0x88):][:8] * nt)), (0x90, w.put(dxd[q(D + 0x90):][:8] * nt))): ptr(m + a, t)
        pn = sa.f.dic(sq(S + 0x60)); pa, size = sq(S + 0x58), U('<H', sad, S + 0xae)[0]; r = w.put(sad[pa:pa + 32 * len(pn)])
        for z, x in enumerate(pn): assert ss(sq(pa + 32 * z + 8)) == x; ptr(r + 32 * z + 8, string(x))
        for a, t in ((0x50, r), (0x58, table(pn)), (0x60, w.put(sad[sq(S + 0x68):][:size], 16)), (0x78, w.put(dxd[q(D + 0x78):][:8]))): ptr(m + a, t)
        P('<HHBBH', o, m + 0x98, i, len(di), nt, nt, len(pn)); P('<HHI', o, m + 0xa0, U('<H', dxd, D + 0xa0)[0], size, 0)
    mo = dx.mo
    for a, t in ((8, string(ds(q(mo + 8)))), (0x10, string('')), (0x18, ks), (0x20, vt), (0x28, sh), (0x30, table([x.split('__')[0] + '__' + NEW(x.split('__')[1]) for x in sa.shapes])), (0x38, ma), (0x48, table(mats))): ptr(mo + a, t)
    P('<HHH', o, mo + 0x68, N, N, K); done = {mo + a for a in range(0, 0x78, 8)}
    for p, t in head.items():                                 # the file header's own pointers: names and tables made again, the rest set below
        if p in done or p in w.ptrs: continue
        if t < 0x208: ptr(p, t)
        elif p == 0x20: ptr(p, string(ds(t)))
        elif p not in (0x188, 0x198, 0x170, 0xa8, 0xd0):
            try: n = dx.f.dic(t) if U('<i', dxd, t + 8)[0] == -1 else None
            except Exception: n = None
            ptr(p, table(n) if n is not None else string(ds(t)))
    ptr(0xd0, w.put(b'_STR' + struct.pack('<IQI', 0, 0x20, 0) + bytes(12), 16)); P('<I', o, 0xd8, 0x20); cpu = len(o)
    base = room(0, 0x1000); o += index; o += bytes(-len(o) % 8); vb = len(o) - base; o += vertex; ge = len(o); work = room(0x120, 0x1000); room(0, 0x1000)
    for x in pool:
        if isinstance(x, tuple): P('<I', o, x[0], vb + x[1])
        else: ptr(x, work)
    f = w.put(fsha, 0x1000); t = w.put(tex, 0x1000); room(0, 0x1000); ptr(0xa8, work); P('<I', o, 0x16c, work - base); P('<I', o, 0x168, U('<I', dxd, 0x168)[0]); ptr(0x170, base)
    ptr(0x188, f); P('<Q', o, 0x190, len(fsha)); ptr(0x198, t); P('<Q', o, 0x1a0, len(tex)); n = len(o); P('<I', o, 0x10, U('<Q', o, 0x20)[0] + 2); P('<H', o, 0x16, 0)
    o += relocations(w.ptrs, [(0, cpu), (base, vb), (base + vb, ge - base - vb), (work, 0x120), (f, n - f)], n); P('<II', o, 0x18, n, len(o))
    print('  %d bones, %d shapes, %d materials, shaders %d bytes, textures %d bytes' % (len(names), N, K, len(fsha), len(tex))); return bytes(o)


if __name__ == '__main__':
    a, b = fres.load(sys.argv[1]), fres.load(sys.argv[2]); r = port(a, b); z = pack(r); open(sys.argv[3], 'wb').write(z); print('written: %d bytes unpacked (Deluxe: %d), %d packed' % (len(r), len(a), len(z)))
