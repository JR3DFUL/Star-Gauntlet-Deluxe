"""lift_dyna.py <repo folder> <dump folder of Star Allies (exefs, romfs)> <work folder> <out sa_dyna_gen.h> : the original's own arithmetic of swinging parts (hair, capes, vines: Dynamics.Dynamics), made into C on
the player's PC out of the player's own program, with the project's own translator (tools/lifter/recomp.py). Nothing of it is kept in the project.
What it needs of the engine (finding a bone, memory, the hand-set table of a model) is not translated: fight/dyna.c answers that with Deluxe's models, whose bone tables lie the same way."""
import glob, os, re, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cnd
B = 0x7100000000
ROOTS = {0x26804: 'make', 0x26c08: 'step', 0x26e08: 'able', 0x26e14: 'use_speed', 0x26e80: 'speed'}
# engine functions that fight/dyna.c answers
HOST = {0x4ce98: 'edits', 0x4bef8: 'find', 0x50770: 'handle', 0x26e94: 'handle_set', 0x9f8b4: 'alloc', 0x74f34: 'none', 0x74f50: 'none', 0x508c0: 'parent', 0x50828: 'name'}


def system(folder, want):
    """the values of named constants out of the system library that lies beside the program"""
    import lz4.block
    found = {}
    for n in ('sdk', 'subsdk0', 'subsdk1'):
        p = os.path.join(folder, n)
        if not os.path.isfile(p) or not want - set(found): continue
        d = open(p, 'rb').read(); flags, = struct.unpack_from('<I', d, 12); segs = []
        for i, (h, c) in enumerate(((0x10, 0x60), (0x20, 0x64), (0x30, 0x68))):
            o, at, size = struct.unpack_from('<III', d, h); packed, = struct.unpack_from('<I', d, c); raw = d[o:o + packed]
            segs.append((at, lz4.block.decompress(raw, uncompressed_size=size) if flags >> i & 1 else raw))
        mem = bytearray(max(a + len(r) for a, r in segs))
        for a, r in segs: mem[a:a + len(r)] = r
        mod, = struct.unpack_from('<I', mem, 4); o = mod + struct.unpack_from('<i', mem, mod + 4)[0]; tag = {}
        while True:
            t, v = struct.unpack_from('<qQ', mem, o); o += 16
            if not t: break
            tag.setdefault(t, v)
        for i in range((tag[5] - tag[6]) // 24):
            q, info, _, sect, v, size = struct.unpack_from('<IBBHQQ', mem, tag[6] + 24 * i)
            if not sect or not size: continue
            k = bytes(mem[tag[5] + q:mem.index(b'\0', tag[5] + q)]).decode('latin1')
            if k in want: found[k] = struct.unpack_from('<%dI' % ((size + 3) // 4), mem, v)
    return found


def settings(romfs):
    """param/Common/Dynamics/*.cndbin: how stiff, how fast, how far, per bone"""
    nodes, files = [], []; num = lambda b: struct.unpack('<f', b)[0]; vals = lambda s: {x[0]: x[3] for g in s[3] for x in g[1]}
    for p in sorted(glob.glob(os.path.join(romfs, 'param', 'Common', 'Dynamics', '*.cndbin'))):
        c = cnd.read(open(p, 'rb').read(), False); g = [num(vals(s)['Gravity']) for s in c['sections'] if s[0] == '@GravityParam']; at = len(nodes)
        for s in c['objects']:
            v = vals(s); nodes.append('{"%s", {%s}}' % (v['NodeName'], ', '.join('%.9e' % num(v[k]) for k in ('Flexibility', 'Restitutive', 'TwistRestitutive', 'AvBrake', 'AvBrakeWater', 'AvTerminal', 'Constraint'))))
        files.append('{"param/Common/Dynamics/%s", %.9e, %d, dy_node + %d}' % (os.path.basename(p), g[0] if g else 0, len(nodes) - at, at))
    return 'typedef struct { const char *name; float v[7]; } DyNode; typedef struct { const char *path; float grav; int n; const DyNode *p; } DyFile;\nstatic const DyNode dy_node[] = {%s};\n#define DY_FILES %d\nstatic const DyFile dy_file[] = {%s};\n' % (',\n'.join(nodes), len(files), ',\n'.join(files))


def main():
    repo, dump, work, out = sys.argv[1:5]; prog = os.path.join(dump, 'exefs', 'main'); os.makedirs(work, exist_ok=True); elf = os.path.join(work, 'main.elf')
    if not os.path.isfile(elf) or os.path.getmtime(elf) < os.path.getmtime(prog):
        r = subprocess.run([sys.executable, os.path.join(repo, 'tools', 'extract', 'nso2elf.py'), prog, elf], capture_output=True, text=True)
        if r.returncode: sys.exit('the program of Star Allies could not be read: ' + r.stderr[-300:])
    os.environ['RECOMP_BIN'] = work; sys.path.insert(0, os.path.join(repo, 'tools', 'lifter')); import recomp
    tmp = os.path.join(work, 'dyna_raw.c'); recomp.cmd_lift(tmp, [B + a for a in ROOTS], {B + a: n for a, n in HOST.items()})
    t = open(tmp).read(); t = t[t.index('#include "runtime.h"') + 20:]
    imp = sorted(set(re.findall(r'\bimp_(\w+)\(c\)', t)))
    pages = sorted(set(int(x, 16) for x in re.findall(r'\(uint64_t\)\(0x(71[0-9a-f]{8})ULL\)', t)))      # constants of the program that the arithmetic reads
    img = recomp.IMG; used = {}; far = []
    for i in range(recomp.RELASZ // 24):      # places in those pages that point at constants of the system library
        o, info, _ = struct.unpack_from('<QQq', img, recomp.FILE_OFF + recomp.RELA + i * 24)
        if info & 0xffffffff == 0x401 and B + (o & ~0xfff) in pages:
            q = recomp.FILE_OFF + recomp.STRTAB + struct.unpack_from('<I', img, recomp.FILE_OFF + recomp.SYMTAB + (info >> 32) * 24)[0]; far.append((o, img[q:img.index(b'\0', q)].decode()))
    read = set()
    for p in pages:
        for m in re.finditer(r'c->x\[(\d+)\] = \(uint64_t\)\(0x%xULL\);' % p, t):
            n = re.search(r'c->x\[%s\] \+ (?:\(uint64_t\))?(\d+)U?LL' % m[1], t[m.end():m.end() + 2500]); read.add(p - B + int(n[1]) if n else 0)
    far = [(o, n) for o, n in far if o in read]; const = system(os.path.dirname(prog), {n for _, n in far}); miss = {n for _, n in far} - set(const)
    if miss: sys.exit('constants of the system library not found: ' + ' '.join(sorted(miss)))
    for p in pages:
        used[p] = img[recomp.FILE_OFF + p - B:recomp.FILE_OFF + p - B + 4096]; t = t.replace('(uint64_t)(0x%xULL)' % p, '(uint64_t)(uintptr_t)pg_%x' % (p - B))
    t = re.sub(r'^void ([fh]_)', r'static void \1', t, flags=re.M); t = re.sub(r'^void imp_\w+\(Ctx \*c\);\n', '', t, flags=re.M); t = re.sub(r'^void call_indirect', 'static void call_indirect', t, flags=re.M)
    with open(out, 'w', newline='\n') as f:
        f.write('/* made by tools/lift_dyna.py from the player\'s own Star Allies: do not keep, do not give away */\n')
        for p, d in used.items(): f.write('static uint32_t __attribute__((aligned(16))) pg_%x[1024] = {%s};\n' % (p - B, ','.join('0x%x' % int.from_bytes(d[i:i + 4], 'little') for i in range(0, 4096, 4))))
        for i, n in enumerate(sorted(const)): f.write('static const uint32_t __attribute__((aligned(16))) far_%d[] = {%s};      /* %s */\n' % (i, ','.join('0x%x' % v for v in const[n]), n))
        f.write('static void dy_init(void) {%s }\n' % ''.join(' wr64((uint64_t)(uintptr_t)pg_%x + %d, (uint64_t)(uintptr_t)far_%d);' % (o & ~0xfff, o & 0xfff, sorted(const).index(n)) for o, n in far))
        f.write(settings(os.path.join(dump, 'romfs')))
        f.write(t)
        for a, n in ROOTS.items(): f.write('static void dy_%s(Ctx *c) { f_%x(c); }\n' % (n, B + a))
    print('imports', ' '.join(imp)); print('pages', ' '.join('%x' % (p - B) for p in pages))


main()
