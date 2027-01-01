"""boss_ui.py <Star Allies romfs> <Deluxe romfs> <out.arc> <arc>:<layout> ... : layouts of a fight from the player's own Star Allies files as one archive for Deluxe (lytpic.c), each with its parts, movements and pictures.
Changed are the version mark, the font's name and the head of the texture container (makeui.py does the same with the countdown). Input and output are game data: they stay on this PC."""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcs import allfiles
from flyt import secs, cs
from pics import table
import port_scenery, makeui, join_bnsh
def own_shaders(v):
    """names of the materials whose colours are mixed by a shader of the archive itself (detailed or written combiner); without it the game falls when the layout is made"""
    U = struct.unpack_from; return [cs(v[q:q + 28]) for t, o, n in secs(v) if t == 'mat1' for q in (o + U('<I', v, o + 12 + 4 * i)[0] for i in range(U('<H', v, o + 8)[0])) if U('<I', v, q + 28)[0] >> 18 & 7]
def main(S, D, out, *L):
    d = allfiles(D.replace('\\', '/') + '/lyt/Step/Body.arc.cmp'); F = {}; pics = []; mix = []; done = set(); U = struct.unpack_from
    for x in L:
        a, l = x.split(':'); s = allfiles(S.replace('\\', '/') + '/lyt/' + a + '.arc.cmp'); todo = [l]; b = s.get('timg/__Combined.bntx'); sh = join_bnsh.of(s)
        if sh and not any(sh[0] == q[0] for q in mix): mix.append(sh)
        if b and not any(b is q[0] for q in pics): pics.append((b, set(table(b)) - {n for _, q in pics for n in q}))
        while todo:
            l = todo.pop(); k = 'blyt/%s.bflyt' % l
            if l in done or k not in s: continue
            done.add(l)
            if own_shaders(s[k]) and not sh: raise SystemExit('boss_ui: %s has materials with shaders of their own (%s) and its archive has none' % (l, ', '.join(own_shaders(s[k])[:4])))
            v = bytearray(makeui.layout(s[k])); F['pinfo/%s.bin' % l] = d['pinfo/ChallengeCountDown.bin']
            for t, o, n in list(secs(v)):
                if t != 'prt1': continue
                m, = U('<I', v, o + 84); p = o + 96 + 40 * m; of = cs(v[p:p + 64])
                if 'blyt/%s.bflyt' % of not in s and '.' in of:      # a part that has one form for each language: the plain one is there
                    q = of.split('.')[0]; v[p:p + len(of)] = q.encode() + bytes(len(of) - len(q)); of = q
                todo.append(of)
            F[k] = bytes(v)
            for n, w in s.items():
                if n.startswith('anim/%s_' % l) and n.endswith('.bflan'): w = bytearray(w); struct.pack_into('<I', w, 8, 0x09000000); F[n] = bytes(w)
    F['timg/__Combined.bntx'] = port_scenery.textures(d['timg/__Combined.bntx'], pics); F['fcpx/%s.bfcpx' % makeui.FONT] = d['fcpx/%s.bfcpx' % makeui.FONT]
    if mix: F['bgsh/__ArchiveShader.bnsh'], F['bgsh/__ArchiveShader.bushvt'] = join_bnsh.join(mix)
    r = makeui.sarc(F); os.makedirs(os.path.dirname(out), exist_ok=True); open(out, 'wb').write(r); print('  boss_ui: %d layouts, %d files, %d pictures, %d bytes' % (len(done), len(F), len(table(F['timg/__Combined.bntx'])), len(r)))
if __name__ == '__main__': main(*sys.argv[1:])
