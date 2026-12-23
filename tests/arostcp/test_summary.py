#!/usr/bin/env python3
"""Tests of summary.sh on made-up outputs, on the host: ./test_summary.py"""
import contextlib, importlib.machinery, importlib.util, io, os, tempfile, unittest

here = os.path.dirname(os.path.realpath(__file__))
loader = importlib.machinery.SourceFileLoader('summary', os.path.join(here, 'summary.sh'))
summary = importlib.util.module_from_spec(importlib.util.spec_from_loader('summary', loader))
loader.exec_module(summary)

FAILED = 'FAILED\n    1. testX:cunit-net-x.c:9  - CU_ASSERT(x)\n'


def out(*tests, again=None, failed=None):
    """A program's output; tests are (name, lines printed, failed)."""
    n = sum(t[2] for t in tests)
    s = '\nSuite: S\n' + ''.join(f'  Test: {a} ...{b}{FAILED if c else "passed" + chr(10)}' for a, b, c in tests)
    end = '\nRun Summary       -      Run    Failed  Inactive   Skipped\n     Tests        : {:8} {:9}         0         0\n'
    s += end.format(len(tests), n)
    if again is not None:
        s += again + end.format(len(tests), n if failed is None else failed)
    return s


def skip(test, why='r', part=False):
    return f'\nSKIP {"part of " if part else ""}{test}: {why}\n'


class Program(unittest.TestCase):
    def check(self, text, rc, state, run, failed, whole, partly, checks):
        r = summary.program(text, rc)
        self.assertEqual((r['state'], r['run'], r['passed'], r['failed'], len(r['whole']), len(r['partly']), len(r['checks'])),
                         (state, run, run - failed, failed, whole, partly, checks))
        return r

    def test_pass(self):
        self.check(out(('a', '', 0), ('b', '', 0)), 0, 'PASS', 2, 0, 0, 0, 0)
        self.check(out(('a', '', 0), again='\n'), 0, 'PASS', 1, 0, 0, 0, 0)

    def test_fail(self):
        self.check(out(('a', '', 0), ('b', '', 1)), 0, 'FAIL', 2, 1, 0, 0, 0)

    def test_all_skipped(self):
        t = skip('a') + skip('b')
        self.check(out(('a', skip('a'), 0), ('b', skip('b'), 0), again=t), 0, 'SKIP', 0, 0, 2, 0, 2)

    def test_program_skipped(self):
        self.check('SKIP cunit-net-x: no IPv6 in the running stack\n', 0, 'SKIP', 0, 0, 1, 0, 1)
        self.check('bsdsocket.library not available - skipping X tests\n', 0, 'SKIP', 0, 0, 0, 0, 0)

    def test_not_added(self):
        self.check('SKIP b: no IPv6 in the running stack\n' + out(('a', '', 0)), 0, 'PARTIAL', 1, 0, 1, 0, 1)

    def test_partial(self):
        self.check(out(('a', '', 0), ('b', skip('b'), 0)), 0, 'PARTIAL', 1, 0, 1, 0, 1)
        self.check(out(('a', skip('a', part=True), 0)), 0, 'PARTIAL', 1, 0, 0, 1, 1)

    def test_fail_and_skip(self):
        for part in (False, True):          # the line is before CUnit's either way
            r = self.check(out(('a', skip('a', part=part), 1), ('b', skip('b'), 0)), 0, 'FAIL', 1, 1, 1, 1, 2)
            self.assertIn('failed, and skipped: a: r', '\n'.join(summary.show('x', r)))

    def test_only_test_failed_and_skipped(self):
        self.check(out(('a', skip('a'), 1)), 0, 'FAIL', 1, 1, 0, 1, 1)

    def test_several_skips(self):
        t = skip('a', 'one', True) + skip('a', 'two', True) + skip('a', 'two', True)
        self.check(out(('a', t, 0), again=t), 0, 'PARTIAL', 1, 0, 0, 1, 3)
        self.check(out(('a', t, 1), again=t), 0, 'FAIL', 1, 1, 0, 1, 3)

    def test_later_run(self):
        self.check(out(('a', '', 0), again='', failed=1), 0, 'FAIL', 1, 1, 0, 0, 0)
        self.check(out(('a', skip('a'), 0), again=skip('a'), failed=1), 0, 'FAIL', 1, 1, 1, 0, 1)
        self.check(out(('a', '', 0), again=skip('a')), 0, 'PARTIAL', 1, 0, 0, 1, 1)

    def test_return_code(self):
        self.check(out(('a', '', 0)), 20, 'FAIL', 1, 0, 0, 0, 0)
        self.check(out(('a', skip('a'), 0)), 20, 'FAIL', 0, 0, 1, 0, 1)
        self.check('', 0, 'FAIL', 0, 0, 0, 0, 0)

    def test_unfinished(self):
        self.check(None, None, 'UNFINISHED', 0, 0, 0, 0, 0)
        self.check('\nSuite: S\n  Test: a ...' + FAILED + '  Test: b ...', None, 'UNFINISHED', 1, 1, 0, 0, 0)
        r = self.check('\nSuite: S\n  Test: a ...passed\n  Test: b ...', None, 'UNFINISHED', 1, 0, 0, 0, 0)
        self.assertIn('stopped in "b"', r['note'])
        self.assertEqual(r['stopped'], 'b')
        self.assertIn('; 1 stopped', summary.show('x', r)[0])
        self.assertIn('never started', self.check(None, None, 'UNFINISHED', 0, 0, 0, 0, 0)['note'])
        self.check(out(('a', skip('a'), 0)), None, 'UNFINISHED', 0, 0, 1, 0, 1)


