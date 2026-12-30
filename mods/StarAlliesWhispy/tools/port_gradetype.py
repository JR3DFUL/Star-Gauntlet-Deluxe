"""port_gradetype.py <base ColorGrading.cndbin> <out file> : Star Allies' arena grading is type 1 = only the far picture goes through the far table, the near picture is left as it is.
Both grading shaders run with the same inputs (work/light/sh/grade2.py): his 1 = Deluxe's 2 (his 0 = Deluxe's 6, both tables; his 2 = Deluxe's 8, whole picture)."""
import sys, os; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import cnd
MAP = {0: 6, 1: 2, 2: 8}
def port(base, out):
    s = cnd.read(open(__import__('places').SA + r'\param\Step\Rendering\ColorGrading.cndbin', 'rb').read(), False); c = cnd.read(open(base, 'rb').read(), True)
    t = int.from_bytes(next(v[3] for x in s['objects'] if x[0] == 'Grass_01' for _, D in x[3] for v in D if v[0] == 'Type'), 'little')
    for x in c['objects']:
        if x[0] == 'Log':
            for _, D in x[3]:
                for v in D:
                    if v[0] == 'Type': print('type', int.from_bytes(v[3], 'little'), '->', MAP[t]); v[3] = MAP[t].to_bytes(4, 'little')
    os.makedirs(os.path.dirname(out), exist_ok=True); open(out, 'wb').write(cnd.write(c))
if __name__ == '__main__': port(*sys.argv[1:])
