"""port_shadowmap.py <base LandProp.cndbin> <out file> : puts Star Allies' own shadow map settings of the Whispy arena into the room's land settings (same names and meaning in both games)"""
import sys, os; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import cnd; from which import W
SA = __import__('places').SA + '\\map\\Step\\%s.cndbin' % W.get('scene', 'Etc\\Arena\\' + W['room'])
def port(base, out):
    c = cnd.read(open(base, 'rb').read(), True); s = cnd.read(open(SA, 'rb').read(), False)
    V = next({v[0]: v for _, D in x[3] for v in D} for a in ('sections', 'objects') for x in s[a] if x[0] == '@ShadowMap'); n = 0
    for x in c['sections']:
        if x[0] == '@ShadowMap':
            for _, D in x[3]:
                for v in D:
                    assert v[1] == V[v[0]][1]; n += v[3] != V[v[0]][3]; v[3] = V[v[0]][3]
    os.makedirs(os.path.dirname(out), exist_ok=True); open(out, 'wb').write(cnd.write(c)); print('shadow settings changed:', n)
if __name__ == '__main__': port(*sys.argv[1:])