class Control(unittest.TestCase):
    WANT = summary.control('# c\np | a\np | ? b\nq | ? a\nq | ? b\n')

    def judged(self, prog, *tests, rc=0):
        r = summary.program(out(*tests), rc)
        summary.judge(r, self.WANT[prog])
        return r['state']

    def test_states(self):
        ok, bad = lambda n: (n, '', 0), lambda n: (n, '', 1)
        self.assertEqual(self.judged('p', bad('a'), ok('b')), 'EXPECTED')
        self.assertEqual(self.judged('p', bad('a'), bad('b')), 'EXPECTED')
        self.assertEqual(self.judged('p', ok('a'), bad('b')), 'NOTREPRODUCED')
        self.assertEqual(self.judged('p', ok('a'), ok('b')), 'NOTREPRODUCED')
        self.assertEqual(self.judged('p', ('a', skip('a'), 0), ok('b')), 'NOTREPRODUCED')
        self.assertEqual(self.judged('p', bad('a'), bad('c')), 'FAIL')
        self.assertEqual(self.judged('q', ok('a'), bad('b')), 'EXPECTED')
        self.assertEqual(self.judged('q', ok('a'), ok('b')), 'NOTREPRODUCED')
        self.assertEqual(self.judged('p', bad('a'), rc=None), 'UNFINISHED')

    def test_plain(self):
        for rc, state in ((5, 'EXPECTED'), (0, 'NOTREPRODUCED'), (None, 'UNFINISHED')):
            r = summary.program('12 failed\n', rc, True)
            summary.judge(r, {'returned': True})
            self.assertEqual(r['state'], state)


class Returned(unittest.TestCase):
    def test_content(self):
        for text, want in (('rc 0 id\n', 0), ('rc 20 id\n', 20), ('rc 0 old\n', None), ('rc 0\n', None),
                           ('rc  id\n', None), ('', None), (None, None)):
            self.assertEqual(summary.returned(text, 'id'), want, text)
        self.assertIsNone(summary.returned('rc 0 None', None))


