"""Star Allies / Deluxe model files with several models."""
import struct
import fres, mdl
U = struct.unpack_from

class Part(mdl.M):
    """One model of a file, by name."""
    def __init__(s, d, f, mo):
        s.d, s.f, s.h, s.mo = d, f, f.h, mo; h = f.h; q = f.q
        s.name = f.str(q(mo + 8 + h)); s.sk = q(mo + 0x18 + h); s.vt = q(mo + 0x20 + h); s.sh = q(mo + 0x28 + h); s.ma = q(mo + 0x38 + h)
        s.shapes = f.dic(q(mo + 0x30 + h)); s.mats = f.dic(q(mo + 0x48)); s.bones = f.dic(q(s.sk + 8 + h)); s.ss, s.vs, s.ms = (0x60, 0x58, 0xa8) if f.new else (0x70, 0x60, 0xb8)
        s.pool = q(q(0x90 + (0x20 if f.new else 0)) + 8); s.bo = q(s.sk + (0x10 if f.new else 0x18))
        s.parent = [U('<h', d, s.bo + 96 * i + 0x2a)[0] for i in range(len(s.bones))]
        s.ns, s.nr = U('<HH', d, s.sk + 0x3a) if f.new else U('<HH', d, s.sk + 0x4e); s.m2b = list(U('<%dH' % (s.ns + s.nr), d, q(s.sk + (0x18 if f.new else 0x20)))) if s.ns + s.nr else []
        s.inv = q(s.sk + (0x20 if f.new else 0x28))
    def srt(s, i): r = s.bo + 96 * i; return U('<I', s.d, r + 0x34)[0], U('<10f', s.d, r + 0x38)      # flags, scale 3, rotation 4 (or angles), move 3

def parts(d):
    f = fres.F(d); o, out = f.q(0x28), {}; n = U('<H', d, 0xdc)[0] if f.new else len(f.dic(f.q(0x30)))
    for i in range(n): p = Part(d, f, o + 0x78 * i); out[p.name] = p
    return f, out
