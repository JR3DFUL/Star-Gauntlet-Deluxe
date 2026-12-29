"""merge3.py <base dir> <theirs dir> <ours dir> <out dir> : three-way merge of the fight source, word by word (the lines are very long). Prints the conflicts; writes the result to <out dir>, conflicts marked"""
import sys, os, re, subprocess, tempfile
B, T, U, X = sys.argv[1:5]; os.makedirs(X, exist_ok=True); NL = '\u2424'
def enc(p):
    if not os.path.exists(p): return None
    s = open(p, encoding='utf-8', newline='').read().replace('\r\n', '\n'); return '\n'.join(re.findall(r'[A-Za-z0-9_]+ *|' + NL + r' *| +|[^A-Za-z0-9_ ] *', s.replace('\n', NL))) + '\n'
def dec(s): return ''.join(s.split('\n')).replace(NL, '\n')
names = sorted({f for d in (B, T, U) for f in os.listdir(d) if f.endswith(('.c', '.h'))}); bad = 0
for f in names:
    b, t, u = (enc(os.path.join(d, f)) for d in (B, T, U))
    if t is None or t == b: r = u
    elif u is None: r = t
    elif u == b or u == t: r = t
    elif b is None: print('BOTH NEW', f); bad += 1; r = u
    else:
        d = tempfile.mkdtemp(); q = []
        for n, s in (('o', u), ('b', b), ('t', t)): p = os.path.join(d, n); open(p, 'w', encoding='utf-8', newline='').write(s); q.append(p)
        m = subprocess.run(['git', 'merge-file', '-p', '--diff3', *q], capture_output=True); s = m.stdout.decode('utf-8'); L = s.split('\n'); i = 0; r = []
        while i < len(L):
            if L[i].startswith('<<<<<<< '):
                j = i; part = [[], [], []]; k = 0; i += 1
                while not L[i].startswith('>>>>>>> '):
                    if L[i].startswith('||||||| '): k = 1
                    elif L[i] == '=======': k = 2
                    else: part[k].append(L[i])
                    i += 1
                o, bb, tt = (''.join(p).replace(NL, '\n') for p in part); bad += 1; ctx = ''.join(r[-60:]).replace(NL, '\n')[-70:]
                print('CONFLICT %d %s after ...%r\n  base   %r\n  ours   %r\n  theirs %r' % (bad, f, ctx[-60:], bb[:200], o[:260], tt[:260])); r += ['@@OURS%d@@' % bad] + part[0] + ['@@BASE@@'] + part[1] + ['@@THEIRS@@'] + part[2] + ['@@END%d@@' % bad]
            else: r.append(L[i])
            i += 1
        r = '\n'.join(r)
    if r is not None: open(os.path.join(X, f), 'w', encoding='utf-8', newline='').write(dec(r))
print('done, conflicts:', bad)
