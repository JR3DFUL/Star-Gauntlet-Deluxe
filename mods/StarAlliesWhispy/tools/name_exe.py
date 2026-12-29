"""Put the new name into an installed kirby_redream.exe without a compiler: python name_exe.py <exe in> <exe out>
The new texts go into the unused end of .rdata; every "lea reg, [rip+old text]" is pointed at them."""
import struct
import sys

U = struct.unpack_from
NEW = {b'Kirby: Redream\0': b'Star Gauntlet Deluxe\0', b'Quit Kirby: Redream?\0': b'Quit Star Gauntlet Deluxe?\0'}
src, dst = sys.argv[1:3]
b = bytearray(open(src, 'rb').read())
pe, = U('<I', b, 0x3c)
n, opt = U('<H', b, pe + 6)[0], U('<H', b, pe + 20)[0]
S = {}
for i in range(n):
    h = pe + 24 + opt + 40 * i
    name = bytes(b[h:h + 8]).rstrip(b'\0').decode()
    S[name] = (h,) + U('<4I', b, h + 8)                    # header, virtual size, rva, raw size, raw offset
h, vs, rva, rs, raw = S['.rdata']
spare = raw + vs + 15 & ~15
end = raw + rs
th, tvs, trva, trs, traw = S['.text']
for old, new in NEW.items():
    at = b.find(b'\0' + old, raw, raw + vs) + 1
    assert at > 0 and b.find(b'\0' + old, at, raw + vs) < 0, 'text not found once: %r' % old
    assert spare + len(new) <= end and not any(b[spare:spare + len(new)]), 'no room'
    b[spare:spare + len(new)] = new
    a, t, hits = at - raw + rva, spare - raw + rva, 0
    for p in range(traw, traw + min(tvs, trs) - 7):
        if b[p] in (0x48, 0x4c) and b[p + 1] == 0x8d and b[p + 2] & 0xc7 == 5 and p - traw + trva + 7 + U('<i', b, p + 3)[0] == a:
            struct.pack_into('<i', b, p + 3, t - (p - traw + trva + 7))
            hits += 1
    print('%-24s used in %d places' % (old[:-1].decode(), hits))
    assert hits
    spare = spare + len(new) + 15 & ~15
struct.pack_into('<I', b, h + 8, max(vs, spare - raw))
open(dst, 'wb').write(b)
