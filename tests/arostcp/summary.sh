#!/usr/bin/env python3
"""summary.sh NAME [CONTROL] - what a run-suite.sh run did, program by program.

  PASS        finished; every test ran whole, none failed
  PARTIAL     finished, none failed; a test, or part of one, was skipped
  SKIP        finished; nothing was tested
  FAIL        finished; a test failed, or the program returned an error
  UNFINISHED  crashed, hung or never started: no result of this run
  INVALID     the conditions of its run were not met (valid.py, verdict.txt):
              no result, whatever the program printed; its tests are not counted

FAIL goes before any skip, in whatever order they came; the skips of a failed
test are listed and counted all the same. A skip is a line "SKIP <test>:
<reason>" or "SKIP part of <test>: <reason>" (ST_SKIP(), ST_SKIP_PART(),
st_add_test() of socktest.h). CUnit counts a skipped test as run and passed;
here it is neither. A test that failed, or did part of its work, was run.

A program finished if its .rc file holds "rc N ID", with the ID run-guest.sh
gave this run (manifest.txt): an older file, or an empty one, is no result.
Programs run their tests once or twice, as they are written: the tests are
counted from the first (verbose) run, a failure or a skip of another run is
added. A test that began and did not end is "stopped": planned, named, but
neither run nor passed. The ones after it are not known to the output; the
line says so. Programs planned are those of the guest's script, run or not.

A run QUALIFIES, exit status 0, only if every guest and every program in it
finished and none failed, also when no assertion failed. PARTIAL and SKIP do
not prevent it: what they left out is listed, to be judged and written down.

A test that made no check at all is skipped too: honest.c, linked into every
test, prints the line for it.

SKIPS=FILE (run-suite.sh: skips.txt) names the skips that are known and judged,
"program | test". Any other one spoils the run: what could be tested before is
not tested now, and nobody has said that it may be so.

CONTROL names the tests that must fail, control.txt for the stack without the
corrections (programs of it that the run does not have are ignored):
  EXPECTED      failed in the tests named, and in no other
  NOTREPRODUCED a test named did not fail: the control shows nothing
FAIL is then a failure that is not named. All but EXPECTED spoil the run.
"""
import collections, glob, os, re, sys

TEST = re.compile(r'^  Test: (.*?) \.\.\.', re.M)
FAILURE = re.compile(r'^ +\d+\. .*:\d+  - .*', re.M)
SKIP = re.compile(r'(?:^|(?<=\.\.\.))SKIP (part of )?(.*?): (.*)', re.M)


def read(path):
    try:
        with open(path, encoding='latin-1') as f:
            return f.read().replace('\r', '')
    except OSError:
        return None


def returned(text, run_id):
    """The return code in a .rc file of this run, else None."""
    m = re.fullmatch(r'rc (-?\d+) (\S+)\s*', text or '')
    return int(m[1]) if m and run_id and m[2] == run_id else None


