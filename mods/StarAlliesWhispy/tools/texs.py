import sys, struct, io
import fres, mdl, geo
from PIL import Image, ImageStat
U = mdl.U
def tex(d):
    f = fres.F(d); b = d.find(b'BNTX'); t = b + 0x20; cnt, = U(d, 'I', t + 4); arr = f.q(t + 8); r = []
    for i in range(cnt):
        p = b + f.q(b + arr + 8 * i)
        mips, = U(d, 'H', p + 0x16); fmt, = U(d, 'I', p + 0x1c); w, h = U(d, 'ii', p + 0x24); lay, = U(d, 'I', p + 0x34); size, = U(d, 'I', p + 0x50)
        r.append(dict(name=f.str(b + f.q(p + 0x60)), p=p, fmt=fmt, w=w, h=h, mips=mips, bh=lay & 7, size=size, data=b + f.q(b + f.q(p + 0x70))))
    return r
def deswizzle(d, t):
    bpb = 8 if t['fmt'] >> 8 in (0x1a, 0x1d) else 16; W, H = (t['w'] + 3) // 4, (t['h'] + 3) // 4; bh = 1 << t['bh']
    pitch = (W * bpb + 63) // 64; out = bytearray(W * H * bpb); gob = 512 * bh; o0 = t['data']
    for y in range(H):
        for x in range(W):
            X = x * bpb; o = o0 + (y // (8 * bh)) * pitch * gob + (X // 64) * gob + (y % (8 * bh)) // 8 * 512
            a, yy = X % 64, y % 8
            o += ((a % 64) // 32) * 256 + (yy % 8) // 2 * 64 + ((a % 32) // 16) * 32 + (yy % 2) * 16 + a % 16
            k = (y * W + x) * bpb; out[k:k + bpb] = d[o:o + bpb]
    return bytes(out)
def image(d, t):
    dxgi = {0x1a: 71, 0x1c: 77, 0x1d: 80, 0x1e: 83, 0x20: 98}[t['fmt'] >> 8]
    h = struct.pack('<4s7I44x', b'DDS ', 124, 0x81007, t['h'], t['w'], 0, 0, 1) + struct.pack('<2I4s5I', 32, 4, b'DX10', 0, 0, 0, 0, 0) + struct.pack('<5I', 0x1000, 0, 0, 0, 0) + struct.pack('<5I', dxgi, 3, 0, 1, 0)
    im = Image.open(io.BytesIO(h + deswizzle(d, t))); im.load(); return im
if __name__ == '__main__':
    for n in ('dx', 'sa'):
        d = open(S + '\\' + n + '_model.bin', 'rb').read(); f = fres.F(d); print('=====', n, 'texture averages')
        for t in tex(d):
            im = image(d, t); st = ImageStat.Stat(im); print('  %-36s %s mean %s spread %s range %s' % (t['name'], im.mode, [round(x) for x in st.mean], [round(x) for x in st.stddev], im.getextrema()))
        m = mdl.M(d); mats = m.mats; print('  materials')
        for i, nm in enumerate(mats):
            o = m.ma + i * m.ms; k = 0 if f.new else 8
            # render infos: dict at +18 (v9) / +20 (v8)
            rd = f.dic(f.q(o + (0x18 if f.new else 0x20))); print('   ', i, nm, len(rd))
            tn = f.q(o + (0x20 if f.new else 0x30)); nt = U(d, 'B', o + (0x94 if f.new else 0xa8) + 0)[0]
            for p in range(8 + k, m.ms - 0x20, 8):
                a = f.q(o + p)
                if not 0 < a < len(d) - 64: continue
                try: L = [f.str(f.q(a + 8 * j)) for j in range(12)]
                except Exception: L = []
                    
                for j, x in enumerate(L):
                    if '_BaseColor' in x or '_MRA' in x or '_Normal' in x or x in [t['name'] for t in tex(d)] : print('       tex slot', hex(p), j, x)

