#!/usr/bin/env python3
"""valid.py RUN - were the conditions of the run in directory RUN met, and
what is its result?

  PASS, PARTIAL  the load was carried out and nothing failed
  FAIL           the load was carried out and a fault was found
  SKIP           a CUnit program that had a reason not to test
  UNFINISHED     began and did not end: crashed, hung, out of time
  INVALID        the conditions of the experiment were not met. No result: it
                 counts neither for nor against the stack, whatever the
                 programs printed, and nothing may be concluded from it

One judge for each question. A CUnit program: summary.sh, which this asks. The
conditions of the run and the probes, which are not CUnit: here. summary.sh
reads the last line of what this writes, RUN/verdict.txt.

INVALID: an executable is missing; no start mark of this run; a probe did not
declare its work (work.h), returned with less done than planned, or without
"WORK end"; what a probe needs was not there (WORK need); a program that
another starts (ALSO) did not run or tested nothing; an input's checksum
changed during the run, or the guest wrote over what is tested.

Exit status 0; 1 UNFINISHED, 3 INVALID."""
import importlib.machinery, importlib.util, os, re, sys

here = os.path.dirname(os.path.realpath(__file__))
_l = importlib.machinery.SourceFileLoader('summary', os.path.join(here, 'summary.sh'))
summary = importlib.util.module_from_spec(importlib.util.spec_from_loader('summary', _l))
_l.exec_module(summary)

# the line of a program, by itself or through RunOn (SMP)
LINE = re.compile(r'^C:(?:RunOn|[\w-]+) >SYS:out/([\w-]+)\.txt', re.M)


def work(text):
    """The declared work of a probe -> reasons why it is not whole, summary."""
    plan, done, bad, said = {}, {}, [], []
    for kind, phase, n, least in re.findall(r'^WORK (plan|done) (\S+) (-?\d+)(\+?)\s*$', text, re.M):
        if kind == 'plan':
            plan[phase] = (int(n), bool(least))
        else:
            done[phase] = int(n)
    bad += [f'needs {n}, which was not there' for n in re.findall(r'^WORK need (.+?) 0\s*$', text, re.M)]
    if not plan and not bad:
        return ['declared no work (work.h)'], ''
    for phase, (n, least) in plan.items():
        d = done.get(phase)
        if d is None:
            bad.append(f'phase {phase} did not end')
        elif n <= 0 or d < n or (d != n and not least):
            bad.append(f'phase {phase}: {d} of {n} operations')
        else:
            said.append(f'{phase} {d}')
    bad += [f'phase {p} was not planned' for p in done if p not in plan]
    if not re.search(r'^WORK end\s*$', text, re.M):
        bad.append('did not reach its end')
    return bad, ', '.join(said)


def judge(run):
    """[(state, program, why)], for the run directory."""
    out = os.path.join(run, 'upper', 'out')
    read = summary.read
    manifest = read(os.path.join(run, 'manifest.txt')) or ''
    m = re.search(r'^run_id=(\S+)', manifest, re.M)
    rid = m[1] if m else None
    script = read(os.path.join(run, 'inputs', 'S', 'run')) or ''
    progs = LINE.findall(script)
    m = re.search(r'^also=(.*)$', manifest, re.M)
    also = m[1].split() if m else []
    res, children = [], {}
    if not rid:
        res.append(('INVALID', 'guest', 'no manifest'))
    missing = [p for p in progs + also if not os.path.isfile(os.path.join(run, 'inputs', 'C', p))]
    res += [('INVALID', p, 'executable missing') for p in missing]
    if (read(os.path.join(out, 'done.log')) or '').strip() != f'done {rid}':
        res.append(('UNFINISHED', 'guest', 'did not get to the end of its script'))
    if not progs:
        res.append(('INVALID', 'guest', 'no program planned'))
    a, b = (read(os.path.join(run, f'sums-{x}.txt')) for x in ('before', 'after'))
    if a is not None and a != b:
        res.append(('INVALID', 'guest', 'inputs changed while it ran (sums-before.txt, sums-after.txt)'))
    wrote = [f for f in (read(os.path.join(run, 'guest-wrote.txt')) or '').split('\n')
             if re.match(r'\./(C/|Libs/|boot/|System/Network/AROSTCP/(C|Libs)/)', f)]
    if wrote:
        res.append(('INVALID', 'guest', 'wrote over what is tested: ' + ' '.join(wrote)))
    for p in progs:
        text = read(os.path.join(out, p + '.txt'))
        rc = summary.returned(read(os.path.join(out, p + '.rc')), rid)
        for c, r in re.findall(r'^WORK child (\S+) (-?\d+)\s*$', text or '', re.M):
            children[c] = int(r)
        if p in missing:
            continue
        if (read(os.path.join(out, p + '.start')) or '').strip() != f'start {rid}':
            res.append(('INVALID', p, 'no sign that it was started'))
        elif rc is None:
            res.append(one(p, text or '', None))
        else:
            res.append(one(p, text or '', rc))
    for p in also:
        if p in missing:
            continue
        if p not in children:
            res.append(('INVALID', p, 'was to be started by a probe, and was not'))
            continue
        state, _, why = one(p, read(os.path.join(out, p + '.txt')) or '', children[p])
        if state == 'SKIP' or re.match('0 tests', why):
            state, why = 'INVALID', 'a load that tested nothing: ' + why
        res.append((state, p, why))
    return res


def one(p, text, rc):
    if re.match(r'(cunit-net|skipcheck|fault)-', p):
        r = summary.program(text, rc, p.startswith('fault'))
        return r['state'], p, f"{r['run']} tests run, {r['failed']} failed, returned {rc}" + (f"; {r['note']}" if r['note'] else '')
    bad, said = work(text)
    if rc is None and not any(b.startswith('needs ') for b in bad):
        return 'UNFINISHED', p, 'did not return; ' + '; '.join(bad)
    if bad:
        return 'INVALID', p, '; '.join(bad) + f'; returned {rc}'
    return 'PASS' if rc == 0 else 'FAIL', p, f'{said}; returned {rc}'


def main(run):
    res = judge(run)
    states = {s for s, *_ in res}
    total = next((s for s in ('INVALID', 'UNFINISHED', 'FAIL', 'PARTIAL', 'PASS') if s in states), 'SKIP')
    text = ''.join(f'{s:10} {p}: {why}\n' for s, p, why in res) + f'RUN {total}\n'
    with open(os.path.join(run, 'verdict.txt'), 'w') as f:
        f.write(text)
    sys.stdout.write(os.path.basename(os.path.normpath(run)) + '\n' + text)
    return {'INVALID': 3, 'UNFINISHED': 1}.get(total, 0)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
