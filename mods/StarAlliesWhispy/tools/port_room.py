"""port_room.py <dump romfs> <out romfs> : the room of the fight. Star Allies' floor is open over the whole width (map/Step/Etc/Arena/Boss01.dat: one flat floor, 127 cells) and only the edge of
the picture stops the players; Deluxe's room of the same place has walls five and six cells deep, which stand inside Star Allies' wider picture. Here they are taken out of a copy of the user's own file."""
import struct, sys, os
R = 'map/Step/Other/Arena/Boss01.bin'
def convert(src, out):
    d = bytearray(open(os.path.join(src, R), 'rb').read()); q, = struct.unpack_from('<I', d, 0x20); assert d[:4] == b'XBIN'
    at, w, h = struct.unpack_from('<3I', d, 0x6c); assert (at, w, h) == (112, 34, 40), 'another room than expected'
    g = 0x78; cell = lambda x, y: g + 4 * (y * w + x); n = 0
    assert [struct.unpack_from('<I', d, cell(x, 9))[0] & 1 for x in (0, 3, 4, 26, 28, 33)] == [1, 1, 0, 0, 1, 1], 'walls not where they were'
    floor = struct.unpack_from('<I', d, cell(10, 3))[0]
    for x in (*range(4), *range(27, w)):
        for y in range(4, 21):
            n += struct.unpack_from('<I', d, cell(x, y))[0] != 0; struct.pack_into('<I', d, cell(x, y), 0)
        struct.pack_into('<I', d, cell(x, 3), floor)
    for y in range(4, 18):                       # Deluxe's own ladder and ledge, unseen in his forest
        for x in range(4, 27): n += struct.unpack_from('<I', d, cell(x, y))[0] != 0; struct.pack_into('<I', d, cell(x, y), 0)
    p = os.path.join(out, R); os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'wb').write(d); return n
if __name__ == '__main__': print(convert(*sys.argv[1:3]), 'wall cells opened')
