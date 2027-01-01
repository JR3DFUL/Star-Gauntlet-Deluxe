"""grade_shader.py <SA romfs> <DX romfs> <out romfs> <out grades.txt> <animation> ... : Star Allies' formula for the colours of the whole picture (shader ColorGradingCalc: brightness, contrast, hue, saturation, value) as one more kind in Deluxe's own
colour shader (ColorGrading.bfsha). Deluxe's kinds stay as they are, bit by bit, behind one question at the start: a kind below zero goes to the formula. Its five numbers are in 16 bits
each, as 1/16384: value beside the kind, hue and saturation in the second word, brightness and contrast in the fourth (graded.c); its text film (LensFilterIntensity) is left out, no boss has it. The code is the original's own, taken from the player's files; only where the numbers come from is another.
The block of the code has room behind the last shader, so the file keeps its form. The game reads the file once, when it starts: every Star Allies module has to carry the same one.
grades.txt: the word formula, then for each animation its name, length, whether its last entry changes anything, entries, and for each entry the steps to the next one and the five numbers in 1/16384 (24fb1c)"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fres, boss_grades
P = '/shader/ColorGrading/ColorGrading.bfsha', '/shader/ColorGradingCalc/ColorGradingCalc.bfsha'
U = struct.unpack_from
def frag(b):
    """the only fragment shader: where its control and its data lie, its instructions (without the words between them that say when), its constants"""
    q = lambda o: U('<Q', b, o)[0]; B = b.index(b'BNSH\0'); s = q(B + q(B + q(B + 0x80) + 16) + 8 + 32)
    ctl, dat = B + q(B + s + 8), B + q(B + s + 16); c = U('<8I', b, ctl + 0x6f0); assert U('<I', b, ctl)[0] == 0x98761234 and U('<I', b, dat)[0] == 0x12345678
    return B, B + s, ctl, dat, c, b[dat + 0x30:dat + 0x30 + c[2]], b[dat + c[4]:dat + c[4] + c[3]]
R = {2: 14, 3: 15, 4: 16, 5: 17, 6: 18}; ONE = 19      # number of the original (word of its block) -> register; a register with 1.0
FIELD = 0x7ffff << 20
def moved(w):
    """an instruction that takes one of the five numbers (or the constant 1) from a block: the same one from a register"""
    at, bank = w >> 20 & 0x3fff, w >> 34 & 31
    if w >> 56 in (0x4c, 0x49, 0x51):
        r = ONE if bank == 1 and at == 0 else R[at] if bank == 3 else None; assert r is not None, hex(w)
        if w >> 56 == 0x51: b = w >> 39 & 255; return w & ~(FIELD | 0xff << 39 | 0xff << 56) | 0x59 << 56 | b << 20 | r << 39      # a * b + number
        return w & ~(FIELD | 0xff << 56) | (0x5c if w >> 56 == 0x4c else 0x59) << 56 | r << 20
    return w
LATE = lambda w: w >> 52 in (0xe00, 0xe04, 0x508, 0xd82, 0x4cb) or w >> 48 == 0x5ca8      # whose result comes later: the next one waits for it
NOP = 0x50b0000000070f00
def groups(code):
    code = code + [NOP] * (-len(code) % 3); o = []; wait = 0
    for i in range(0, len(code), 3):
        s = 0
        for k in range(3): late = LATE(code[i + k]); s |= (15 | 1 << 4 | (0 if late else 7) << 5 | 7 << 8 | wait << 11) << 21 * k; wait = 1 if late else 0
        o += [s] + code[i:i + 3]
    return struct.pack('<%dQ' % len(o), *o)
def formula(b):
    code, k = frag(b)[5:]; assert k == struct.pack('<f', 1); W = U('<%dQ' % ((len(code) - 0x50) // 8), code, 0x50); at = {i: w for i, w in enumerate(W) if i % 4}
    assert at[97] == 0xe24000001f08000f and at[82] == 0x4bb1838c00c7ff07 and at[166] == 0xe30000000007000f and len(W) == 168      # "without a film: to the end", its question, the end
    half = lambda word, up, r: [0x4cb8000c00000000 | up << 42 | word << 20 | 0x72600 | r, 0x3868103880070000 | r << 8 | r]
    head = half(3, 0, 14) + half(3, 1, 15) + half(1, 0, 16) + half(1, 1, 17) + half(0, 0, 18) + [0x010 << 52 | 0x3f800000 << 20 | 0x7f000 | ONE]
    return head + [moved(w) for i, w in at.items() if i < 96 and i != 82] + [at[i] for i in (161, 162, 163)] + [0x5c9807800ff70003, at[166]]      # the fourth number of a point is 0, as in all of Deluxe's kinds
def join(d, s):
    B, st, ctl, dat, c, code, k = frag(d); assert c[4] == 0xb00 and c[5] == 0xc00 and c[7] == 16; new = groups(formula(s)); old = code[0x50:]; assert len(old) % 32 == 0
    first = [0x4c98078c00070000, 0x3663038000070007, 0xe24000000000000f | len(old) << 20]      # the kind; below zero?; then past all of the old code
    body = code[:0x50] + groups(first) + old + new; at = 0x30 + len(body); at += -at % 256; size = at + len(k); size += -size % 256
    end = B + 0x4000; assert dat + size + 1024 <= end and not any(d[dat + c[5]:end]), 'no room behind the shader'
    r = bytearray(d); r[dat + 0x30:dat + 0x30 + len(body)] = body; r[dat + 0x30 + len(body):dat + at] = bytes(at - 0x30 - len(body)); r[dat + at:dat + size] = k + bytes(size - at - len(k))
    struct.pack_into('<I', r, ctl + 0x6f0 + 8, len(body)); struct.pack_into('<2I', r, ctl + 0x6f0 + 16, at, size); struct.pack_into('<I', r, ctl + 0x6f0 + 28, 20)
    n, = U('<I', r, st + 24); assert n == c[5]; struct.pack_into('<I', r, st + 24, size); return bytes(r)
def main(S, D, O, out, *names):
    A = boss_grades.anims(fres.load(S + '/gfx/Step/Rendering/ColorGradingAnim.bfres.cmp')); L = ['formula\n']
    for a in names:
        K, W = A[a]; W = (W + [0] * len(K))[:len(K)]; assert len(K) <= 8 and not any(k[5] for k in K) and all(abs(v) < 2 for k in K for v in k) and all(w > 0 for w in W[:-1]), a
        L.append('%s %d %d %d %s\n' % (a, sum(W[:-1]), any(abs(v) > 1e-6 for v in K[-1]), len(K), ' '.join('%d %d %d %d %d %d' % (w, *[round(v * 16384) for v in k[:5]]) for k, w in zip(K, W))))
    r = join(open(D + P[0], 'rb').read(), open(S + P[1], 'rb').read()); os.makedirs(os.path.dirname(O + P[0]), exist_ok=True); open(O + P[0], 'wb').write(r); open(out, 'w', newline='\n').write(''.join(L)); print(len(names), 'colour changes; the formula for the colours is in the shader,', len(r), 'bytes')
if __name__ == '__main__': main(*[x.replace('\\', '/') for x in sys.argv[1:]])
