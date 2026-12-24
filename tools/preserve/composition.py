#!/usr/bin/env python3
"""composition.py CONF CLONE [SUM] - is every finished correction in the integrated stack?

Takes each branch of the groups [integration] names and looks whether what it adds and removes is in SUM (by default the newest that
`sums` matches) as well, line by line, since a patch is adapted when it is summed. Below `share` percent it is not there, and has to be in
not-integrated.txt, beside CONF, with the reason, or this ends with 1. So does an entry there that has come in since."""
import os, re, sys
from collections import Counter
from common import Conf, at
conf, git = Conf(sys.argv[1]), at(sys.argv[2]); I = conf.c['integration']
rows = [[g.rsplit('/', 1)[0]] + r for g in I['groups'] for r in conf.rows(g.rsplit('/', 1)[0] + '/branches.tsv') if r[0] == g.rsplit('/', 1)[1]]
isum = lambda n: re.fullmatch(I['sums'], n)
total = sys.argv[3] if len(sys.argv) > 3 else max((r[2] for r in rows if isum(r[2])), key=lambda n: int(isum(n)[1] or 1))
tip = {r[2]: r[4] for r in rows}[total]; base = {r[2]: r[3] for r in rows}[total]
def lines(a, b):
    """Per file, what a..b adds and removes."""
    out, f = {}, None
    for l in git('diff', '--no-renames', '--no-color', a, b).split('\n'):
        if l.startswith('diff --git'): f = l.split(' b/')[-1]
        elif l[:1] in '+-' and l[:3] not in ('+++', '---') and len(re.sub(r'\W', '', l)) > 3: out.setdefault(f, Counter())[l[0] + l[1:].strip()] += 1
    return out
have = lines(base, tip)
excused = {l.split()[0]: l.split(None, 1)[1].strip() for l in open(conf.dir + '/not-integrated.txt') if l.strip() and l[0] != '#'}
bad = 0; print('%s %s' % (total, tip[:10]))
for j, _, name, b, t, tree_, n in rows:
    if isum(name): continue
    w = {f: c for f, c in lines(b, t).items() if not re.search(I.get('ignore', '(?!)'), f)}
    all_ = sum(sum(c.values()) for c in w.values()); there = sum(sum((c & have.get(f, Counter())).values()) for f, c in w.items())
    share = 100 * there // max(all_, 1); missing = share < I.get('share', 90)
    if missing and name in excused: s = 'not in it: ' + excused[name]
    elif missing: s = 'MISSING, and nothing says why'; bad = 1
    elif name in excused: s = 'IN IT, but not-integrated.txt says it is not'; bad = 1
    else: s = 'in it' + ('' if share == 100 else ', adapted')
    print('%4d%%  %-36s %s' % (share, name, s))
sys.exit(bad)
