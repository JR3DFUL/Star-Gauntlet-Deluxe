"""dx_refs.py <lo hex> <hi hex> ... : code of the Deluxe program that makes an address in [lo, hi) with adrp + add / ldr / ldrb"""
import sys
f = open(r'C:\Games\KirbyRedream\build\binaries\1.0.0\main.elf', 'rb').read(); d = memoryview(f)[0x1000:0x1000 + 0x1160000].cast('I'); R = [(int(a, 16), int(b, 16)) for a, b in zip(sys.argv[1::2], sys.argv[2::2])]
P = {}
for i, w in enumerate(d):
    if w & 0x9f000000 == 0x90000000:
        k = (w >> 5 & 0x7ffff) << 2 | w >> 29 & 3; k -= (k >> 20 & 1) << 21; P[w & 31] = ((4 * i & ~0xfff) + (k << 12), i); continue
    r = w >> 5 & 31
    if r in P and i - P[r][1] < 40:
        t = None
        if w & 0xffc00000 == 0x91000000: t = P[r][0] + (w >> 10 & 0xfff)
        elif w & 0x3b000000 == 0x39000000: t = P[r][0] + ((w >> 10 & 0xfff) << (w >> 30))
        if t is not None and any(a <= t < b for a, b in R): print('%x -> %x' % (4 * i, t))
