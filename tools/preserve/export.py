#!/usr/bin/env python3
"""export.py CONF CLONE - what refs.txt, beside CONF (preserve.toml), names, out of a clone into that directory.

PART/commits/      one mail patch per commit, for `git am`; the same commit is kept once, whatever branches have it.
                      The part is that of the files it changes: a branch of one may need patches of another
PART/commits.tsv   commit, parent, tree, committer (name, mail, date), patch, newlines that end the message
PART/branches.tsv  group, name, base in the upstream, tip, tree of the tip, commits
PART/series/GROUP/ the order for each branch, readable, for `git am`

Adds to what is there and never removes: a branch gone from the clone stays. rebuild.py is the way back. Branches of a group that `history` names go to
history/PART; list the active ones first in refs.txt, so that a commit both have is with the active work."""
import os, re, sys
from common import Conf, at
conf, git = Conf(sys.argv[1]), at(sys.argv[2]); here, rows = conf.dir, conf.rows
commits, branches = {}, {}      # commit: [project, row]; (project, group, name): row
for j in conf.all:
    for r in rows(j + '/commits.tsv'): commits[r[0]] = [j, r]
    for r in rows(j + '/branches.tsv'): branches[j, r[0], r[1]] = r
for line in open(os.path.join(here, 'refs.txt')):
    line = line.split('#')[0].split()
    if not line: continue
    (of, group), name = line[0].rsplit('/', 1), line[1]; ref = line[2] if len(line) > 2 else name
    if of not in conf.dirs: sys.exit('no part ' + of)
    past = 'history/' if group in conf.past else ''; here_of = past + of
    tip = git('rev-parse', ref + '^{commit}').strip()
    base = git('merge-base', conf.upstream, tip).strip()
    new = git('rev-list', '--reverse', '--topo-order', '%s..%s' % (base, tip)).split()
    series = []
    for c in new:
        raw, text = git.raw('cat-file', 'commit', c).split(b'\n\n', 1); raw = raw.decode(errors='surrogateescape')
        parents = re.findall('^parent (.*)$', raw, re.M)
        if len(parents) != 1: sys.exit('%s in %s is a merge: not a patch' % (c, name))
        if re.search('^(gpgsig|encoding|mergetag)', raw, re.M): sys.exit(c + ': a header that is not kept')
        if c not in commits:
            who, mail, date = re.search('^committer (.*) <(.*)> (.*)$', raw, re.M).groups()
            slug = re.sub('[^a-z0-9]+', '-', git('log', '-1', '--format=%s', c).lower()).strip('-')[:50].strip('-')
            f = '%s-%s.patch' % (c[:12], slug)
            j = past + conf.part(git('diff-tree', '--no-commit-id', '--name-only', '-r', c).split('\n')[:-1], of); os.makedirs(os.path.join(here, j, 'commits'), exist_ok=True)
            with open(os.path.join(here, j, 'commits', f), 'wb') as o:
                o.write(git.raw('format-patch', '-1', '--stdout', '-k', '--no-signature', '--no-renames', '--full-index', '--binary', c))
            commits[c] = [j, [c, parents[0], re.search('^tree (.*)$', raw, re.M).group(1), who, mail, date, f, str(len(text) - len(text.rstrip(b'\n')))]]
        series.append('%s/commits/%s' % (commits[c][0], commits[c][1][6]))
    branches[here_of, group, name] = [group, name, base, tip, git('rev-parse', tip + '^{tree}').strip(), str(len(new))]
    d = os.path.join(here, here_of, 'series', group); os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, name.replace('/', '_') + '.txt'), 'w') as o:
        o.write('# %s, on upstream %s\n' % (name, base) + ''.join(s + '\n' for s in series))
for j in conf.all:
    if not any(k == j for k, r in commits.values()) and not any(k[0] == j for k in branches): continue
    os.makedirs(os.path.join(here, j), exist_ok=True)
    with open(os.path.join(here, j, 'commits.tsv'), 'w', errors='surrogateescape') as o:
        o.write('#commit\tparent\ttree\tcommitter\tmail\tdate\tpatch\tnewlines at the end\n' + ''.join('\t'.join(r) + '\n' for k, r in commits.values() if k == j))
    with open(os.path.join(here, j, 'branches.tsv'), 'w') as o:
        o.write('#group\tname\tupstream base\ttip\ttree\tcommits\n' + ''.join('\t'.join(branches[k]) + '\n' for k in sorted(branches) if k[0] == j))
    print('%s: %d branches, %d commits' % (j, sum(k[0] == j for k in branches), sum(k == j for k, r in commits.values())))