class Run(unittest.TestCase):
    """The whole script on a run's directory."""
    def run_it(self, ids, done='done new', text=out(('a', '', 0)), verdict=None):
        with tempfile.TemporaryDirectory() as d:
            for sub in ('upper/out', 'inputs/S'):
                os.makedirs(f'{d}/n-0/{sub}')
            files = {'manifest.txt': 'run_id=new\n', 'upper/out/done.log': done,
                     'inputs/S/run': ''.join(f'C:cunit-net-{p} >SYS:out/x\n' for p in ids)}
            for p, rc in ids.items():
                files[f'upper/out/cunit-net-{p}.txt'] = text
                files[f'upper/out/cunit-net-{p}.rc'] = rc
            if verdict:
                files['verdict.txt'] = verdict
            for f, s in files.items():
                with open(f'{d}/n-0/{f}', 'w') as h:
                    h.write(s)
            os.environ['RUNS'] = d
            o = io.StringIO()
            with contextlib.redirect_stdout(o):
                rc = summary.main('n')
            del os.environ['RUNS']
            return rc, o.getvalue()

    def test_good(self):
        rc, o = self.run_it({'a': 'rc 0 new', 'b': 'rc 0 new'})
        self.assertEqual(rc, 0)
        self.assertIn('PROGRAMS 2: 2 PASS, 0 PARTIAL, 0 SKIP, 0 FAIL, 0 UNFINISHED', o)

    def test_old_result(self):
        rc, o = self.run_it({'a': 'rc 0 new', 'b': 'rc 0 old'})
        self.assertEqual(rc, 1)
        self.assertIn('1 PASS, 0 PARTIAL, 0 SKIP, 0 FAIL, 1 UNFINISHED', o)

    def test_guest_unfinished(self):
        self.assertEqual(self.run_it({'a': 'rc 0 new'}, done='done old')[0], 1)

    def test_stopped_without_a_failure(self):
        rc, o = self.run_it({'a': ''}, text='\nSuite: S\n  Test: a ...passed\n  Test: b ...')
        self.assertEqual(rc, 1)
        self.assertIn('TESTS 2 planned: 1 run, 1 passed, 0 failed;', o)
        self.assertIn('; 1 stopped', o)
        self.assertIn('NOT PASSED: 1 programs UNFINISHED', o)

    def test_skips_qualify(self):
        rc, o = self.run_it({'a': 'rc 0 new'}, text=out(('a', '', 0), ('b', skip('b'), 0)))
        self.assertEqual((rc, 'QUALIFICATION: passed' in o), (0, True))

    def test_known_skips(self):
        with tempfile.NamedTemporaryFile('w') as f:
            f.write('# judged\ncunit-net-a | b\n')
            f.flush()
            os.environ['SKIPS'] = f.name
            try:
                self.assertEqual(self.run_it({'a': 'rc 0 new'}, text=out(('a', '', 0), ('b', skip('b'), 0)))[0], 0)
                rc, o = self.run_it({'a': 'rc 0 new'}, text=out(('a', '', 0), ('b', skip('b'), 0), ('c', skip('c'), 0)))
                self.assertEqual(rc, 1)
                self.assertIn('\n  cunit-net-a | c\n', o)
                self.assertIn('NOT PASSED: 1 skips not known', o)
                rc, o = self.run_it({'a': 'rc 0 new'}, text='no library - skipping\n')
                self.assertEqual((rc, 'cunit-net-a | the program' in o), (1, True))
            finally:
                del os.environ['SKIPS']

    def test_no_check(self):
        rc, o = self.run_it({'a': 'rc 0 new'}, text=out(('a', '', 0), ('b', '', 0), again=skip('b', 'it made no check')))
        self.assertIn('PARTIAL    cunit-net-a: 1 run, 1 passed, 0 failed; skipped 1 whole, 0 partly, 1 checks', o)

    def test_invalid(self):
        # neither a pass nor a failure is counted of a run that is no experiment
        for text in (out(('a', '', 0)), out(('a', '', 1))):
            rc, o = self.run_it({'a': 'rc 0 new'}, text=text, verdict='INVALID    guest: x\nRUN INVALID\n')
            self.assertEqual(rc, 1)
            self.assertIn('PROGRAMS 1: 0 PASS, 0 PARTIAL, 0 SKIP, 0 FAIL, 0 UNFINISHED, 1 INVALID', o)
            self.assertIn('TESTS 0 planned: 0 run, 0 passed, 0 failed;', o)
            self.assertIn('NOT PASSED: 1 programs INVALID, guest n-0 INVALID', o)
        self.assertEqual(self.run_it({'a': 'rc 0 new'}, verdict='PASS       x\nRUN PASS\n')[0], 0)

    def test_nothing_ran(self):
        self.assertEqual(self.run_it({})[0], 1)


if __name__ == '__main__':
    unittest.main()