def program(text, rc, plain=False):
    """One program's output and return code -> its result."""
    never = text is None
    text = text or ''
    end = text.find('\nRun Summary')
    first, later = (text, '') if end < 0 else (text[:end], text[end:])
    cut = TEST.split(first)
    bodies = collections.defaultdict(str)
    for name, body in zip(cut[1::2], cut[2::2]):
        bodies[name] += body
    # no summary after them: the last one began and did not end
    stopped = cut[-2] if end < 0 and len(cut) > 1 else None
    broke = {t for t, b in bodies.items() if FAILURE.search(b)}
    runs = [(int(a), int(b)) for a, b in re.findall(r'^ +Tests +: +(\d+) +(\d+)', text, re.M)]

    checks = []                         # (test, whole, reason, later run only)
    seen = collections.Counter()
    for part, test, why in SKIP.findall(first):
        checks.append((test, not part, why, False))
        seen[test, why] += 1
    for part, test, why in dict.fromkeys(SKIP.findall(later)):
        if not seen[test, why]:
            checks.append((test, not part, why, why != 'it made no check'))
    whole = {t for t, w, _, late in checks if w and not late and t not in broke}
    partly = {t for t, *_ in checks} - whole

    r = dict(checks=checks, whole=whole, partly=partly, broke=broke, note='',
             failures=list(dict.fromkeys(x.strip() for x in FAILURE.findall(text))))
    r['failed'] = max([f for _, f in runs] + [len(broke)])
    r['run'] = max((runs[0][0] if runs else len(bodies)) - len((whole | {stopped} - broke) & set(bodies)), r['failed'])
    r['stopped'] = stopped
    r['passed'] = r['run'] - r['failed']
    if len({f for _, f in runs}) > 1:
        r['note'] = 'failed in each run: ' + ', '.join(str(f) for _, f in runs)
    if rc is None:
        r['state'], r['note'] = 'UNFINISHED', 'no return code of this run' + (
            '; never started' if never else f'; stopped in "{stopped}", tests after it unknown' if stopped else '')
    elif r['failed'] or rc != 0:
        r['state'] = 'FAIL'
        if rc != 0:
            r['note'] = f'returned {rc}'
    elif not runs and plain:
        # not CUnit: the return code is the result
        r['state'] = 'PARTIAL' if checks else 'PASS'
    elif not runs:
        # left before its tests: said why, or it is no result at all
        why = next((x.strip() for x in text.split('\n') if re.search('skip', x, re.I)), None)
        r['state'], r['note'] = ('SKIP', why) if why else ('FAIL', 'returned 0 without a result')
    elif r['run'] == 0:
        r['state'] = 'SKIP'
    else:
        r['state'] = 'PARTIAL' if checks else 'PASS'
    return r


def control(text):
    """control.txt -> {program: {test: it has to fail}}"""
    want = {}
    for line in (text or '').split('\n'):
        if line.strip() and not line.startswith('#'):
            prog, test = line.split(' | ', 1)
            may = test.startswith('? ')
            want.setdefault(prog.strip(), {})[test[2:] if may else test] = not may
    return want


def unknown(label, r, known):
    """The skipped tests of a program that the list does not name."""
    return sorted(({c[0] for c in r['checks']} or ({'the program'} if r['state'] == 'SKIP' else set())) - known.get(label, set()))


def judge(r, want):
    """The state of a program that has to fail in want."""
    if r['state'] == 'UNFINISHED':
        return
    # a plain program, or one stopped by its return code, has no test to name
    broke = r['broke'] or ({'returned'} if r['state'] == 'FAIL' else set())
    missing = [t for t, must in want.items() if must and t not in broke]
    if not broke:
        missing = missing or list(want)
    if broke - set(want):
        r['state'], r['note'] = 'FAIL', 'not expected: ' + ', '.join(sorted(broke - set(want)))
    elif missing:
        r['state'], r['note'] = 'NOTREPRODUCED', 'did not fail: ' + ', '.join(missing)
    else:
        r['state'] = 'EXPECTED'


def show(name, r):
    lines = [f"{r['state']:10} {name}: {r['run']} run, {r['passed']} passed, {r['failed']} failed; "
             f"skipped {len(r['whole'])} whole, {len(r['partly'])} partly, {len(r['checks'])} checks"
             + ('; 1 stopped' if r['stopped'] else '') + (f" - {r['note']}" if r['note'] else '')]
    for test, whole, why, late in r['checks']:
        kind = 'failed, and skipped' if test in r['broke'] else 'skipped' if test in r['whole'] else 'partly skipped'
        lines.append(f"             {kind}: {test}: {why}" + (' (later run only)' if late else ''))
    return lines + [f'             failed: {x}' for x in r['failures']]


