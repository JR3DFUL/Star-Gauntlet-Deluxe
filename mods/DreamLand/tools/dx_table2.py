"""dx_table2.py game <Deluxe's romfs> <table.bin>: for each of the 65536 colours (5 bits red, 6 green, 5 blue) the three brightnesses that look like it on screen in the fight's room, 3 x 32-bit floats each.
On screen every colour goes through a curve and then through the room's colour table (16 x 16 x 16). The table is read here from the player's own game; the curve below is our own: 16 brightnesses and the place in
the table that each leads to. dx_carrier.py reads the result. dx_table2.py <log> <shots> <table.bin>: the same from a run of src_dx/dx_cal2.c, which shows 4096 mixtures and measures them (how the curve was found)."""
import json, os, re, struct, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
R = [0, 12, 14, 16, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29]; G = [0, 3, 7, 10, 14, 16, 18, 20, 21, 22, 23, 24, 25, 26, 27, 28]; B = [0, 1, 3, 7, 10, 13, 15, 17, 19, 20, 21, 22, 23, 24, 25, 26]
LEV = [[0 if not i else 2 ** (-7 + 7.5 * i / t) for i in L] for L, t in ((R, 31), ([2 * g for g in G], 63), (B, 31))]
def measure(log, shots):
    from dx_look import picture
    ph = -1; P = {}; S = {}; out = {}
    for l in open(log, encoding='utf-8', errors='replace'):
        if m := re.match(r'pt: frame \d+ phase (\d+): (grid)?', l): ph = int(m[1]) if m[2] else -1
        elif ph < 0: pass
        elif m := re.match(r'pt: probe (\d+) (-?\d+) (-?\d+)', l): P.setdefault(ph, []).append(tuple(map(int, m.groups())))
        elif m := re.search(r'saved .*[/\\](frame_\d+\.bmp)', l):
            if ph in P: S.setdefault(ph, []).append(m[1])
    for p, L in P.items():
        r, w, h, n, st = picture(shots + '/' + S[p][min(2, len(S[p]) - 1)])
        for v, x, y in L: out.setdefault(v, []).append([sorted(r[(y + b) * st + (x + a) * n + c] for a in range(-4, 5, 2) for b in range(-4, 5, 2))[12] for c in (2, 1, 0)])
    assert len(out) == 4096, len(out); print('4096 mixtures, twice measured', sum(len(q) > 1 for q in out.values()), 'largest difference', max(max(abs(a - b) for a, b in zip(q[0], q[-1])) for q in out.values()))
    return [out[v][0] for v in range(4096)]
PLACE = [[0, .02, .03, .07, .17, .26, .37, .49, .66, .86, 1.29, 2.05, 3.39, 5.64, 9.27, 14.63], [0, .16, .29, .42, .66, .83, 1.12, 1.84, 2.38, 3.11, 4.12, 5.59, 7.68, 10.61, 14.51, 14.96],
         [0, .25, .32, .49, .66, .89, 1.19, 1.84, 2.81, 3.56, 4.59, 5.86, 7.73, 9.91, 13.62, 15]]
def from_game(romfs):
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'StarAlliesWhispy', 'tools')); import fres, texs
    a = fres.load(os.path.join(romfs, 'gfx', 'Step', 'Rendering', 'ColorGrading.bfres.cmp')); t = next(t for t in texs.tex(a) if t['name'] == 'Log_2'); L = {}      # the table of Whispy's room
    for r in range(16):
        for g in range(16):
            for b in range(16):
                x = r * 4; o = t['data'] + ((g >> 3) * 16 + b) * 512 + ((x & 63) >> 5 << 8 | (g & 7) >> 1 << 6 | (x & 31) >> 4 << 5 | (g & 1) << 4 | x & 15); L[r, g, b] = a[o:o + 3]
    out = []
    for v in range(4096):
        p = PLACE[0][v >> 8], PLACE[1][v >> 4 & 15], PLACE[2][v & 15]; i = [min(int(q), 14) for q in p]; f = [q - k for q, k in zip(p, i)]; c = [0, 0, 0]
        for k in range(8):
            w = 1
            for q in range(3): w *= f[q] if k >> q & 1 else 1 - f[q]
            e = L[tuple(i[q] + (k >> q & 1) for q in range(3))]
            for q in range(3): c[q] += w * e[q]
        out.append(c)
    return out
def table(F):
    def seen(p, ch):
        i = [min(int(v), 14) for v in p]; a, b, c = (v - k for v, k in zip(p, i)); o = i[0] << 8 | i[1] << 4 | i[2]
        f = lambda o: (F[o][ch] * (1 - c) + F[o + 1][ch] * c) * (1 - b) + (F[o + 16][ch] * (1 - c) + F[o + 17][ch] * c) * b
        return f(o) * (1 - a) + f(o + 256) * a
    def solve(want, p):
        for sweep in range(5):
            old = list(p)
            for ch in range(3):
                if want[ch] <= 0: p[ch] = 0.0; continue
                q = list(p); q[ch] = 15.0; w = want[ch]
                if seen(q, ch) <= w: w = seen(q, ch) - .5
                lo, hi = 0.0, 15.0
                for _ in range(11): q[ch] = (lo + hi) / 2; lo, hi = (q[ch], hi) if seen(q, ch) < w else (lo, q[ch])
                p[ch] = (lo + hi) / 2
            if max(abs(a - b) for a, b in zip(old, p)) < .01: break
        return p
    def bright(s, ch): i = min(int(s), 14); f = s - i; return LEV[ch][i] * (1 - f) + LEV[ch][i + 1] * f
    out = bytearray(); worst = bad = 0; t0 = time.time()
    for r in range(32):
        for a in range(64):
            p = [r / 2, a / 4, 0.0]
            for b in range(32):
                want = (r * 255 / 31, a * 255 / 63, b * 255 / 31); p = solve(want, [max(v, .01) for v in p]); out += struct.pack('<3f', *(bright(p[c], c) for c in range(3)))
                e = max(abs(seen(p, c) - want[c]) for c in range(3)); worst = max(worst, e); bad += e > 3
    print('%d seconds; colours that cannot be reached closer than 3 of 255: %d of 65536, worst %.0f' % (time.time() - t0, bad, worst)); return bytes(out)
if __name__ == '__main__':
    if sys.argv[1] == 'test':      # a made-up picture curve: how exact is the way there and back?
        curve = lambda c: [min(255, 255 * max(0, (.9 * c[i] + .05 * (sum(c) - c[i])) / .55) ** .6) for i in range(3)]; F = [curve([LEV[0][v >> 8], LEV[1][v >> 4 & 15], LEV[2][v & 15]]) for v in range(4096)]; T = table(F); E = []
        for v in range(65536): q = curve(struct.unpack_from('<3f', T, 12 * v)); E.append(max(abs(a - b) for a, b in zip(q, ((v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31))))
        E.sort(); print('made-up curve: median error %.1f, 95 %% %.1f, worst %.1f' % (E[32768], E[62259], E[-1]))
    elif sys.argv[1] == 'game':
        with open(sys.argv[3], 'wb') as f: f.write(table(from_game(sys.argv[2])))
    else:
        F = measure(*sys.argv[1:3]); json.dump(F, open(sys.argv[3] + '.json', 'w')); open(sys.argv[3], 'wb').write(table(F))
