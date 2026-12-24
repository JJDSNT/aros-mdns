#!/usr/bin/env python3
"""closing.py CONF CLONE [--rebuild CLEAN] - may the session end? Nothing is changed. 0 only if every answer is yes:

branches     what refs.txt names is kept as the clone has it
leftovers    no commit, stash, file or change of the project is in the clone and worktrees alone (leftovers.py)
integration  every finished correction is in the stack, or said not to be (composition.py), if CONF has [integration]
collect      nothing selected in the projects beside this one is missing here (collect.py), if CONF has [collect]
rebuild      with CLEAN, a clone of the upstream that never had our commits: all of it comes back the same (rebuild.py)
published    the project's own repository is committed and pushed. Ask again after the last push"""
import argparse, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from common import Conf, at
a = argparse.ArgumentParser(); a.add_argument('conf'); a.add_argument('clone'); a.add_argument('--rebuild'); a = a.parse_args()
conf, git = Conf(a.conf), at(a.clone); here = os.path.dirname(os.path.abspath(__file__))
def tool(n, *x):
    r = subprocess.run([sys.executable, os.path.join(here, n), a.conf, *x], capture_output=True, text=True, errors='replace'); return r.returncode == 0, (r.stdout + r.stderr).strip()
def branches():
    kept = {(d, r[0], r[1]): r[3] for d in conf.all for r in conf.rows(d + '/branches.tsv')}; bad = []
    for l in open(os.path.join(conf.dir, 'refs.txt')):
        l = l.split('#')[0].split()
        if not l: continue
        d, g = l[0].rsplit('/', 1); tip = (git('rev-parse', '--verify', '-q', l[-1] + '^{commit}', ok=True) or '').strip(); k = kept.get((('history/' if g in conf.past else '') + d, g, l[1]))
        if not k or (tip and k != tip): bad.append('%s: kept %s, in the clone %s' % (l[1], (k or 'nothing')[:12], tip[:12]))
    return not bad, '\n'.join(bad)
def published():
    p = at(conf.dir); s = p('status', '--porcelain').strip(); u = p('rev-list', '@{u}..HEAD', ok=True)
    return not s and u is not None and not u.strip(), s or ('no upstream branch' if u is None else 'not pushed: ' + ' '.join(u.split()))
todo = [('branches', branches), ('leftovers', lambda: tool('leftovers.py', a.clone)), ('published', published)]
if 'integration' in conf.c: todo.append(('integration', lambda: tool('composition.py', a.clone)))
if 'collect' in conf.c: todo.append(('collect', lambda: tool('collect.py', a.clone)))
if a.rebuild: todo.append(('rebuild', lambda: tool('rebuild.py', a.rebuild, '--leftovers')))
bad = 0
with ThreadPoolExecutor(3) as ex:
    for (n, _), (ok, text) in zip(todo, ex.map(lambda x: x[1](), todo)):
        print('%-12s %s' % (n, 'yes' if ok else 'NO')); bad |= not ok
        if not ok: print('\n'.join('    ' + l for l in text.split('\n')[-30:]))
print('NOT YET' if bad else 'the session may end'); sys.exit(bad)
