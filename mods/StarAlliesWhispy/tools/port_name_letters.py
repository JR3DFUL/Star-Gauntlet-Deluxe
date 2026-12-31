"""The star in the boss's name: the game prepares only the characters listed per language and font in msg/Ark/<language>/Filter.bin.
python port_name_letters.py <Deluxe romfs> <mod romfs> : adds U+2605 to the boss name's fonts, for every language whose texts the mod changes"""
import struct, sys, os, glob
U = struct.unpack_from; DX, OUT = sys.argv[1:3]; STAR = 0x2605
def entries(d):
    n = U('<I', d, 20)[0]
    for k in range(n):
        o = U('<I', d, 24 + 4 * k)[0]; a, c = U('<II', d, o); l = U('<I', d, a)[0]; yield k, o, d[a + 4:a + 4 + l].decode(), list(U('<%dH' % c, d, o + 8))
for lang in sorted({os.path.relpath(p, OUT + '/msg/Ark').split(os.sep)[0] for p in glob.glob(OUT + '/msg/Ark/*/**/*.msbt', recursive=True)}):
    src = DX + '/msg/Ark/%s/Filter.bin' % lang; d = bytearray(open(src, 'rb').read()); old = list(entries(d)); starts = sorted(o for _, o, _, _ in old) + [min(U('<I', d, o)[0] for _, o, _, _ in old)]; done = []
    for k, o, name, ch in old:
        if not (name.startswith(('VDL-LogoG', 'GLB-VDL-LogoG', 'FOT-RodinWanpaku', 'FOT-RodinNTLG'))) or not ch or STAR in ch: continue
        room = (min(s for s in starts if s > o) - o - 8) // 2; new = sorted(ch + [STAR])
        if len(new) > room: done.append(name + ' FULL (%d of %d)' % (len(ch), room)); continue
        struct.pack_into('<I%dH' % len(new), d, o + 4, len(new), *new); done.append(name)
    chk = {n: c for _, _, n, c in entries(d)}; assert all(chk[n] == c or chk[n] == sorted(c + [STAR]) for _, _, n, c in old)
    q = OUT + '/msg/Ark/%s/Filter.bin' % lang; open(q, 'wb').write(d); print(lang, len(d), 'star added to:', done)
