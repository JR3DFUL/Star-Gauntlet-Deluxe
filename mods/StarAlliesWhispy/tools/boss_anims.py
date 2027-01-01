"""One Deluxe motion file with everything a Star Allies file moves: bones (FSKA), materials (FMAA) and which parts are shown (FBVS), all under their own names.
make(Deluxe motion file, Star Allies file, prefix='', materials={}) -> the file. A file without bones' animations has none of them listed, as Deluxe's own (BlockHard).
The visibility animations differ in the head only: Star Allies 0x68 bytes, Deluxe 0x60 (BallIce, BallIron). Input and output are game data: keep them on this PC."""
import struct
import fres, faces
from port_motion import curve_bytes
from port_weapons import motions
U, P = struct.unpack_from, struct.pack_into

def shown(w, sources):
    """sources: [(new name, Star Allies file, its name)]"""
    o = w.o; w.room(0, 8); t0 = w.room(0x60 * len(sources))
    for i, (nm, sd, old) in enumerate(sources):
        f = fres.F(sd); q = f.q; s = q(0x58) + 0x68 * f.dic(q(0x60)).index(old); t = t0 + 0x60 * i; assert sd[s:s + 4] == b'FBVS'
        flags, _, frames, na, nc, baked = U('<HHIHHI', sd, s + 0x58); P('<4sI', o, t, b'FBVS', flags); P('<IIHHI', o, t + 0x50, frames, baked, na, nc, 0); w.ptr(t + 8, w.string(nm)); w.ptr(t + 0x10, w.string(''))
        if not na: continue
        w.ptr(t + 0x20, w.put(sd[q(s + 0x28):][:2 * na])); w.ptr(t + 0x38, w.names([f.str(q(q(s + 0x40) + 8 * k)) for k in range(na)])); w.ptr(t + 0x30, w.put(sd[q(s + 0x38):][:(na + 31) // 32 * 4]))
        if nc:
            p = w.room(0x30 * nc); w.ptr(t + 0x28, p)
            for k in range(nc):
                u = q(s + 0x30) + 0x30 * k; a, b = curve_bytes(sd, u); o[p + 0x30 * k + 16:p + 0x30 * k + 48] = sd[u + 16:u + 48]; w.ptr(p + 0x30 * k, w.put(sd[q(u):][:a])); w.ptr(p + 0x30 * k + 8, w.put(sd[q(u + 8):][:b]))
    w.ptr(0x78, t0); w.ptr(0x80, w.table([x[0] for x in sources])); P('<H', o, 0xe6, len(sources))

def scene(path): return 'Model:' if path[0] == '@' else path.split('/')[-2] + ':'      # the animations of a scene ("*<file>" in bosses.py) are called "<scene's folder>:<name>": in every cut they are named the same (Gimmick.Model.play with a file, ship.c); "@<model>" = those of the model's own file, which a heavy model plays in its second place
def make(dx, sa, pre='', mats={}):
    """sa: one file, or several whose animations all have different names; (prefix, file) puts one before them"""
    L = sa if type(sa) is list else [sa]; Q = [x[0] if type(x) is tuple else '' for x in L]; L = [bytes(x[1] if type(x) is tuple else x) for x in L]; J = [fres.info(x) for x in L]; I = {k: [(z + pre + a, x, a) for x, y, z in zip(L, J, Q) for a in y[k]] for k in ('skel', 'mat', 'vis')}; assert all(len({a[0] for a in v}) == len(v) for v in I.values()), 'the same name twice'
    b, l = motions(dx, I['skel']) if I['skel'] else (None, {})
    if b is None:
        b, _ = motions(dx, []); b = bytearray(b)
    if not (I['mat'] or I['vis']): return bytes(b), l
    w, n = faces.add(bytes(b), I['mat'], mats); o = w.o
    if not n: P('<QQ', o, 0x68, 0, 0); w.ptrs = [p for p in w.ptrs if p not in (0x68, 0x70)]
    if not I['skel']: P('<QQ', o, 0x58, 0, 0); w.ptrs = [p for p in w.ptrs if p not in (0x58, 0x60)]
    if I['vis']: shown(w, I['vis'])
    return faces.finish(w, n, 0xe4), l
