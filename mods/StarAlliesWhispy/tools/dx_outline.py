"""dx_outline.py <lo>-<hi> : only calls, compares, branches on them, strings and numbers stored; for a first look"""
import subprocess, sys
o = subprocess.run([sys.executable, r'C:\Games\StarAllies\tools\dx_fn.py', *sys.argv[1:]], capture_output=True, text=True).stdout
for part in o.split('\n'):
    if part.startswith('=='): print(part); continue
    r = []
    for q in part.split('; '):
        w = q.split(' ', 2)
        if len(w) < 2: continue
        if w[1] in ('bl', 'blr', 'br', 'ret', 'cmp', 'tbz', 'tbnz', 'cbz', 'cbnz', 'b') or w[1].startswith('b.') or '"' in q or '=[' in w[1]: r.append(q)
    print('; '.join(r))
