"""boss_lyt.py <list file> <Star Allies romfs> <arc>:<layout> ... : how long the animations of a layout are, as lines "lyt:<layout>" of anims.txt, and which layout each of its parts is, as "part:<layout>" lines"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcs import allfiles
from flyt import secs, cs
U = struct.unpack_from
def main(out, S, *L):
    R = []; done = set()
    for x in L:
        a, l = x.split(':'); todo = [l]; F = allfiles(S.replace('\\', '/') + '/lyt/' + a + '.arc.cmp')
        while todo:
            l = todo.pop()
            if l in done or 'blyt/%s.bflyt' % l not in F: continue
            done.add(l)
            for n, d in sorted(F.items()):
                n = n.split('/')[-1]
                if n.endswith('.bflan') and n.startswith(l + '_'): j = d.find(b'pai1'); f, o = U('<HB', d, j + 8); R.append('lyt:%s\t%s\t%d\t%d' % (l, n[len(l) + 1:-6], f, o & 1))
            d = F['blyt/%s.bflyt' % l]
            for t, o, s in secs(d):
                if t != 'prt1': continue
                n, = U('<I', d, o + 84); p = o + 96 + 40 * n; of = cs(d[p:p + 64]); of = of if 'blyt/%s.bflyt' % of in F else of.split('.')[0]; R.append('part:%s\t%s=%s\t0\t0' % (l, cs(d[o + 12:o + 36]), of)); todo.append(of)
    if 'CmnLifeBarTwinkleStarAlliesPanel' in done:      # the ship's name in two lines (2395b4: Step.msbt, HeroPanelTwinkleStarAlliesName), as the friends' names in English
        import msbt
        up, lo = msbt.read(open(S + '\\msg\\Eclair\\US_English\\Step.msbt', 'rb').read())['HeroPanelTwinkleStarAlliesName'].decode('utf-16le').rstrip('\0').split('\n')
        assert (up + lo).isprintable() and max(map(ord, up + lo)) < 256 and max(len(up), len(lo)) < 34; R += ['text:CmnLifeBarTwinkleStarAlliesPanel\tNameText2%s=%s\t0\t0' % x for x in (('Up', up), ('Lo', lo))]
    open(out, 'a', newline='\n').write('\n'.join(R) + '\n'); print(len(R), 'lines')
if __name__ == '__main__': main(*sys.argv[1:])
