"""join_bnsh.py : several shader files of layouts (bgsh/__ArchiveShader.bnsh with its list .bushvt) as one. A layout's file has the shaders of its own materials only; a layout made of parts out of
several files (the ship's panel: bar, ability picture) needs all of them. Nothing in the shaders changes: the pieces are put one behind the other, pointers follow, the list of the variations is written anew.
Input and output are game data: they stay on this PC."""
import struct
U = struct.unpack_from; P = struct.pack_into
def join(files):
    """files: [(bnsh, [key of 24 numbers], first shader of each key)] -> (one bnsh, one list as Deluxe's layouts read it)"""
    meta, mid, code, text, ents, maps = bytearray(), bytearray(), bytearray(), bytearray(), [], []
    H = []      # of each file: its sections (offset, size): what is described, what the driver fills, the code, the names; and its pointers
    for b, _, _ in files:
        r, = U('<I', b, 24); n, = U('<I', b, r + 8); S = [U('<QIIII', b, r + 16 + 24 * i) for i in range(n)]; e = max(s[3] + s[4] for s in S); at = set()
        for i in range(e):
            p, st, of, pad = U('<IHBB', b, r + 16 + 24 * n + 8 * i)
            for j in range(st):
                for k in range(of): at.add(p + 8 * k)
                p += 8 * (of + pad)
        H.append((b, [(S[0][1], S[0][2]), (S[1][1], S[1][2]), (S[4][1], S[4][2]), (S[5][1], S[5][2])], sorted(at)))
    size = [sum((s[k][1] + 255) & ~255 for _, s, _ in H) for k in (0, 1, 3)]; count = sum(U('<I', b, 0x7c)[0] for b, _, _ in H); arr = size[0]
    m0 = 0; m1 = arr + ((64 * count + 255) & ~255); c0 = (m1 + size[1] + 4095) & ~4095; csize = sum((s[2][1] + 4095) & ~4095 for _, s, _ in H); t0 = c0 + csize; out = bytearray(t0 + size[2]); at = [m0, m1, c0, t0]; ptr = set(); V = []
    for f, (b, S, L) in enumerate(H):
        new = list(at)
        for k in range(4): o, n = S[k]; out[at[k]:at[k] + n] = b[o:o + n]; at[k] += (n + (4095 if k == 2 else 255)) & ~(4095 if k == 2 else 255)
        def to(o, f=f, S=S, new=new):
            for k in range(4):
                if S[k][0] <= o < S[k][0] + S[k][1]: return 0x60 if k == 0 and o == 0x60 else o - S[k][0] + new[k]
            raise SystemExit('join_bnsh: a pointer to nowhere')
        for p in L:
            v, = U('<Q', b, p); q = to(p)
            if v: P('<Q', out, q, to(v))
            ptr.add(q)
        va, = U('<Q', b, 0x80); nv, = U('<I', b, 0x7c); V.append((to(va), nv, U('<Q', b, 0x88)[0], to))
    i = 0
    for va, nv, _, _ in V:      # the list of all variations, with the pointers in it
        for j in range(nv):
            out[arr + 64 * i:arr + 64 * i + 64] = out[va + 64 * j:va + 64 * j + 64]; ptr |= {arr + 64 * i + 8 * k for k in range(8) if va + 64 * j + 8 * k in ptr}; i += 1
    P('<I', out, 0x7c, count); P('<Q', out, 0x80, arr); pool = V[0][3](V[0][2])      # the memory the code lies in: from the first file's code to the last one's end
    if U('<Q', out, pool + 8)[0] != c0 and U('<Q', out, pool + 16)[0] != c0: raise SystemExit('join_bnsh: the memory of the code is described in another way')
    if U('<I', out, pool + 4)[0] != H[0][1][2][1]: raise SystemExit('join_bnsh: the size of the code is not where it should be')
    P('<I', out, pool + 4, csize); r = len(out); E = b''.join(struct.pack('<IHBB', p, 1, 1, 0) for p in sorted(ptr)); n = len(ptr)
    out += struct.pack('<4sIII', b'_RLT', r, 1, 0) + struct.pack('<QIIII', 0, 0, r, 0, n) + E; P('<I', out, 24, r); P('<I', out, 28, len(out)); P('<II', out, 0x64, t0 - 0x60, t0 - 0x60)
    keys = []; base = 0
    for (b, K, F) in files:
        for j, k in enumerate(K):
            if F[j] != 3 * j: raise SystemExit('join_bnsh: shaders in another order')
            keys.append(struct.pack('<4sI24I', b'DTCB', 24, *k))
        if 3 * len(K) != U('<I', b, 0x7c)[0]: raise SystemExit('join_bnsh: %d keys for %d shaders' % (len(K), U('<I', b, 0x7c)[0]))
    return bytes(out), struct.pack('<I', len(keys)) + b''.join(keys)
def of(s):
    """(shader file, keys, first shaders) of an archive's files, or None"""
    b = s.get('bgsh/__ArchiveShader.bnsh')
    if not b: return None
    l = next(v for k, v in s.items() if k.startswith('bgsh/__ArchiveShader_') and k.endswith('.bushvt')); E = [U('<26I', l, 4 + 104 * i) for i in range(U('<I', l, 0)[0])]
    if any(e[0] != 24 for e in E) or 4 + 104 * len(E) != len(l): raise SystemExit('join_bnsh: another kind of list')
    return b, [e[2:] for e in E], [e[1] for e in E]
