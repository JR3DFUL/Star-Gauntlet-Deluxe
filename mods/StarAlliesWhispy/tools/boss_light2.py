"""boss_light2.py <light file of the room (bfres)> <light file of the scenery the fight changes to> <out light.bin> : the lights of the two, for light.c: room's own, the other, and both once more (light.c reads four); beside it space.bin: fog (colour, from, to, least, most) and strength of the bloom of both, for space.c"""
import sys, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import boss_light
def last(f): return [s for _, s in boss_light.main(f, None, None) if '@fogparam' in s][-1]
def fog(f): L = last(f); g = L['@fogparam']; return struct.pack('<4f', *g['Color']) + g['StartDist'] + g['EndDist'] + struct.pack('<3f', g['MinRate'], g['MaxRate'], L['@lightbloom']['LightBloomScale'])
def own(f):
    L = [s for _, s in boss_light.main(f, None, None) if '@ambientlightbg' in s]; return boss_light.zone(next((s for s in L if '@cubemap' in s), L[0]))
if __name__ == '__main__':
    a, b, out = sys.argv[1:4]; Z = [own(a), own(b)] * 2; Z = [x for z in Z for x in z]; assert len(Z) == 156; open(out, 'wb').write(struct.pack('<156f', *Z))
    open(os.path.join(os.path.dirname(out), 'space.bin'), 'wb').write(fog(a) + fog(b))
