"""port_surface.py <script.py> <its arguments...> : runs a converter (port_stage.py, port_whispy.py, port_scenery users) with Star Allies' whole third target taken over.
Or, inside a converter: import port_surface  (replaces port_whispy.patch_geometry).

His lighting reads from the third target: r bits 0-2 edge light strength k, bits 4-6 its width q; g high 4 bits ambient occlusion /15, low 4 bits metal /15; a bits 1-2 light number, bits 3-7 roughness /31.
The first conversion kept roughness and light number only and wrote Deluxe's fixed AO (leaves 0.7, trunk 0.9, face 0.01) where every surface of the arena has 1.0.
Now AO and metal go into Deluxe's own fields. Deluxe has no edge light field: his lighting multiplies all light with 1 + 2k/7 * (1 - N.V)^(8 * 2^(-3q/7)) (measured in his shader, work/light/sh/rimf.py),
so the surface colour gets that factor. V is taken straight along z (the arena's locked camera looks along z)."""
import sys, struct, os
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); import port_whispy as pw
P, U = struct.pack_into, struct.unpack_from
MIRROR = os.environ.get('SA_BOSS') in ('void', 'voidex')      # only the last fight has a mirror floor
_r = 0x70000
fmul = lambda rd, ra, rb: 0x5C68 << 48 | _r | rb << 20 | ra << 8 | rd
faddi = lambda rd, ra, v, neg=0, sat=0: 0x3858 << 48 | _r | (pw.bits(v) >> 12 & 0x7ffff) << 20 | (pw.bits(v) >> 31) << 56 | neg << 48 | sat << 50 | ra << 8 | rd      # +-ra + number
mufu = lambda rd, ra, op: 0x5080 << 48 | _r | op << 20 | ra << 8 | rd                                                            # 2 = 2^x, 3 = log2
rro = lambda rd, rb: 0x5C90 << 48 | _r | 1 << 39 | rb << 20 | rd                                                                 # makes a number ready for 2^x
def patch_geometry(code, z):
    code = bytearray(code); ex = [p for p in pw.words(code) if U('<Q', code, p)[0] == pw.EXIT]; assert len(ex) == 1, 'one end expected, found %d' % len(ex); b, f, m, s = pw.bfe, pw.u2f, pw.fmuli, pw.imm
    at = pw.append(code, [b(16, 8, 0, 3), f(16, 16), m(16, 16, 2 / 7), b(17, 8, 4, 3), f(17, 17), m(17, 17, -3 / 7), faddi(17, 17, 3.0), rro(17, 17), mufu(17, 17, 2),      # strength, exponent
                          faddi(18, 2, 1.0, neg=1, sat=1), mufu(18, 18, 3), fmul(18, 18, 17), rro(18, 18), mufu(18, 18, 2), fmul(16, 16, 18), faddi(16, 16, 1.0),               # 1 + strength * edge
                          fmul(4, 4, 16), fmul(5, 5, 16), fmul(6, 6, 16),
                          *([b(19, 8, 3, 1), pw.shl(19, 19, 1)] if MIRROR else []),      # r bit 3: a mirror (the light step takes the mirrored picture there); Deluxe has it as bit 1 of the last number
                          b(8, 11, 3, 5), b(11, 11, 1, 2), f(8, 8), m(8, 8, 1 / 31), pw.shl(11, 11, 2), pw.addi(11, 11, 33), *([pw.add(11, 11, 19)] if MIRROR else []), f(11, 11), m(11, 11, 1 / 255),
                          b(10, 9, 4, 4), f(10, 10), m(10, 10, 1 / 15), b(9, 9, 0, 4), f(9, 9), m(9, 9, 1 / 15), s(16, 0), s(17, 0), s(18, 0), s(19, 0), pw.EXIT])
    P('<Q', code, ex[0], pw.bra(ex[0], at)); P('<I', code, 0x48, 0xfffff); return code
pw.patch_geometry = patch_geometry
if __name__ == '__main__':
    import runpy; sys.argv = sys.argv[1:]
    if os.path.basename(sys.argv[0]) == 'port_whispy.py':            # the module itself is the program
        import fres; a, b_ = fres.load(sys.argv[1]), fres.load(sys.argv[2]); r = pw.port(a, b_); z = pw.pack(r); open(sys.argv[3], 'wb').write(z); print('written', len(r), 'packed', len(z))
    else: runpy.run_path(sys.argv[0], run_name='__main__')
