# AT-M22, AT-M27, AT-M23, AT-M24, 2026-12-23

Hosted x86_64, one CPU unless it says SMP (4 CPUs, stack on one). All runs with manifest and verdict of `valid.py`.

| Stack | Commit |
|---|---|
| ref | the central pair's, upstream `d02e9b6ff6` |
| m22-a, m27-a | `claude/at-m22-ndstate`, `claude/at-m27-perlink`, each on upstream `aae1127b75` |
| m23-a, m24-a | `claude/at-m23-linkmtu`, `claude/at-m24-solicit`, each on AT-M22 |
| integ6 | `claude/arostcp-integration-2` with AT-M22 and AT-M27: `8048314989` |
| integ7 | integ6 with AT-M23 and AT-M24: `claude/arostcp-integration-3`, `b4d4e93ad8` |

| File | Reference | Corrected |
|---|---|---|
| `ndstate.txt` | an interface with index 22 or 41 ignores the 3 s announced: a neighbour given up after 3.4 s | after 9.3 to 9.5 s; one put back begins with the defaults |
| `perlink.txt` | 16 prefixes, 32 routes or 8 routers on eth1, and eth0 gets none | eth1 still has at most those, and eth0 gets its own |
| `linkmtu.txt` | with 1400 announced: path MTU 1500, 1401 bytes sent whole, MSS 1428 | 1400, `EMSGSIZE`, 1328; back to 1500 when announced; the interface's MTU never changes |
| `solicit.txt` | one solicitation, 4 runs of 4 | three, at 1.6, 5.6 and 9.6 s; one if a router answers |
| `suite-1.txt`, `suite-1-smp.txt` | | integ6, whole suite: one CPU **551 of 551**; SMP 550, `AUTOSIZE` (AT-T03) |
| `suite-2.txt`, `suite-2-smp.txt` | | integ7, whole suite: one CPU **557 of 557**; SMP 556, `AUTOSIZE` (AT-T03) |
| `m68k-first.txt` | the m68k pair's own stack, unchanged, in Amiberry: 44 tests of sockets, TCP, UDP and IPv6 over the loopback pass. The first execution on a big-endian target | not run there yet |

The suites ran with the guard of [AT-T10](../../defects.md#at-t10-a-skip-that-counts-as-a-pass) in place (`skipcheck.txt` its controls): no test
without a check, no skip that is not in `skips.txt`.

**Corrected here:** AT-M24 had been written down as "1 to 3 in 20 s". The first form of the new test counted the same way, found
more on the corrected stack than it can send, and so showed that the host's own solicitations were in the count.

**Not done.** Execution of the corrections on m68k or big-endian: the 17 files changed since AT-M06 compile for m68k with no new kind of warning, no more.
Forwarding with a link MTU (Packet Too Big, `ip6_input.c`) and an interface without memory for its state: by reading only. IPv6 stopped and started with
this state: the running stack has users, `modstop` is skipped. A connection that is open when a smaller MTU is announced goes on with its
segments, fragmented by IPv6: by reading.
