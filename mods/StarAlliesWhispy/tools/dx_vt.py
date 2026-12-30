"""dx_vt.py <hex address of a table> [n] : the functions a table (vtable) of the Deluxe program names, from the relocations"""
import struct, sys
f = open(r'C:\Games\KirbyRedream\build\binaries\1.0.0\main.elf', 'rb').read(); a = int(sys.argv[1], 16); n = int(sys.argv[2]) if len(sys.argv) > 2 else 12; R = {}
i = f.find(struct.pack('<QQ', a, 1027)) 
step = 24
import re
for k in range(n):
    q = struct.pack('<QQ', a + 8 * k, 1027); j = f.find(q); d = struct.unpack_from('<Q', f, a + 8 * k + 0x1000)[0]
    print('+%d: %s' % (8 * k, hex(struct.unpack_from('<Q', f, j + 16)[0]) if j >= 0 else 'data ' + hex(d)), end='  ')
print()
