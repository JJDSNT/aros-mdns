# AT-M25, AT-P01, AT-M21, AT-M28, AT-M29 with AT-M31, 2026-12-23

Hosted x86_64, one CPU unless it says SMP (4 CPUs, stack on one). All runs with manifest and verdict of `valid.py`.

| Stack | Commit |
|---|---|
| ref | the central pair's, upstream `d02e9b6ff6` |
| p01-a, m21-a, m28-a, m29-a | the branch of each alone: `claude/at-p01-tcp-header`, `at-m21-ifindex` (on AT-M14), `at-m28-reassembly`, `at-m29-ndoptions` (on upstream `aae1127b75`) |
| m21-small | m21-a with `fault/index-small.patch`: 8 numbers, a generation about to wrap. **Test only** |
| integ | `claude/arostcp-integration`, `8e18e78978` |
| integ3 | integ, AT-M25, AT-P01, AT-M21: `d4e90f2bf7` |
| integ5 | integ3, AT-M28, AT-M29: `claude/arostcp-integration-2`, `0a04ac8810` |

| File | Result |
|---|---|
| `tcpheader.txt` | header mbufs of 24 connections: 48 on ref, 0 after. Keepalive probes answered, IPv4 and IPv6. SMP with the test's first form, which stopped at 41 pairs by its own fault: 84 and 0 |
| `tcpbench.txt` | AT-P01's cost: 5 runs of each, taken in turn, one CPU and SMP. No difference outside the spread of one stack's own runs |
| `pool-close-exhaust.txt` | 300 connections closed by client, server, both: TIME_WAIT the same, header mbufs 300 or 600 before, 0 after |
| `pool-sequence.txt` | the order that used to fail: 1772 mbufs free, all along, with some 2350 in TIME_WAIT. `tcpinfo` and `timers` pass on one CPU, 3 of 3; on SMP `timers` 2 of 2, `tcpinfo` fails in `AUTOSIZE` only (AT-T03) |
| `index.txt` | numbers come back, 0 and those in use are passed over, an old hook is never called for another. `cunit-net-ifgone`'s online test fails on AT-M14 and on AT-M21 alone alike: it needs AT-M20, and passes on the sum |
| `reassembly.txt` | ref: 6 of 20 datagrams after leftovers; after: 20 of 20, one CPU and SMP. `fragdup`: AT-M32 on ref and on the sum |
| `ndoptions.txt` | ref: 0 of 10 solicitations with long options answered, long Redirect and Advertisement not taken; after: all. From the wire 13 of 20 prefixes, the table's free places (AT-M27) |
| `suite-1.txt`, `suite-1-smp.txt` | integ3, whole suite: one CPU **539 of 539** run, no failure; SMP 538, `AUTOSIZE` |
| `suite-2.txt`, `suite-2-smp.txt` | integ5, whole suite: one CPU **546 of 546** run, no failure; SMP 545, `AUTOSIZE` (AT-T03) is the one failure. 12 checks skipped on each, the same ones, all in `skips.txt` |

**Faults of the tests, found and corrected here:** `cunit-net-tcpheader` used more descriptors than `fd_set` holds;
`cunit-net-redirect6`'s new test wrote 8 bytes past a buffer and so had the next one skipped, shown as passed (AT-T10 in the [inventory](../../defects.md), with what now guards against it);
`cunit-net-reass6` sent faster than the loopback's queue takes. The runs of those forms are not counted.

**Not done:** m68k and big-endian; a real Rust program (AT-M25); reloads under load on SMP; whether the read past the mbuf (AT-M31) can do
more than spoil the message; the generation's 2^32 creations, tried only from a value near the end.
