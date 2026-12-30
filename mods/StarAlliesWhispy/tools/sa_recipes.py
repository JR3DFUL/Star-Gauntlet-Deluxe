"""sa_recipes.py <recipes.dll, compiled from recipes.c> <out recipes.txt> : every effect number of Star Allies with its file and set, as his own script enters them (the script is run, nothing is guessed)"""
import ctypes, struct, sys
import places
def kinds(b):
    """effect number -> its name in the scripts (Scn.Step.Effect.Kind)"""
    a = b.find(b'EnemyWhispywoodsLeafFallAppleFall'); lo = b.rfind(b'XBIN', 0, a); c = b[lo:lo + struct.unpack_from('<I', b, lo + 8)[0]]; rd = lambda o: struct.unpack_from('<I', c, o)[0]; cl = rd(28); K = {}
    for i in range(rd(cl)):
        k = rd(rd(cl + 4 + 4 * i) + 16)
        for q in range(rd(k)):
            z = rd(k + 4 + 4 * q); s = rd(z); n = rd(s); t = c[s + 4:s + 4 + n] if 0 < n < 120 else c[s:s + 100]; K[t.split(b'\0')[0].decode('latin1')] = rd(z + 4)
    return {v: k for k, v in K.items()}
def main(dll, out):
    L = ctypes.CDLL(dll); LG = ctypes.CFUNCTYPE(None, ctypes.c_char_p); PT = ctypes.CFUNCTYPE(None, ctypes.c_char_p, ctypes.POINTER(ctypes.c_uint64)); files, R, keep = {}, {}, []
    def text(v): return ctypes.string_at(v).decode('latin1')
    def put(name, v):
        h = (name or b'').decode('latin1')
        if '2002049f' in h or '06ff5ae6' in h: files[v[1]] = text(v[2])                                   # a file gets its number
        elif ('77fa2771' in h or '6f442222' in h) and v[3] >> 32: R[v[1]] = v[2], text(v[3]), 'b' if '6f44' in h else 'a'      # an effect: file number, set
    a, b = LG(lambda s: print('  ' + s[:160].decode('latin1'))), PT(put); L.t_log(a)
    for m in ('App', 'Default', 'Step'): d = open(places.SA + '/mint/%s.bin' % m, 'rb').read(); keep.append(d); L.t_load(d, len(d))
    L.t_put(b); assert L.t_run(b'Scn.Step.Effect.Setup', b'Exec(Scn.Step.Effect.SetupProxy,Scn.Step.Effect.Manager,bool)', 1), 'the list of effects was not found'
    K = kinds(keep[-1]); assert len(files) > 50 and len(R) > 1000, (len(files), len(R))
    with open(out, 'w', newline='\n') as f: f.writelines('%d\t%s\t%s\t%s\t%s\n' % (k, files.get(r[0], '?%d' % r[0]), r[1], r[2], K.get(k, '')) for k, r in sorted(R.items()))
    print(len(files), 'files,', len(R), 'effects')
if __name__ == '__main__': main(*sys.argv[1:3])
