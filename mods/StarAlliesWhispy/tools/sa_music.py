"""sa_music.py <out music.txt> : number, loudness and file of every piece of music, out of Star Allies' sound archive"""
import sys, struct; O = sys.argv[1]; sys.argv = ['x']
import sar
a = sar.Sar(); d = a.d
with open(O, 'w', newline='\n') as o:
    for i in range(2516):
        s = a.sound(i)
        if s['type'] != 0x2201: continue
        p = a.items(0x2106)[s['file']]; t, _, x = struct.unpack_from('<HHI', d, p)
        if t == 0x220d: o.write('%d %d %s\n' % (i, s['vol'], d[p + x:].split(b'\0', 1)[0].decode().replace('/', '\\')))
