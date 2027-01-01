"""Animations of Star Allies scenery for the files port_scenery.py builds: bones (FSKA) and numbers of the materials (FMAA).

    write(w, [(name, frames, bones, mats), ...])
    bones = [(Star Allies file, its animation, {bone: new name}), ...]                only the bones named here are taken
    mats  = [(Star Allies file, its animation, {material: new name}, start), ...]     the same animation may stand here for several places

Each source runs in its own length: shorter ones repeat inside the longer whole (that is what the curve's own repeat setting is for), 'start' moves the
beginning of one, because Star Allies starts every piece of the scenery at a frame of its own. Nothing else of a curve changes. Input and output are game data: keep them on this PC."""
import struct
import fres
from port_motion import curve_bytes
U, P = struct.unpack_from, struct.pack_into
REPEAT = 0x1100


def curve(w, sad, q, s, t, again, start, shared):
    """one curve record of the Star Allies file (s) at t"""
    o = w.o; a, k = curve_bytes(sad, s); o[t + 16:t + 48] = sad[s + 16:s + 48]; fr = sad[q(s):q(s) + a]
    if again or start: P('<H', o, t + 16, U('<H', o, t + 16)[0] & ~0x3300 | REPEAT)
    if start:
        assert U('<H', sad, s + 16)[0] & 3 == 0; n = a // 4; fr = struct.pack('<%df' % n, *(x + start for x in U('<%df' % n, fr))); P('<2f', o, t + 24, *(x + start for x in U('<2f', o, t + 24)))
    for off, b in ((0, fr), (8, sad[q(s + 8):q(s + 8) + k])):
        if b not in shared: shared[b] = w.put(b)
        w.ptr(t + off, shared[b])


def frames(sad, name, kind):
    f = fres.F(sad); o, size, at = {'bones': (0x38, 0x60, 0x4c), 'mats': (0x48, 0x78, 0x68)}[kind]; n = f.dic(f.q(o + 8)) if f.q(o + 8) else []
    return U('<I', sad, f.q(o) + size * n.index(name) + at)[0] if name in n else 0


def skeletal(w, L, shared):
    o = w.o; sk = w.room(0x50 * len(L))
    for i, (nm, total, bones, _) in enumerate(L):
        R = []; t = sk + 0x50 * i
        for sad, old, new in bones:
            g = fres.F(sad); q = g.q; s = q(0x38) + 0x60 * g.dic(q(0x40)).index(old); fl, fr, _, baked, nb = U('<4IH', sad, s + 0x48); assert total % fr == 0, (nm, total, fr)
            R += [(sad, q, r, new[n], fr != total) for b in range(nb) for r in [q(s + 0x30) + 0x28 * b] for n in [g.str(q(r))] if n in new]
        P('<4sI', o, t, b'FSKA', fl | 4); w.ptr(t + 8, w.string(nm)); w.ptr(t + 0x10, w.string('')); w.ptr(t + 0x20, w.put(b'\xff\xff' * len(R))); ba = w.room(0x38 * len(R)); w.ptr(t + 0x28, ba); done = 0
        for b, (sad, q, r, n, again) in enumerate(R):
            z = ba + 0x38 * b; w.ptr(z, w.string(n)); flags, info = U('<QQ', sad, r + 0x18); nc = flags >> 48 & 0xff; P('<QQ', o, z + 0x28, flags, info & ~0xffffffff | done); w.ptr(z + 0x10, w.put(sad[q(r + 16):][:0x28]))
            if nc: cu = w.room(0x30 * nc); w.ptr(z + 8, cu); [curve(w, sad, q, q(r + 8) + 0x30 * c, cu + 0x30 * c, again, 0, shared) for c in range(nc)]
            done += nc
        P('<IIIH', o, t + 0x40, total, done, baked, len(R))
    w.ptr(0x58, sk); w.ptr(0x60, w.table([x[0] for x in L])); P('<H', o, 0xe2, len(L))


def material(w, L, shared):
    o = w.o; w.room(0, 8); t0 = w.room(0x70 * len(L))
    for i, (nm, total, _, mats) in enumerate(L):
        R = []; t = t0 + 0x70 * i; baked = 0
        for sad, old, new, start in mats:
            f = fres.F(sad); q = f.q; s = q(0x48) + 0x78 * f.dic(q(0x50)).index(old); fl, nmat, _, fr, bk, _, npat, nvis, ntex = U('<IHHIIHHHH', sad, s + 0x60); assert total % fr == 0 and not (npat or nvis or ntex), (nm, total, fr); baked += bk
            R += [(sad, f, a, new[n], fr != total, start % fr) for m in range(nmat) for a in [q(s + 0x30) + 0x40 * m] for n in [f.str(q(a))] if n in new]
        md = w.room(0x40 * len(R)); npar = done = 0
        for m, (sad, f, a, n, again, start) in enumerate(R):
            q = f.q; z = md + 0x40 * m; w.ptr(z, w.string(n)); o[z + 0x28:z + 0x40] = sad[a + 0x28:a + 0x40]; np, _, nk, nc = U('<4H', sad, a + 0x32); P('<HHH', o, z + 0x28, done, 0xffff, 0xffff)
            p = w.room(0x18 * np); w.ptr(z + 8, p)
            for k in range(np): u = q(a + 8) + 0x18 * k; o[p + 0x18 * k:p + 0x18 * k + 24] = sad[u:u + 24]; w.ptr(p + 0x18 * k, w.string(f.str(q(u))))
            if nc: p = w.room(0x30 * nc); w.ptr(z + 0x18, p); [curve(w, sad, q, q(a + 0x18) + 0x30 * k, p + 0x30 * k, again, start, shared) for k in range(nc)]
            if q(a + 0x20): w.ptr(z + 0x20, w.put(sad[q(a + 0x20):][:8 * nk]))
            npar += np; done += nc
        P('<4sI', o, t, b'FMAA', 4); w.ptr(t + 8, w.string(nm)); w.ptr(t + 0x10, w.string('')); w.ptr(t + 0x20, w.put(b'\xff\xff' * len(R))); w.ptr(t + 0x28, md); P('<II8H', o, t + 0x58, total, baked, 0, len(R), done, npar, 0, 0, 0, 0)
    w.ptr(0x68, t0); w.ptr(0x70, w.table([x[0] for x in L])); P('<H', o, 0xe4, len(L))


def write(w, L):
    shared = {}; a, b = [x for x in L if x[2]], [x for x in L if x[3]]
    if a: skeletal(w, a, shared)
    if b: material(w, b, shared)
