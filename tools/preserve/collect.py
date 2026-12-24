#!/usr/bin/env python3
"""collect.py CONF CLONE [--write] - work on this project's subject done inside other projects, into [collect] `into` of CONF.

Reads the repositories beside this one that select.txt names (git objects only; nothing there is changed): the main branch and those `branches` matches, and what
was deleted from their history. A file is taken if select.txt says so, or if nothing there fits it and its name matches `name`; one that CLONE has
byte for byte is not, since leftovers.py answers for all CLONE has. Written: PROJECT/PATH as in the project's main branch,
PROJECT@BRANCH/PATH for another content of it elsewhere, PROJECT@deleted/PATH; and MANIFEST.tsv: project, commit, path, blob, what became of it.
Files are kept as they are: `git hash-object` gives the blob of the manifest. Without --write it only says what is not kept yet, and
ends with 1 if there is something."""
import fnmatch, os, re, sys
from common import Conf, at
conf, clone, write = Conf(sys.argv[1]), at(sys.argv[2]), '--write' in sys.argv; C = conf.c['collect']
here = os.path.normpath(os.path.join(conf.dir, C['into'])); beside = os.path.dirname(at(conf.dir)('rev-parse', '--show-toplevel').strip())
BR = re.compile(C.get('branches', '.')); NAME, WORD, FEW = re.compile(C['name']), re.compile(C['word'].encode()), C.get('few', 8)
def git(d, *a, data=None): return at(d).raw(*a, data=data)
rules = {}
for l in open(os.path.join(here, 'select.txt')):
    l = l.split('#')[0].split()
    if l: rules.setdefault(l[0], []).append((l[1][0] == '+', l[1][1:]))
def chosen(p, path):
    r = None
    for yes, glob in rules[p]:
        if fnmatch.fnmatchcase(path, glob): r = yes
    return r
old = {}
if os.path.exists(os.path.join(here, 'MANIFEST.tsv')):
    for l in open(os.path.join(here, 'MANIFEST.tsv')):
        if l[0] != '#': r = l.rstrip('\n').split('\t'); old[r[0], r[2], r[3]] = r
rows, news = dict(old), []
for p in rules:
    d = os.path.join(beside, p)
    if not os.path.isdir(d): print('not here: ' + p); continue
    refs = ['HEAD'] + [r for r in git(d, 'for-each-ref', '--format=%(refname)', 'refs/heads', 'refs/remotes').decode().split() if not r.endswith('/HEAD') and BR.search(re.sub('^refs/(heads|remotes/origin)/', '', r))]
    found, main = {}, set()                 # (path, blob): place, commit
    for r in refs:
        c = git(d, 'rev-parse', '--short=12', r).decode().strip()
        for l in git(d, 'ls-tree', '-r', '-z', r).decode(errors='surrogateescape').split('\0'):
            if not l: continue
            meta, path = l.split('\t', 1); mode, kind, blob = meta.split()
            if kind != 'blob' or mode == '120000': continue
            if r == 'HEAD': main.add(path)
            place = p if r == 'HEAD' else '%s@%s' % (p, re.sub('^refs/(heads|remotes/origin)/', '', r).replace('/', '_'))
            found.setdefault((path, blob), (place, c))
    c = None
    for l in git(d, 'log', '--all', '--raw', '--no-renames', '--no-abbrev', '--format=C%h').decode(errors='surrogateescape').split('\n'):
        if l[:1] == 'C': c = l[1:]; continue
        m = re.match(r':\d+ \d+ (\w+) \w+ D\t(.*)', l)
        if m and NAME.search(m[2]) and m[2] not in main: found.setdefault((m[2], m[1]), (p + '@deleted', c))
    ids = sorted({b for _, b in found})
    out = clone.raw('cat-file', '--batch-check', data='\n'.join(ids).encode()).decode()
    inclone = {l.split()[0] for l in out.split('\n') if l and not l.endswith('missing')}
    out, pos, body = git(d, 'cat-file', '--batch', data=('\n'.join(ids) + '\n').encode()), 0, {}
    for b in ids:
        e = out.index(b'\n', pos); n = int(out[pos:e].split()[2]); body[b] = out[e + 1:e + 1 + n]; pos = e + 2 + n
    count = {}; seen = {}
    for (path, b), (place, c) in found.items():
        yes = chosen(p, path); hits = len(WORD.findall(body[b])) if b'\0' not in body[b][:4000] else 0
        if yes is None and not NAME.search(path) and hits < FEW: continue
        if b in inclone: what = 'in the clone'
        elif yes is False or (yes is None and not NAME.search(path)): what = 'left, %d mentions' % hits
        elif b in seen: what = 'kept as ' + seen[b]
        else: what = 'kept'; seen[b] = place + '/' + path
        count[what.split(',')[0].split(' as ')[0]] = count.get(what.split(',')[0].split(' as ')[0], 0) + 1
        key = (p, path, b)
        if what == 'in the clone' or yes is False: continue         # answered for elsewhere, or decided: only counted
        if key in old and (what[:4] == old[key][4][:4]): continue
        if what[:4] == 'kept': news.append(place + '/' + path)
        rows[key] = [p, c, path, b, what if what != 'kept' else 'kept in ' + place]
        if what == 'kept' and write:
            f = os.path.join(here, place, path); os.makedirs(os.path.dirname(f), exist_ok=True); open(f, 'wb').write(body[b])
    print(p, count)
if write:
    with open(os.path.join(here, 'MANIFEST.tsv'), 'w', errors='surrogateescape') as o:
        o.write('#project\tcommit\tpath\tblob\twhat became of it\n' + ''.join('\t'.join(rows[k]) + '\n' for k in sorted(rows)))
    print('%d new files' % len(news))
elif news:
    print('NOT KEPT YET, %d:' % len(news)); print('\n'.join('  ' + n for n in sorted(news)[:40])); sys.exit(1)
else: print('everything selected is kept')