def main(name, expected=None):
    runs = os.environ.get('RUNS') or os.path.join(os.path.dirname(os.path.realpath(__file__)), '../../.work/runs')
    states, total, guests = collections.Counter(), collections.Counter(), []
    want = control(read(expected)) if expected else {}
    if expected and not want:
        sys.exit(f'{expected}: no control')
    skips, unlisted = os.environ.get('SKIPS'), []
    if skips and read(skips) is None:
        sys.exit(f'{skips}: no such list')
    known = {p: set(t) for p, t in control(read(skips)).items()} if skips else {}
    for d in sorted(glob.glob(os.path.join(runs, glob.escape(name) + '-*'))):
        out = os.path.join(d, 'upper', 'out')
        m = re.search(r'^run_id=(\S+)', read(os.path.join(d, 'manifest.txt')) or '', re.M)
        run_id = m[1] if m else None
        void = (read(os.path.join(d, 'verdict.txt')) or '').endswith('RUN INVALID\n')
        if void:
            print('INVALID guest', os.path.basename(d))
            guests.append(os.path.basename(d) + ' INVALID')
        elif not run_id or (read(os.path.join(out, 'done.log')) or '').strip() != f'done {run_id}':
            print('UNFINISHED guest', os.path.basename(d))
            guests.append(os.path.basename(d) + ' UNFINISHED')
        script = read(os.path.join(d, 'inputs', 'S', 'run')) or ''
        for p in dict.fromkeys(re.findall(r'C:((?:cunit-net|skipcheck|fault)-\w+)', script)):
            rc = returned(read(os.path.join(out, p + '.rc')), run_id)
            r = program(read(os.path.join(out, p + '.txt')), rc, p.startswith('fault'))
            label = p + (' (one interface)' if d.endswith('-one') and p.startswith('cunit') else '')
            if void:
                r = program(None, None)
                r['state'], r['note'] = 'INVALID', 'see verdict.txt of ' + os.path.basename(d)
            elif label in want:
                judge(r, want[label])
            print('\n'.join(show(label, r)))
            if skips and r['state'] != 'INVALID':
                unlisted += [f'{label} | {t}' for t in unknown(label, r, known)]
            states[r['state']] += 1
            total.update(run=r['run'], passed=r['passed'], failed=r['failed'], whole=len(r['whole']),
                         partly=len(r['partly']), stopped=int(bool(r['stopped'])),
                         planned=r['run'] + len(r['whole']) + bool(r['stopped']), checks=len(r['checks']),
                         infailed=sum(c[0] in r['broke'] for c in r['checks']))
    print(f'\nPROGRAMS {sum(states.values())}: ' + ', '.join(
        f'{states[s]} {s}' for s in ('PASS', 'PARTIAL', 'SKIP', 'FAIL', 'UNFINISHED') + (('INVALID',) if states['INVALID'] else ()) + (('EXPECTED', 'NOTREPRODUCED') if want else ())))
    print('TESTS {planned} planned: {run} run, {passed} passed, {failed} failed; skipped {whole} whole, {partly} partly, '
          '{checks} checks, {infailed} of them in failed tests; {stopped} stopped'.format(**{k: total[k] for k in (
              'planned', 'stopped', 'run', 'passed', 'failed', 'whole', 'partly', 'checks', 'infailed')}))
    why = [f'{states[x]} programs {x}' for x in ('FAIL', 'UNFINISHED', 'INVALID', 'NOTREPRODUCED') if states[x]]
    why += [f'guest {g}' for g in guests] + ([] if states else ['no program ran'])
    if unlisted:
        print('SKIPPED, and not in ' + os.path.basename(skips) + ':\n  ' + '\n  '.join(unlisted))
        why.append(f'{len(unlisted)} skips not known')
    if want and not states['EXPECTED']:
        why.append('no control failed')
    print(('CONTROL' if want else 'QUALIFICATION') + ': ' + ('NOT PASSED: ' + ', '.join(why) if why else 'passed'))
    return 1 if why else 0


if __name__ == '__main__':
    sys.exit(main(*sys.argv[1:3]))
