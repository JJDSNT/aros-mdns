"""What the tools of this directory share: the project's configuration, git, and where a commit belongs. Nothing here knows a project."""
import os, re, subprocess, sys, tomllib
class Conf:
    """preserve.toml. `dir` is the directory it is in: every path the tools write is under it."""
    def __init__(s, path):
        s.dir = os.path.dirname(os.path.abspath(path))
        with open(path, 'rb') as f: s.c = tomllib.load(f)
        s.upstream = s.c.get('upstream', 'upstream/master')
        s.scope = re.compile(s.c['scope'])
        s.parts = s.c['part']
        for p in s.parts:
            if set(p) - {'dir', 'files', 'share', 'whole', 'custody'}: sys.exit('part %s: unknown key' % p.get('dir'))
        s.dirs = [p['dir'] for p in s.parts]; s.past = s.c.get('history', [])
        s.all = s.dirs + ['history/' + d for d in s.dirs]           # every place a commits.tsv, branches.tsv or bundle may be
        s.default = s.c['default']
        if s.default not in s.dirs: sys.exit('default is no part')
    def part(s, files, of=None):
        """The part of a commit that changes `files`; `of`: the part of the branch it is met in."""
        if any(p['dir'] == of and p.get('whole') for p in s.parts): return of
        net = [f for f in files if s.scope.search(f)]
        if not net and of: return of
        for p in s.parts:
            if net and 'files' in p and sum(bool(re.search(p['files'], f)) for f in net) >= p.get('share', 0.5) * len(net): return p['dir']
        return of or s.default
    def mine(s, d): return not any(p['dir'] == d and p.get('custody') for p in s.parts)
    def rows(s, f):
        p = os.path.join(s.dir, f)
        if not os.path.exists(p): return []
        return [l.rstrip('\n').split('\t') for l in open(p, errors='surrogateescape') if l.strip() and l[0] != '#']
class Git:
    def __init__(s, *where, env=None): s.where, s.env = where, env
    def raw(s, *a, data=None, ok=False, env=None):
        r = subprocess.run(['git', *s.where, *a], capture_output=True, input=data, env=dict(os.environ, **(s.env or {}), **(env or {})))
        if r.returncode and not ok: raise RuntimeError('git %s: %s' % (a[0], r.stderr.decode(errors='replace').strip()))
        return r.stdout if r.returncode == 0 or ok == 'any' else None
    def __call__(s, *a, **k):
        r = s.raw(*a, **k)
        return None if r is None else r.decode(errors='surrogateescape')
def at(d): return Git('-C', os.path.expanduser(d))
