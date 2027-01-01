"""boss_box.py <Star Allies romfs> <room, as Etc/Arena/Boss20> <out box.bin> : how far the camera and the players may go in that room: left, low, right, high (four numbers) in the script's world, for camera() in sa_host2.c.
The room's file says how many fields wide and high it is; the view stays 5 from the sides, 2.5 from below and 3 from above (sa 1820ec). A WorldCameraLock in the room (Ponkon's) brings a smaller frame with the same margins, and what
counts is what lies in all of them (sa 1825c0, 182838; the players: 1ae810)"""
import struct, sys, os, re
import yam
def locks(d, h):
    for m in re.finditer(b'YAML', d):
        i = m.start(); j = d.rfind(b'XBIN', 0, i)
        if j < 0: continue
        try: v = {x[0]: x[3] for x in yam.walk(d[j:], i - j + 8)}
        except Exception: continue
        if v.get('/kind') != 'WorldCameraLock': continue
        x, y = v['/x'] + v['/area/x'], v['/y'] - v['/area/y']; yield x / 16, (y - v['/area/height']) / 16, (x + v['/area/width']) / 16, y / 16      # sixteen to a field; y is the upper edge and counts upwards like every place in the file (Scn.Step.MaproRect.toWorldRect, sa 245e84)
def box(romfs, room):
    d = open(os.path.join(romfs, 'map', 'Step', *(room + '.dat').split('/')), 'rb').read(); w, h = struct.unpack_from('<2I', d, 96); assert 16 <= w < 2000 and 9 <= h < 2000, (room, w, h); q = [0, 0, w, h]
    n = 0
    for l in locks(d, h): q = [max(q[0], l[0]), max(q[1], l[1]), min(q[2], l[2]), min(q[3], l[3])]; n += 1
    assert n == d.count(b'WorldCameraLock'), (room, n, 'locks'); assert q[2] - q[0] >= 16 and q[3] - q[1] >= 9, (room, q)
    return struct.pack('<4f', q[0] + 5, q[1] + 2.5, q[2] - 5, q[3] - 3)
if __name__ == '__main__':      # two more numbers: how far this room is moved in the script's world (Yggy stands where Whispy does: 16, 1)
    x, y = [float(v) for v in sys.argv[4:6]] or (0, 0); q = struct.unpack('<4f', box(*sys.argv[1:3])); open(sys.argv[3], 'wb').write(struct.pack('<4f', q[0] + x, q[1] + y, q[2] + x, q[3] + y))
