#!/usr/bin/env python3
"""Tests of valid.py on made-up runs, on the host: ./test_valid.py"""
import contextlib, io, os, tempfile, unittest
import valid

GOOD = '\nWORK plan connect 3\nx\nWORK done connect 3\n\nWORK end\n'
CUNIT = ('\nSuite: S\n  Test: a ...passed\n\nRun Summary       -      Run    Failed  Inactive   Skipped\n'
         '     Tests        :        1         0         0         0\n')


class Valid(unittest.TestCase):
    def run_(self, progs, also=(), done=True, files=(), exe=True, rid='ID', start='ID', smp=False):
        """progs: {name: (text, rc or None)}; also: {name: text}"""
        with tempfile.TemporaryDirectory() as d:
            for x in ('inputs/C', 'inputs/S', 'upper/out'):
                os.makedirs(f'{d}/{x}')
            def w(p, t):
                with open(f'{d}/{p}', 'w') as f:
                    f.write(t)
            w('manifest.txt', f'run_id={rid}\nalso={" ".join(also)}\n')
            w('inputs/S/run', ''.join(
                (f'C:RunOn >SYS:out/{p}.txt CPUS=0,2 C:{p} x\n' if smp else f'C:{p} >SYS:out/{p}.txt x\n') for p in progs))
            for p, (text, rc) in progs.items():
                if exe:
                    w(f'inputs/C/{p}', '')
                if start:
                    w(f'upper/out/{p}.start', f'start {start}\n')
                w(f'upper/out/{p}.txt', text)
                if rc is not None:
                    w(f'upper/out/{p}.rc', f'rc {rc} ID\n')
            for p in also:
                w(f'inputs/C/{p}', '')
                if also[p] is not None:
                    w(f'upper/out/{p}.txt', also[p])
            for p, x in dict(files).items():
                w(p, x)
            if done:
                w('upper/out/done.log', 'done ID\n')
            with contextlib.redirect_stdout(io.StringIO()) as o:
                rc = valid.main(d)
            state = o.getvalue().split()[-1]
            assert rc == {'INVALID': 3, 'UNFINISHED': 1}.get(state, 0)
            return state, o.getvalue()

    def is_(self, state, why, *a, **k):
        got, text = self.run_(*a, **k)
        self.assertEqual(got, state, text)
        self.assertIn(why, text)

    def test_probe(self):
        self.is_('PASS', 'connect 3', {'p': (GOOD, 0)})
        self.is_('FAIL', 'returned 5', {'p': (GOOD, 5)})
        self.is_('INVALID', 'declared no work', {'p': ('looks fine\n', 0)})
        self.is_('INVALID', '2 of 3', {'p': (GOOD.replace('done connect 3', 'done connect 2'), 0)})
        self.is_('INVALID', 'did not end', {'p': (GOOD.replace('WORK done connect 3', ''), 0)})
        self.is_('INVALID', 'its end', {'p': (GOOD.replace('WORK end', ''), 0)})
        self.is_('INVALID', '0 of 0', {'p': (GOOD.replace('connect 3', 'connect 0'), 0)})
        self.is_('PASS', 'connect 3', {'p': (GOOD.replace('plan connect 3', 'plan connect 1+'), 0)})
        self.is_('INVALID', 'needs eth1', {'p': ('WORK need eth1 0\n' + GOOD, 0)})
        self.is_('PASS', 'connect 3', {'p': ('WORK need eth1 1\n' + GOOD, 0)})
        self.is_('INVALID', 'not planned', {'p': (GOOD + 'WORK done other 1\n', 0)})

    def test_guest(self):
        self.is_('INVALID', 'executable missing', {'p': (GOOD, 0)}, exe=False)
        self.is_('UNFINISHED', 'did not return', {'p': (GOOD, None)})
        self.is_('UNFINISHED', 'end of its script', {'p': (GOOD, 0)}, done=False)
        self.is_('INVALID', 'no program', {})
        self.is_('INVALID', 'no sign', {'p': (GOOD, 0)}, start=None)
        self.is_('INVALID', 'no sign', {'p': (GOOD, 0)}, start='OLD')

    def test_smp(self):
        self.is_('PASS', 'p: connect 3', {'p': (GOOD, 0)}, smp=True)
        self.is_('INVALID', 'p: phase connect: 2 of 3', {'p': (GOOD.replace('done connect 3', 'done connect 2'), 0)}, smp=True)

    def test_integrity(self):
        same = {'sums-before.txt': 'a', 'sums-after.txt': 'a', 'guest-wrote.txt': './T/x\n'}
        self.is_('PASS', 'connect 3', {'p': (GOOD, 0)}, files=same)
        self.is_('INVALID', 'inputs changed', {'p': (GOOD, 0)}, files={**same, 'sums-after.txt': 'b'})
        self.is_('INVALID', 'wrote over', {'p': (GOOD, 0)}, files={**same, 'guest-wrote.txt': './Libs/a.library\n'})

    def test_cunit(self):
        # summary.sh's own judgement
        self.is_('PASS', '1 tests run', {'cunit-net-x': (CUNIT, 0)})
        self.is_('FAIL', 'without a result', {'cunit-net-x': ('', 0)})
        self.is_('UNFINISHED', 'no return code', {'cunit-net-x': (CUNIT.split('\nRun')[0], None)})
        self.is_('SKIP', 'no IPv6', {'cunit-net-x': ('SKIP cunit-net-x: no IPv6\n', 0)})
        # all well in CUnit's eyes, and still no result
        self.is_('INVALID', 'inputs changed', {'cunit-net-x': (CUNIT, 0)}, files={'sums-before.txt': 'a', 'sums-after.txt': 'b'})

    def test_child(self):
        ran = GOOD + 'WORK child cunit-net-x 0\n'
        self.is_('PASS', '1 tests run', {'p': (ran, 0)}, also={'cunit-net-x': CUNIT})
        self.is_('INVALID', 'was not', {'p': (GOOD, 0)}, also={'cunit-net-x': None})
        self.is_('INVALID', 'tested nothing', {'p': (ran, 0)}, also={'cunit-net-x': ''})
        self.is_('INVALID', 'tested nothing', {'p': (ran, 0)}, also={'cunit-net-x': 'SKIP cunit-net-x: r\n'})
        self.is_('FAIL', 'returned 20', {'p': (GOOD + 'WORK child cunit-net-x 20\n', 0)}, also={'cunit-net-x': CUNIT})


if __name__ == '__main__':
    unittest.main()
