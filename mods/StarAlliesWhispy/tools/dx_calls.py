"""dx_calls.py <hex target> ... : who calls it (bl / b), and which data words point at it, in the Deluxe program"""
import struct, sys
f = open(r'C:\Games\KirbyRedream\build\binaries\1.0.0\main.elf', 'rb').read(); T = {int(a, 16) for a in sys.argv[1:]}; T1 = {t + 0x7100000000 for t in T}
end = 0x1160000; code = memoryview(f)[0x1000:0x1000 + end].cast('I'); 
for i, w in enumerate(code):
    k = w >> 26
    if k in (0x25, 5):
        d = w & 0x3ffffff; d -= (d >> 25 & 1) << 26; t = 4 * (i + d)
        if t in T: print('%x %s %x' % (4 * i, 'bl' if k == 0x25 else 'b', t))
