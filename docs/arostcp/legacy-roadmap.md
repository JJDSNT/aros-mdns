# The legacy roadmap, and what became of it

**A reference, not a queue.** The [current roadmap](roadmap.md) is the one that directs the work. This page changes nothing in it, and an objective listed here as not met is not
a task: it comes back only if the owner decides so, for a need of today. (Owner, 2026-12-24.) It serves to see the whole evolution of AROSTCP, and to check, before something
new begins, whether it was already done, decided or refused. State as of 2026-12-24, upstream `8ccf1f6826`.

## The two roadmaps

| | Legacy, October and November 2026 | Current, since 2026-12-17 |
|---|---|---|
| Asks | what do the RFCs require, and what do FreeBSD and Linux have? | what keeps a real program from working without a workaround? |
| Comes from | comparison with other stacks, tests on the wire, the needs foreseen for Matter and Open Screen | the ports of Matter and libwebsockets |
| So it is about | protocols: security, path MTU, loss recovery, congestion, IPv6, UDP | interfaces and addresses, BSD API, memory under load, observability |
| Kept in | aros-matter, recovered here: [Backlog 2](../../recovered/aros-matter/AI_context/backlog2.md) (B2), [PR groups](../../recovered/aros-matter/AI_context/research/2026-10-31-arostcp-pr-groups-plan.md) 1 to 7 and [11, 12](../../recovered/aros-matter/AI_context/research/2026-11-09-roadmap.md), [Backlog 3](../../recovered/aros-matter/AI_context/backlog3.md) (B3), [how they fit](../../recovered/aros-matter/AI_context/research/2026-11-01-network-roadmap-integration.md) | [roadmap](roadmap.md), [defects](defects.md) |

They follow each other rather than compete: the protocol work was mostly merged before the current roadmap began, and the ports then ran on it.

## Correspondence

"Met" rests on merged PRs and on the records of the time; their tests were not all repeated for this page. What is said to be absent was looked for in the upstream's code.

### Met

| Initiative | Legacy | Merged |
|---|---|---|
| Random ports; blind RST and SYN (RFC 5961); TCP hardening | B2-A, group 6a | #1998, #2078 |
| Keepalive options, `TCP_USER_TIMEOUT`, `localhost`, `MSG_DONTWAIT`, `SO_TIMESTAMP`, large datagrams | B2-A, group 4, B3-01, B3-04 | #2023 |
| Path MTU for both families, black holes, DF and path MTU for UDP | B2-B, groups 1 to 3, B3-06 | #2005, #2006, #2011 |
| ECN for TCP and UDP: accepted, not proposed, by decision | B2-C, group 3 | #2011 |
| Recovery with SACK; RACK, tail loss probe, D-SACK undo | B2-B, B2-D, group 6b | #2085, #2099, #2208 |
| Monotonic clock, RTT and RTO in ms, HyStart++, CUBIC | B2-C, group 7 | #2153, #2155, #2167. #2155 also brought AT-M36, corrected here and not submitted |
| Throughput, buffers that grow by themselves | queue P1 to P3 | #2178, #2194 |
| IPv6 on real networks: DNS from announcements, routers, redirects, zones, address state, two interfaces | group 5, B3-02 | #2031, #2050, #2053, #2193 |
| IPv4 parity: address conflict, ARP reachability, `IP_PKTINFO`, received TTL | group 11 | #2105, #2218 |
| Host name and `.local` names with mdnsd | group 12, B3-03 | #2264, #2304 |

### Contemplated in the current roadmap

| Initiative | Legacy | Where it is today |
|---|---|---|
| Several interfaces, addresses that change | B3-08 | AT-M01, M02, M05, M14, M21, M22, M27: corrected, not submitted |
| Buffers and bursts under load | B3-07 | AT-P02 and AT-P03 |
| Sizes that follow what the machine offers | m68k cost plan | in part: AT-P03 has buffers and the pool; tables and caches are in no item |
| Observability | B2-D, B3-12 | AT-S00 to S06, AT-M30 |

### Superseded or closed by a decision

| Initiative | Legacy | Why |
|---|---|---|
| Classic NewReno recovery as the base | before group 6 | SACK recovery (RFC 6675), then RACK, took its place; it serves peers without SACK |
| PRR on by default | B2-B, group 6 | there, off: the comparison of November showed no difference |
| Multicast by source (SSM), IGMPv3 | after group 11 | cancelled by the owner, 2026-11-12. [Design kept](../../recovered/aros-matter/AI_context/research/2026-11-10-multicast-ssm-design.md) |
| `bonami.library` as the way to discovery | B3-03 | retired in #2264; `dnssd.library` is the way |
| A build of its own for m68k | m68k cost study | decided against: the growth was found acceptable |
| T/TCP | G19e | off since #1996; removing the code was never planned |

### Outside the current scope

No commitment, and no judgement that it should be done.

| Initiative | Legacy | Situation | What would make it relevant |
|---|---|---|---|
| Fuzzing of segments and fragments | B2-D | never done | a decision on how the stack is qualified |
| Benches with loss, reordering, a narrower path | groups 3, 6, 7 | exist, [recovered](../../recovered/README.md); not part of today's qualification | a change to recovery, timers or path MTU |
| TCP keys drawn when first used | after group 6 | [#2462](https://github.com/aros-development-team/AROS/pull/2462), closed without merging; branch kept | the owner's decision on that contribution |
| Options in SYN cookies | after group 7 | a connection made from a cookie has only the MSS | a server that has to do well during a flood |
| `so_options` changed without `splnet` | group 6 | still so for `SO_REUSEADDR`, `SO_REUSEPORT` and others | work on AT-M15, a neighbouring question of locking |
| F-RTO, pacing | B2-D, P5 | absent | a gain that was measured: the legacy's own condition |
| TCP Fast Open | B2-D | absent, was optional | a program that needs it |
| PLPMTUD for TCP (RFC 8899) | B2-B | absent; black holes are detected | a path where that does not suffice |
| Dead IPv4 gateway, router discovery (RFC 1256) | group 11 | absent | a network with more than one gateway |
| Roadshow functions that are only stubs | B2-A, S8 | declared, not implemented | a program that calls them |
| QUIC, TLS 1.3, SPAKE2, DSCP | B3-09 to B3-11, B3-13 | not the stack's: shared libraries and the consumer | the Open Screen or an HTTP/3 port |
| SNTP | R7 | not found in the network tree | a service of the system, not the stack |

## Where the two touch

Where current work stands on what the legacy built. Whoever begins one of these reads the other side first, so as not to build a second mechanism beside the first.

| Current work | Stands on | To keep coherent |
|---|---|---|
| AT-P02 and AT-P03, the pool | #2194, #2731, #2717 | the growth of buffers already has a budget of the pool, and the queues already drain under a shortage: extend or replace these, not add a third policy |
| AT-M36, the timeout | #2155, #2023, #2208 | backoff, `TCP_USER_TIMEOUT` and the loss probe share the retransmission timer |
| AT-M02, M05, M14, interfaces and addresses | #2053, #2218 | the state of an address and the signal of a change exist already |
| AT-M15, locking | group 6 | the same question for `so_options` |
| AT-M28, M29, M31, reassembly and options | #2005, #2031 | limits and parsing are shared by those paths |
| AT-S00 to S06, counters | `netstat -m` of #2179, `TCP_INFO` of #2155 | one source for each number |
