# AT-M32 to AT-M35, 2026-12-23

Each correction on a branch of its own, on the fork's side; tests run one at a time, the stack before it and the
one with it under the same conditions, hosted x86_64, one CPU. The whole suites on the sum, with AT-M36: [there](../2026-12-23-m36-m68k/README.md#5-the-whole-suites).

| | Branch | Before | With it |
|---|---|---|---|
| `reass6.txt` | `claude/at-m32-fragdup`, on AT-M28 | with AT-M28 alone 2 of 9 fail: a fragment that comes twice; fragments that disagree about the end | 9 of 9 |
| `reass6.txt` | `claude/at-m35-reasshdr`, on AT-M32 | with AT-M32 alone 2 of 11 fail: a Hop-by-Hop header in front, of one length and of different ones | 11 of 11 |
| `ndparams6.txt` | `claude/at-m33-linkparams`, on AT-M22 | 33 announced on eth0 is the hop limit to ::1 too; 3 s of reachable time announced, not probed within 13 s | 64 to ::1; probed after 9.4 s |
| `resolicit.txt` | `claude/at-m34-resolicit`, on AT-M24 | down and up: 0 solicitations, with one opener of the device and with two | 3, or 1 when answered |

The reference fails 8 of the 11 tests of `reass6.txt`, those of AT-M28 among them.

**A run that proved nothing.** The first run for AT-M35 had the tests of before: writing the new ones had failed. It
passed with and without the correction. It is not used; the runs here have all 11.

**Not done.** The announced reachable time is not varied at random (RFC 4861, 6.3.2: 0.5 to 1.5 times), nor was it
before. An address is not tested again when the interface comes back. The link going and coming under an interface that stays online (`NFE_LINKUP`) asks for
routers as well, but was not tried: `tap.device` has no such event. SMP and m68k: not run.
