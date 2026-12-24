#!/usr/bin/env python3
"""export.py AROS_TREE - what refs.txt names, out of an AROS clone into this directory.

commits/   one mail patch per commit, for `git am`; the same commit is kept once, whatever branches have it
commits.tsv  commit, parent, tree, committer (name, mail, date), patch, newlines that end the message; parents before children
branches.tsv group, name, base in the upstream, tip, tree of the tip, commits
series/    the order for each branch, readable, for `git am`

Adds to what is there and never removes: a branch gone from the clone stays. rebuild.py is the way back."""
import os, re, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
tree = sys.argv[1]
def git(*a, raw=False):
    r = subprocess.run(['git', '-C', tree, *a], capture_output=True)
    if r.returncode: sys.exit('git %s: %s' % (' '.join(a), r.stderr.decode()))
    return r.stdout if raw else r.stdout.decode(errors='surrogateescape')
def rows(f):
    p = os.path.join(here, f)
    if not os.path.exists(p): return []
    return [l.rstrip('\n').split('\t') for l in open(p, errors='surrogateescape') if l.strip() and l[0] != '#']
UP = 'upstream/master'
commits = {r[0]: r for r in rows('commits.tsv')}; order = [r[0] for r in rows('commits.tsv')]
branches = {(r[0], r[1]): r for r in rows('branches.tsv')}
os.makedirs(os.path.join(here, 'commits'), exist_ok=True)
for line in open(os.path.join(here, 'refs.txt')):
    line = line.split('#')[0].split()
    if not line: continue
    group, name = line[0], line[1]; ref = line[2] if len(line) > 2 else name
    tip = git('rev-parse', ref + '^{commit}').strip()
    base = git('merge-base', UP, tip).strip()
    new = git('rev-list', '--reverse', '--topo-order', '%s..%s' % (base, tip)).split()
    series = []
    for c in new:
        raw, text = git('cat-file', 'commit', c, raw=True).split(b'\n\n', 1); raw = raw.decode(errors='surrogateescape')
        parents = re.findall('^parent (.*)$', raw, re.M)
        if len(parents) != 1: sys.exit('%s in %s is a merge: not a patch' % (c, name))
        if re.search('^(gpgsig|encoding|mergetag)', raw, re.M): sys.exit(c + ': a header that is not kept')
        if c not in commits:
            who, mail, date = re.search('^committer (.*) <(.*)> (.*)$', raw, re.M).groups()
            slug = re.sub('[^a-z0-9]+', '-', git('log', '-1', '--format=%s', c).lower()).strip('-')[:50].strip('-')
            f = '%s-%s.patch' % (c[:12], slug)
            with open(os.path.join(here, 'commits', f), 'wb') as o:
                o.write(git('format-patch', '-1', '--stdout', '-k', '--no-signature', '--no-renames', '--full-index', '--binary', c, raw=True))
            commits[c] = [c, parents[0], re.search('^tree (.*)$', raw, re.M).group(1), who, mail, date, f, str(len(text) - len(text.rstrip(b'\n')))]; order.append(c)
        series.append(commits[c][6])
    branches[group, name] = [group, name, base, tip, git('rev-parse', tip + '^{tree}').strip(), str(len(new))]
    d = os.path.join(here, 'series', group); os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, name.replace('/', '_') + '.txt'), 'w') as o:
        o.write('# %s, on upstream %s\n' % (name, base) + ''.join(s + '\n' for s in series))
with open(os.path.join(here, 'commits.tsv'), 'w', errors='surrogateescape') as o:
    o.write('#commit\tparent\ttree\tcommitter\tmail\tdate\tpatch\tnewlines at the end\n' + ''.join('\t'.join(commits[c]) + '\n' for c in order))
with open(os.path.join(here, 'branches.tsv'), 'w') as o:
    o.write('#group\tname\tupstream base\ttip\ttree\tcommits\n' + ''.join('\t'.join(branches[k]) + '\n' for k in sorted(branches)))
print('%d branches, %d commits' % (len(branches), len(order)))
