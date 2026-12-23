#!/usr/bin/env python3
"""autosize-count.py RUN... - runs (.work/runs/RUN) of cunit-net-tcpinfo on a
stack with autosize-count.patch: what the first of its two CUnit runs got, and
the counts of the sender's connection then. (Later connections share entries
of the patch's table of 64, which TIME_WAIT keeps in use, and are left out.)"""
import os, re, sys
runs = os.path.join(os.path.dirname(os.path.realpath(__file__)), '../../../.work/runs')
for r in sys.argv[1:]:
    log = open(f'{runs}/{r}/serial.log', encoding='latin-1').read()
    out = open(f'{runs}/{r}/upper/out/cunit-net-tcpinfo.txt', encoding='latin-1').read()
    n, a, b = re.search(r'(\d) x 4 MB over the loopback: send buffer (\d+) -> (\d+)', out).groups()
    c = [m for m in re.findall(r'looks (\d+) full (\d+) window (\d+) met (\d+) grown (\d+) most (\d+)% hiwat (\d+)', log)
         if m[6] == b and int(m[0]) > 900 and int(m[5]) > 0]
    print(f'{r}: {n} x 4 MB, buffer {a} -> {b}: ' + ('grew' if a != b else 'DID NOT GROW') + '; ' + (
        'looked at {0}, 7/8 full {1}, condition met (growth tried) {3}, grew {4}, at most {5}% full'.format(*c[0]) if c else 'no count'))
