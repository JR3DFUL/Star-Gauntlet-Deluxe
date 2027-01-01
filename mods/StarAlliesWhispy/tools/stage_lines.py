"""stage_lines.py <list file> <Star Allies romfs> : what the staging of a boss's entrance needs (fight/halftone.c), as lines of anims.txt out of the player's own files:
yaml:<file>  <path>=<value>  the settings (colours, place and turn of the name, how the shadow moves);  msg:<label>  <text>  the names and titles;  pane:<layout>:<pane>  x,y,z,rx,ry,rz  where a pane stands by itself;
the plate's own movements (boss_lyt.py) and the lengths of the moving plate behind him"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cnd, yam, msbt, boss_lyt, resec
from arcs import allfiles
from flyt import secs, cs
Y, ARC, LAY, BG = 'Scn/Step/Chara/BossCutIn', 'Step/Body/BossDemo', 'StepBossDemoBossNamePlate', 'Common/Sfx/HalftonePlate/BossDemoBg'

def lines(S):
    R = []
    for f in [Y] + ['Scn/Step/Chara/LastBossDecaySound'] * (os.environ.get('SA_BOSS') in ('void', 'voidex')):      # the last boss: how far each of his sounds carries
        for p, _, k, v in yam.walk(open(S + '/yaml/' + f + '.bin', 'rb').read()): R.append('yaml:%s\t%s=%s\t0\t0' % (f, p.strip('/').replace('/', '.'), ('%g' % v) if k in ('int', 'float') else int(v) if k == 'bool' else v))
    c = cnd.read(open(S + '/param/Step/Rendering/Halftone.cndbin', 'rb').read(), False)      # what the dots and lines look like (sa 1a34c reads the same)
    for x in c['sections']:
        if x[0] != '@HalftoneSetting': continue
        for _, D in x[3]:
            for n, t, _, v in D: R += ['yaml:Halftone\t%s%s=%d\t0\t0' % (n, q, b) for q, b in zip('RGB', v)] if n.endswith('Color') else ['yaml:Halftone\t%s=%s\t0\t0' % (n, ('%.7f' % struct.unpack('<f', v)[0]).rstrip('0').rstrip('.'))]
    for n, w in msbt.read(open(S + '/msg/Eclair/US_English/Name/BossName.msbt', 'rb').read()).items():
        if not n.startswith(('BossName', 'BossTitle')): continue
        t = w.decode('utf-16le').rstrip('\0'); assert '\t' not in t and all(x == '\n' or 32 <= ord(x) < 127 for x in t), n; t = t.replace('\n', '\\n'); assert len(t) < 47, n; R.append('msg:%s\t%s\t0\t0' % (n, t))
    d = allfiles(S + '/lyt/' + ARC + '.arc.cmp')['blyt/%s.bflyt' % LAY]
    for t, o, s in secs(d):
        if t == 'pan1' and cs(d[o + 12:o + 36]) == 'N_Rot': R.append('pane:%s:N_Rot\t%s\t0\t0' % (LAY, ','.join('%g' % x for x in struct.unpack_from('<6f', d, o + 0x2c))))
    d, f, o = resec.secs(BG); names, a, s, _ = o['FMAA']      # the moving plate's own movements
    for i, n in enumerate(names): fl, _, fr = struct.unpack_from('<IIi', d, a + s * i + 0x60); R.append('%s\t%s\t%d\t%d' % (BG, n, fr, fl >> 2 & 1))
    return R

def main(out, S):
    S = S.replace('\\', '/'); R = lines(S); old = open(out, encoding='utf-8').read().split('\n'); new = [x for x in R if x not in set(old)]
    open(out, 'a', newline='\n').write('\n'.join(new) + '\n' if new else ''); print(len(new), 'lines of the entrance'); boss_lyt.main(out, S, ARC + ':' + LAY)
if __name__ == '__main__': main(*sys.argv[1:])
