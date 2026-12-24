#!/usr/bin/env python3
"""rebuild.py CONF CLONE [--prefix P] [--group PART[/GROUP]]... [--leftovers] [BRANCH...] - the branches of every PART/branches.tsv out of the patches
alone, in any clone that has the upstream's history. No fork is needed or asked.

Each commit is made from its patch on its parent, its tree and its id compared with what was recorded: the
same id is the same code, message and history. Nothing in the clone changes but the branches P/BRANCH made
(P: rebuilt) and, with --leftovers, refs/leftovers/ out of the bundles; the working tree is not touched. Ends with 0 only if every one came out the same."""
import argparse, os, subprocess, sys, tempfile
a = argparse.ArgumentParser(); a.add_argument('conf'); a.add_argument('clone'); a.add_argument('--prefix', default='rebuilt')
a.add_argument('--leftovers', action='store_true'); a.add_argument('--group', action='append', default=[]); a.add_argument('branch', nargs='*'); a = a.parse_intermixed_args()
here = os.path.dirname(os.path.abspath(a.conf))
tmp = tempfile.mkdtemp(); env = dict(os.environ, GIT_INDEX_FILE=os.path.join(tmp, 'index'))
def git(*args, data=None, more={}, ok=False):
    r = subprocess.run(['git', '-C', a.clone, *args], input=data, capture_output=True, env=dict(env, **more))
    if r.returncode and not ok: raise RuntimeError('git %s: %s' % (args[0], r.stderr.decode(errors='replace').strip()))
    return r.stdout if r.returncode == 0 else None
def rows(f): return [l.rstrip('\n').split('\t') for l in open(os.path.join(here, f), errors='surrogateescape') if l[0] != '#']
PARTS = [os.path.relpath(d, here) for d, _, f in sorted(os.walk(here)) if 'branches.tsv' in f]
commits = {r[0]: r[:6] + [os.path.join(j, 'commits', r[6]), r[7]] for j in PARTS for r in rows(j + '/commits.tsv')}
want = [b for j in PARTS for b in rows(j + '/branches.tsv') if (not a.group or any((j + '/' + b[0] + '/').startswith(g.rstrip('/') + '/') for g in a.group)) and (not a.branch or b[1] in a.branch)]
if not want: sys.exit('no such branch')
made, bad = {}, {}
def make(c):
    """The commit c in the clone, after its parent."""
    todo = []
    while c in commits and c not in made: todo.append(c); c = commits[c][1]
    if c not in made and git('cat-file', '-e', c + '^{commit}', ok=True) is None: raise RuntimeError('the clone has no ' + c)
    for c in reversed(todo):
        _, parent, tree, who, mail, date, patch, end = commits[c]
        p = os.path.join(here, patch); mail_in = open(p, 'rb').read()
        msg, diff = os.path.join(tmp, 'm'), os.path.join(tmp, 'd')
        info = git('mailinfo', '-k', '--encoding=UTF-8', msg, diff, data=mail_in).decode(errors='surrogateescape')
        info = dict(l.split(': ', 1) for l in info.splitlines() if ': ' in l)
        git('read-tree', parent)
        if os.path.getsize(diff): git('apply', '--cached', '--binary', '--whitespace=nowarn', diff)
        got = git('write-tree').decode().strip()
        if got != tree: raise RuntimeError('%s: tree %s, recorded %s' % (patch, got, tree))
        body = open(msg, 'rb').read(); subject = info['Subject'].encode(errors='surrogateescape')
        text = (subject + b'\n\n' + body).rstrip(b'\n') + b'\n' * int(end)
        new = git('commit-tree', tree, '-p', parent, data=text, more=dict(
            GIT_AUTHOR_NAME=info['Author'], GIT_AUTHOR_EMAIL=info['Email'], GIT_AUTHOR_DATE=info['Date'],
            GIT_COMMITTER_NAME=who, GIT_COMMITTER_EMAIL=mail, GIT_COMMITTER_DATE='@' + date)).decode().strip()
        if new != c: raise RuntimeError('%s: the tree is the same, the commit %s is not' % (patch, new))
        made[c] = 1
for group, name, base, tip, tree, n in want:
    try:
        make(tip); git('update-ref', 'refs/heads/%s/%s' % (a.prefix, name), tip); print('same id   %s  %s (%s commits on %s)' % (tip[:10], name, n, base[:10]))
    except RuntimeError as e: bad[name] = e; print('DIFFERENT %s: %s' % (name, e))
print('%d of %d branches the same, %d commits made from patches' % (len(want) - len(bad), len(want), len(made)))
if a.leftovers:
    for j in sorted({os.path.relpath(d, here) for d, _, f in os.walk(here) if 'leftovers.bundle' in f}):
        try:
            git('fetch', '-q', os.path.join(here, j, 'leftovers.bundle'), '+refs/leftovers/*:refs/leftovers/*')
            got = set(git('for-each-ref', '--format=%(objectname)', 'refs/leftovers/' + j).decode().split()); listed = {r[0] for r in rows(j + '/leftovers.tsv')}
            if got != listed: raise RuntimeError('%d ends, the list has %d' % (len(got), len(listed)))
            git('rev-list', '--objects', '--quiet', '--glob=refs/leftovers/' + j)
            print('leftovers %s: %d ends, all listed, every object there' % (j, len(got)))
        except RuntimeError as e: bad[j] = e; print('DIFFERENT %s: %s' % (j, e))
sys.exit(1 if bad else 0)
