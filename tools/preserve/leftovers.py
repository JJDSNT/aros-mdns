#!/usr/bin/env python3
"""leftovers.py CONF CLONE [--write] - what would be lost with the clone, that neither the upstream nor the kept patches have:

commits  on any branch, stash or worktree, or that only the reflog or nothing at all names any more; also those of the further `clones`
files    git was given (`git add`) and no commit has
changes  not committed, in every worktree, and files git was never told of that look like source
It says so and ends with 1. With --write it puts them into history/PART/leftovers.bundle (of a part in custody: PART/) and lists them in leftovers.tsv, beside those
already there: history, not contributions. A commit whose every line the upstream has had, or something kept has, is superseded and only
counted. The lines nothing else has point to what to look at: `few` in CONF is how many it takes to be kept, superseded.txt, beside it, what was
read and judged of no more use, with the reason; leftovers.tsv says how many each has. A bundle keeps a commit as it is, merges too. Files no commit has, and changes, get a commit made for
them, called `preserve: ...`. The clones and worktrees are only read. rebuild.py --leftovers is the way back."""
import collections, os, re, shutil, subprocess, sys, tempfile, time
from common import Conf, Git, at
conf, src, write = Conf(sys.argv[1]), at(sys.argv[2]), '--write' in sys.argv; L = conf.c.get('leftovers', {})
sys.stdout.reconfigure(errors='replace')
tmp = tempfile.mkdtemp(); t = Git('--git-dir', tmp + '/c.git')
who = dict(GIT_AUTHOR_NAME='preserve', GIT_AUTHOR_EMAIL='preserve@localhost', GIT_COMMITTER_NAME='preserve', GIT_COMMITTER_EMAIL='preserve@localhost')
def added(g, *a, data=None):
    """Of each commit the lines it adds in the project's files, white space and lines of less than three letters apart."""
    out, h, n = {}, None, 0
    p = subprocess.Popen(['git', *g.where, 'log', '--no-color', '--no-renames', '-p', '-U0', '-m', '--first-parent', '--format=%x01%H', *a, '--', *L.get('paths', ['.'])], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    p.stdin.write(data or b''); p.stdin.close()
    for l in p.stdout:
        if l[:1] == b'\1': h = l[1:-1].decode(); out[h] = set()
        elif l[:1] == b'+' and l[:3] != b'+++' and len(re.findall(rb'\w', l)) > 2: out[h].add(hash(re.sub(rb'\s+', b'', l[1:])))
    return out
def lost(g): return [l.split()[1:] for l in (g('fsck', '--no-reflogs', '--unreachable', '--no-progress', ok='any') or '').split('\n') if l.startswith('unreachable')]
def snapshot(w, files, parent):
    """A commit of the state of `files` in the worktree w, in the temporary clone."""
    ix = dict(GIT_INDEX_FILE=tmp + '/ix', GIT_WORK_TREE=w); t('read-tree', parent, env=ix)
    subprocess.run(['git', '--git-dir', tmp + '/c.git', 'update-index', '--add', '--remove', '-z', '--stdin'], cwd=w, check=True, input='\0'.join(files).encode(errors='surrogateescape'), env=dict(os.environ, **ix))
    return t('write-tree', env=ix).strip()
try:
    up = src('rev-parse', conf.upstream).strip(); inup = set(src('rev-list', up).split())
    common = src('rev-parse', '--path-format=absolute', '--git-common-dir').strip()
    subprocess.run(['git', 'clone', '-q', '--shared', '--bare', '--no-tags', common, tmp + '/c.git'], check=True); t('config', 'gc.auto', '0')
    # what is kept
    kept = {r[0] for d in conf.all for r in conf.rows(d + '/commits.tsv')}
    for d in conf.all:
        if os.path.exists(os.path.join(conf.dir, d, 'leftovers.bundle')): t('fetch', '-q', os.path.join(conf.dir, d, 'leftovers.bundle'), '+refs/leftovers/*:refs/leftovers/*')
    had = t('rev-list', '--glob=refs/leftovers', '--not', up).split(); kept |= set(had)
    trees = {r[2] for d in conf.all for r in conf.rows(d + '/commits.tsv')} | (set(t('log', '--glob=refs/leftovers', '--format=%T', '--not', up).split()) if had else set())
    old = set(t('rev-list', '--objects', '--glob=refs/leftovers', '--not', up).replace('\n', ' ').split()) if had else set()
    # commits
    names, every, loose, places = collections.defaultdict(list), set(), [], []
    for n, c in enumerate([sys.argv[2], *map(os.path.expanduser, L.get('clones', []))]):
        if not os.path.isdir(c): print('not here: ' + c); continue
        g = at(c); start = []
        for l in g('for-each-ref', '--format=%(objectname) %(objecttype) %(*objectname) %(refname)').split('\n'):
            if not l or l.split()[-1].startswith('refs/remotes/upstream/'): continue
            h, kind, *r = l.split(' '); h = r[0] or h
            if n == 0 or not r[-1].startswith('refs/tags/'): start.append(h); names[h].append(r[-1].replace('refs/heads/', '').replace('refs/remotes/', ''))
        for l in (g('stash', 'list', '--format=%H %gs') or '').split('\n'):
            if l: start.append(l.split()[0]); names[l.split()[0]].append('stash: ' + l.split(' ', 1)[1])
        start += re.findall('^HEAD (.*)$', g('worktree', 'list', '--porcelain'), re.M)
        if n:                                           # another store: bring what the main one has not
            it = [x for x in lost(g) if x[0] == 'commit']; ids = {x[1] for x in it} | set(g('rev-list', '--stdin', data='\n'.join(start).encode()).split())
            miss = {l.split()[0] for l in src('cat-file', '--batch-check', data='\n'.join(ids).encode()).split('\n') if l.endswith('missing')}
            pack = g.raw('pack-objects', '--stdout', '--revs', '-q', data=('\n'.join(miss) + '\n--not\n' + '\n'.join(h for h in [up] if g('cat-file', '-e', h, ok=True) is not None) + '\n').encode()) if miss else b''
            if pack: t('index-pack', '--stdin', '--fix-thin', data=pack)
            every |= miss
        else:
            every |= set(g('rev-list', '--stdin', data='\n'.join(start + ['^' + up]).encode()).split())
            l = lost(g); every |= {x[1] for x in l if x[0] == 'commit'}; loose = {x[1] for x in l if x[0] == 'blob'}
        places += [p for p in re.findall('^worktree (.*)$', g('worktree', 'list', '--porcelain'), re.M) if os.path.isdir(p)]
    new = every - kept - inup; info, par, found = {}, set(), collections.defaultdict(list)
    for l in t('log', '--no-walk', '--stdin', '--format=%H%x09%P%x09%cs%x09%s', data='\n'.join(new).encode()).split('\n') if new else []:
        if l: h, p, day, s = l.split('\t', 3); info[h] = (day, s); par |= set(p.split())
    for h in {*(new - par), *(h for h in names if h in new)}:
        found[conf.part(t('diff-tree', '--no-commit-id', '--name-only', '-r', '-m', '--first-parent', h).split('\n')[:-1])].append(h)
    # of those that are this project's, the ones with something of their own
    own, gone, seen = {}, 0, set()
    if loose or any(conf.mine(p) for p in found):
        seen = {hash(re.sub(rb'\s+', b'', l)) for l in src.raw('grep', '-hI', '-e', '', up, '--', *L.get('paths', ['.'])).split(b'\n')}
        seen = seen.union(*added(src, *(['--since=' + L['since']] if 'since' in L else []), up).values(), *added(t, '--no-walk', '--stdin', data='\n'.join(k for k in kept if t('cat-file', '-e', k, ok=True) is not None).encode()).values())
        judged = [l.split()[0] for l in open(conf.dir + '/superseded.txt') if l[0] not in '#\n'] if os.path.exists(conf.dir + '/superseded.txt') else []
        judged = set(t('rev-list', *[j for j in judged if t('cat-file', '-e', j, ok=True) is not None], '^' + up).split()) if judged else set()
        seen = seen.union(*added(t, '--no-walk', '--stdin', data='\n'.join(judged).encode()).values()) if judged else seen
        theirs = added(t, '--no-walk', '--stdin', data='\n'.join(new).encode())
        for p in [p for p in found if conf.mine(p)]:
            for h in sorted(found[p], key=lambda h: info[h][0], reverse=True):
                a = set().union(*(theirs.get(c, set()) for c in t('rev-list', h, '^' + up).split())) - seen
                own[h] = len(a)
                if own[h] >= L.get('few', 1): seen |= a
            few = [h for h in found[p] if own[h] < L.get('few', 1) or h in judged]; gone += len(few); found[p] = [h for h in found[p] if h not in few]
        found = collections.defaultdict(list, {p: h for p, h in found.items() if h})
    # files no commit has
    if loose and os.path.exists(conf.dir + '/superseded.txt'): loose -= {l.split()[0] for l in open(conf.dir + '/superseded.txt') if l.strip()}
    if loose:
        cs = '\n'.join([*every, up]).encode()
        have = {l.split(' ')[0] for l in t('rev-list', '--objects', '--stdin', '--not', up, data=cs).split('\n')} if every else set()
        for b in loose & old: seen |= {hash(re.sub(rb'\s+', b'', l)) for l in src.raw('cat-file', 'blob', b).split(b'\n') if len(re.findall(rb'\w', l)) > 2}
        loose = sorted(loose - have - old)
    by = collections.defaultdict(list); big = small = 0; mine = [p for p in conf.parts if conf.mine(p['dir']) and 'files' in p]
    for b in loose:
        d = src.raw('cat-file', 'blob', b)
        if len(d) > 2 << 20 or b'\0' in d[:4000]: big += 1; continue
        w = [m.decode().lower() for m in re.findall(L['blobs'].encode(), d, re.I)] if 'blobs' in L else []
        if len(w) < 3: by[conf.default].append(b); continue
        a = {hash(re.sub(rb'\s+', b'', l)) for l in d.split(b'\n') if len(re.findall(rb'\w', l)) > 2} - seen
        if len(a) < L.get('few', 1): small += 1; continue
        seen |= a; by[next((p['dir'] for p in mine[:-1] if 2 * sum(bool(re.search(p['files'], x)) for x in w) > len(w)), mine[-1]['dir'])].append(b)
    # changes
    dirty = []
    for w in places:
        g = at(w); ch = []
        for e in g('status', '--porcelain', '-z', '-uall', '--no-renames', '--ignore-submodules').split('\0'):
            if e and not re.search(L.get('ignore', '(?!)'), e[3:]) and (e[:2] != '??' or re.search(L.get('untracked', '.'), e[3:])): ch.append(e[3:])
        if not ch: continue
        head = g('rev-parse', 'HEAD').strip()
        if snapshot(w, ch, head) in trees: continue
        for p in {conf.part([f]) for f in ch}: dirty.append((w, p, head, [f for f in ch if conf.part([f]) == p]))
    nb = sum(map(len, by.values()))
    print('superseded: %d ends, %d files no commit has' % (gone, small))
    print('not kept: %d ends, %d files no commit has (%d of this project)%s, changes in %d places' % (sum(map(len, found.values())), nb, sum(len(b) for p, b in by.items() if conf.mine(p)), ', %d binary or large' % big if big else '', len(dirty)))
    for p in sorted(found): print('  %s: %d ends%s' % (p, len(found[p]), ''.join('\n    %s %s %s' % (h[:12], *info[h]) for h in sorted(found[p], key=lambda h: info[h][0])[-8:])))
    for w, p, _, f in dirty: print('  %s: %d files changed in %s: %s' % (p, len(f), w.replace(os.path.expanduser('~'), '~'), ' '.join(f[:4])))
    if not write: sys.exit(1 if found or nb or dirty else 0)
    now = str(int(time.time())) + ' +0000'; made = dict(who, GIT_AUTHOR_DATE=now, GIT_COMMITTER_DATE=now)
    def commit(tree, parent, text, p):
        h = t('commit-tree', tree, *(['-p', parent] if parent else []), '-m', text, env=made).strip()
        info[h] = (time.strftime('%Y-%m-%d', time.gmtime()), text.split('\n')[0]); found[p].append(h)
    for p, bs in by.items(): commit(t('mktree', data=''.join('100644 blob %s\t%s\n' % (b, b) for b in bs).encode()).strip(), None, 'preserve: %d files git was given and no commit has; each is named by its blob' % len(bs), p)
    for w, p, head, f in dirty: commit(snapshot(w, f, head), head, 'preserve: not committed in %s: %d files' % (w.replace(os.path.expanduser('~'), '~'), len(f)), p)
    for p, hs in found.items():
        p = 'history/' + p if conf.mine(p) else p
        d = os.path.join(conf.dir, p); os.makedirs(d, exist_ok=True); f = d + '/leftovers.tsv'
        rows = list(open(f, errors='surrogateescape')) if os.path.exists(f) else ['#end\tdate\tlines nothing else has\tcommits not upstream\tname it had\tsubject\n']
        for h in sorted(hs, key=lambda h: info[h][0]):
            t('update-ref', 'refs/leftovers/%s/%s' % (p, h), h)
            rows.append('\t'.join([h, info[h][0], str(own.get(h, '-')), t('rev-list', '--count', h, '^' + up).strip(), ', '.join(dict.fromkeys(names.get(h, []))), info[h][1]]) + '\n')
        rows[1:] = sorted(rows[1:], key=lambda r: -int(r.split('\t')[2].replace('-', '0')))
        open(f, 'w', errors='surrogateescape').writelines(rows)
        refs = t('for-each-ref', '--format=%(refname)', 'refs/leftovers/' + p).split()
        t('bundle', 'create', '-q', d + '/leftovers.bundle', '--stdin', '--not', up, data='\n'.join(refs).encode()); print('%s: %d ends more, %d in all' % (p, len(hs), len(refs)))
finally: shutil.rmtree(tmp)
