# AROSTCP: where each contribution stands with the upstream

State on 2026-12-24. One line for each contribution, not for each commit. The code of all that is not merged is in
[patches/arostcp](../../patches/README.md); order and texts of the submissions in the [PR plan](pr-plan.md); each defect in the [inventory](defects.md).

| Merged | Submitted, waiting | Ready, not submitted | To be prepared again |
|---|---|---|---|
| 60 PRs | 2 | 27 | 1 |

**No PR is opened without the owner's authorization**, and none carries a Claude attribution.

## Submitted, waiting for review

| PR | What | Branch |
|---|---|---|
| [#2896](https://github.com/aros-development-team/AROS/pull/2896) | tests: a test that skips says so (AT-T07) | `review/cunit-net-skip` |
| [#2897](https://github.com/aros-development-team/AROS/pull/2897) | AT-M04: `sendmsg()` and `recvmsg()` leave the caller's vectors alone | `review/arostcp-iovec` |

## Ready, not submitted

Corrected with a test, each on a branch in `patches/arostcp`. "Sum": in the integrated stack `claude/arostcp-integration-5`, whose whole suite ran on
hosted x86_64, one CPU and SMP, and on an emulated m68k. The PR letters and numbers are the plan's.

| Contribution | Severity or kind | Needs first | Sum | PR |
|---|---|---|---|---|
| AT-M36: a TCP connection without an answer gives up after 26 s, not 100. **A regression of ours, merged with [#2155](https://github.com/aros-development-team/AROS/pull/2155)** | High | nothing | yes | none yet; suggested first |
| AT-M13, AT-M16: `SIOCGIFCONF` writes past the caller's buffer | High, memory | nothing | **no** | A |
| AT-M01, alias prefix: an IPv6 alias's prefix and destination are its own | | nothing | **no** | B |
| AT-M01, inventory: one complete list of interfaces and addresses | | nothing | yes | C |
| AT-M05: the `NET_RT_IFLIST` sysctl | compatibility | inventory | yes | D |
| AT-M02: public `getifaddrs()` | compatibility | AT-M05 | yes | E |
| AT-M25: its guard against another library's `freeifaddrs()` | | AT-M02; **a real Rust program has not run** | yes | with E |
| AT-M18: `MiamiSysCtl()` without a length | | nothing | yes | F |
| AT-M14: an interface is looked up under the API's lock | | inventory | yes | G |
| AT-M20: `MiamiOnOffline()` did the opposite | | AT-M14, for its test | yes | H |
| AT-M03: names and indices, RFC 3493 | compatibility | AT-M02 | yes | I |
| AT-M06: `ioctl()` on a socket as `IoctlSocket()` | compatibility | nothing | yes | J |
| AT-M09 with AT-M07's count: TCP out of mbufs | High | [#2897](https://github.com/aros-development-team/AROS/pull/2897) | yes | 4 |
| AT-M08 with AT-M10: an interface down and up at once | High | [#2896](https://github.com/aros-development-team/AROS/pull/2896) and the wait below | yes | 5 |
| AT-M21: interface numbers after 65,535 | | AT-M14 | yes | none yet |
| AT-M22: Neighbor Discovery's state by interface | | nothing | yes | none yet |
| AT-M23: the MTU a router announces is applied | | AT-M22 | yes | none yet |
| AT-M24: Router Solicitations are repeated | | AT-M22 | yes | none yet |
| AT-M27: prefix, router and route tables with limits by interface | | nothing | yes | none yet |
| AT-M28: IPv6 reassembly gives up the oldest | | nothing | yes | none yet |
| AT-M29 with AT-M31: all options of a Router Advertisement | | nothing | yes | none yet |
| AT-M32: a fragment that comes twice | | AT-M28 | yes | none yet |
| AT-M33: hop limit and Reachable Time by interface | | AT-M22 | yes | none yet |
| AT-M34: a returning interface asks for routers | | AT-M24 | yes | none yet |
| AT-M35: a header before the Fragment header | | AT-M32 | yes | none yet |
| AT-P01: no mbuf for a TCP template | memory | nothing | yes | none yet |
| Tests: the wait for an address being probed; AT-T11, T12, T13 | tests | [#2896](https://github.com/aros-development-team/AROS/pull/2896) | yes | 3, the others none yet |

Before each: rebased, its test and the suite again, `~/aros-sdk/tools/precodacy.sh`, and what was run said as it was.

## To be prepared again

| Contribution | Why |
|---|---|
| **TCP keys**, [#2462](https://github.com/aros-development-team/AROS/pull/2462): drawn when first used, one for each use, the SYN cookies' renewed. `review/arostcp-tcp-keys` | closed on 2026-12-01 to come back, rebased, when [#2449](https://github.com/aros-development-team/AROS/pull/2449) was in; **it is since**. In no sum. Needs a rebase, its qualification, authorization. Two variants are kept as prototypes; design in [recovered](../../recovered/README.md) |

## Closed without being merged

| PR | Outcome |
|---|---|
| #2000 to #2004 | merged together as [#2005](https://github.com/aros-development-team/AROS/pull/2005) |
| [#2462](https://github.com/aros-development-team/AROS/pull/2462) | see above |

## Merged

Only the references: the code is the upstream's.

| PR | Merged | Commit | What |
|---|---|---|---|
| [#1543](https://github.com/aros-development-team/AROS/pull/1543) | 2026-10-11 | `1eb7a6113c` | IPv4 multicast on SANA-II interfaces, with a netdb crash and hosted eth.device multicast |
| [#1558](https://github.com/aros-development-team/AROS/pull/1558) | 2026-10-11 | `95a501ff47` | a closing socket takes its group memberships with it |
| [#1924](https://github.com/aros-development-team/AROS/pull/1924) | 2026-10-29 | `42cb8e8f34` | release IPv6 multicast memberships with their socket, address and interface |
| [#1947](https://github.com/aros-development-team/AROS/pull/1947) | 2026-10-30 | `0b1e1de27d` | return ancillary data whole on LP64, every message, and RFC 3542 in6_pktinfo/IPV6_RECVHOPLIMIT |
| [#1948](https://github.com/aros-development-team/AROS/pull/1948) | 2026-10-30 | `6053248953` | make IPv6 routes through a router work (gateway, next hop, RA default route) |
| [#1950](https://github.com/aros-development-team/AROS/pull/1950) | 2026-10-30 | `343de5cddf` | IPv6 address lifecycle (prefix route on delete, DAD for every address, one temporary per prefix) |
| [#1945](https://github.com/aros-development-team/AROS/pull/1945) | 2026-10-30 | `62bd8216b1` | deliver IPv6 multicast to the host's group members |
| [#1970](https://github.com/aros-development-team/AROS/pull/1970) | 2026-10-30 | `f71efe2595` | pick IPv6 source addresses by scope and send MLD from the link-local |
| [#1971](https://github.com/aros-development-team/AROS/pull/1971) | 2026-10-30 | `273470fdd2` | raw IPv6 sockets with the IPv6 options, ICMP6_FILTER and every ICMPv6 message (RFC 3542 section 3) |
| [#1973](https://github.com/aros-development-team/AROS/pull/1973) | 2026-10-30 | `c8e79a9cc3` | sendto() chooses the UDP/IPv6 source for that datagram only |
| [#1974](https://github.com/aros-development-team/AROS/pull/1974) | 2026-10-30 | `d50355747a` | zones for link-scope IPv6 addresses in bind/connect/getsockname/getpeername/recvfrom (RFC 4007) |
| [#1975](https://github.com/aros-development-team/AROS/pull/1975) | 2026-10-30 | `557385c11d` | IPV6_MULTICAST_IF picks the source of a UDP/IPv6 group datagram |
| [#1976](https://github.com/aros-development-team/AROS/pull/1976) | 2026-10-30 | `1fef6c415e` | RFC 4191 router preferences and Route Information Options; forget an interface's routers when it goes down |
| [#1977](https://github.com/aros-development-team/AROS/pull/1977) | 2026-10-30 | `be237767fa` | delete the routes that use an IPv6 address when it goes |
| [#1979](https://github.com/aros-development-team/AROS/pull/1979) | 2026-10-30 | `1a565164eb` | an in-place reload gives an interface its link-local and SLAAC addresses back |
| [#1983](https://github.com/aros-development-team/AROS/pull/1983) | 2026-10-30 | `b35c81ec1a` | send every IPv6 fragment, with its offset and M flag right |
| [#1986](https://github.com/aros-development-team/AROS/pull/1986) | 2026-10-31 | `1a10bfda09` | apply IPV6_MULTICAST_HOPS to UDP |
| [#1992](https://github.com/aros-development-team/AROS/pull/1992) | 2026-10-31 | `7a6f655644` | bump revision after UDP/IPv6 multicast fix |
| [#1995](https://github.com/aros-development-team/AROS/pull/1995) | 2026-10-31 | `f7af20b4a0` | size TCP segments for IPv6, and keep to the peer's MSS |
| [#1996](https://github.com/aros-development-team/AROS/pull/1996) | 2026-10-31 | `fb27f4909b` | no T/TCP by default |
| [#1997](https://github.com/aros-development-team/AROS/pull/1997) | 2026-10-31 | `7d4ed0618d` | reset a connection closed with data unread |
| [#1998](https://github.com/aros-development-team/AROS/pull/1998) | 2026-10-31 | `2aae838ba6` | random ephemeral ports, from the dynamic range |
| [#2005](https://github.com/aros-development-team/AROS/pull/2005) | 2026-11-01 | `bf196e7dc1` | IPv6/TCP conformance series (clocks, Port Unreachable, path MTU, ND queue, random values, loss recovery) |
| [#2006](https://github.com/aros-development-team/AROS/pull/2006) | 2026-11-01 | `0b819a59f1` | IPv4 ARP queue and path MTU discovery |
| [#2011](https://github.com/aros-development-team/AROS/pull/2011) | 2026-11-01 | `f6513c6801` | path MTU and ECN for TCP and UDP (group 3) |
| [#2023](https://github.com/aros-development-team/AROS/pull/2023) | 2026-11-02 | `8d0c904eae` | socket API and compatibility (group 4) |
| [#2031](https://github.com/aros-development-team/AROS/pull/2031) | 2026-11-02 | `8355df7838` | IPv6 configuration and routing (group 5a) |
| [#2050](https://github.com/aros-development-team/AROS/pull/2050) | 2026-11-02 | `6f9867b96c` | group 5a review follow-up (Redirect over static routes, RA DNS lock) |
| [#2053](https://github.com/aros-development-team/AROS/pull/2053) | 2026-11-02 | `c388bc08e9` | IPv6 zones, interfaces and address state (group 5b) |
| [#2067](https://github.com/aros-development-team/AROS/pull/2067) | 2026-11-03 | `eebbac3697` | free the event request when the driver has no more events for it |
| [#2078](https://github.com/aros-development-team/AROS/pull/2078) | 2026-11-03 | `58cdb8bac5` | TCP hardening (group 6a) |
| [#2085](https://github.com/aros-development-team/AROS/pull/2085) | 2026-11-04 | `f2b5c4a5f6` | TCP loss recovery with SACK (group 6b) |
| [#2099](https://github.com/aros-development-team/AROS/pull/2099) | 2026-11-04 | `fd975d6353` | group 6b review follow-up (SACK block walk, scoreboard size) |
| [#2105](https://github.com/aros-development-team/AROS/pull/2105) | 2026-11-05 | `f4a4deec2d` | IP_RECVTTL, the TTL a UDP datagram arrived with |
| [#2116](https://github.com/aros-development-team/AROS/pull/2116) | 2026-11-05 | `9fade4b110` | keep UDP/IPv6 headers contiguous |
| [#2153](https://github.com/aros-development-team/AROS/pull/2153) | 2026-11-07 | `65873a4272` | lifetimes and timeouts on the monotonic clock |
| [#2155](https://github.com/aros-development-team/AROS/pull/2155) | 2026-11-09 | `23ca058260` | RTT and RTO in milliseconds, TCP_INFO, slow start to local destinations |
| [#2167](https://github.com/aros-development-team/AROS/pull/2167) | 2026-11-09 | `ed5611c409` | slow start by bytes acknowledged, HyStart++, CUBIC after a slow start with no loss |
| [#2178](https://github.com/aros-development-team/AROS/pull/2178) | 2026-11-09 | `8b86c12bb9` | tap.device: report a link speed a host tap can deliver; reassembly gap, minimum MSS |
| [#2179](https://github.com/aros-development-team/AROS/pull/2179) | 2026-11-09 | `86d7014eec` | netstat -m, route with IPv6 zones and prefix lengths, link_ntoa |
| [#2193](https://github.com/aros-development-team/AROS/pull/2193) | 2026-11-10 | `3fb8b03032` | IPV6_CHECKSUM on raw IPv6 sockets; routes through a link-local router go by its zone |
| [#2194](https://github.com/aros-development-team/AROS/pull/2194) | 2026-11-10 | `fa93417c95` | TCP throughput (delayed ACKs, MICROHZ timeouts, cwnd validation, passive RTT, sana_poll budget, buffer autosizing) |
| [#2208](https://github.com/aros-development-team/AROS/pull/2208) | 2026-11-10 | `e0f2b1e9c5` | TCP loss recovery (tail loss probe, RACK, D-SACK undo), ACK-war limit, full-sized segments, deadline retransmission timer |
| [#2218](https://github.com/aros-development-team/AROS/pull/2218) | 2026-11-14 | `eb6ffb328a` | IPv4 conflict detection and ARP reachability, IP_PKTINFO, IPv6 neighbour cache per link |
| [#2277](https://github.com/aros-development-team/AROS/pull/2277) | 2026-11-14 | `66c3cb4a7f` | ifconfig, ip: allocate the SIOCGIFCONF buffers, grown until they fit (ifconfig -a and ip addr reset an Amiga) |
| [#2279](https://github.com/aros-development-team/AROS/pull/2279) | 2026-11-14 | `f795adef93` | declare ip6_output() in in6_var.h alone |
| [#2283](https://github.com/aros-development-team/AROS/pull/2283) | 2026-11-15 | `3cd88fecd9` | cunit-net-acd: wait for the interface's address to be probed |
| [#2284](https://github.com/aros-development-team/AROS/pull/2284) | 2026-11-15 | `218afd1836` | ifconfig, ip, show IPv4 aliases, with their own netmask and broadcast |
| [#2282](https://github.com/aros-development-team/AROS/pull/2282) | 2026-11-15 | `65556095eb` | answer an echo request sent to a group, IPv4 and IPv6 |
| [#2293](https://github.com/aros-development-team/AROS/pull/2293) | 2026-11-16 | `9f9aaed2f3` | an IPv4 address's broadcast from its own mask |
| [#2299](https://github.com/aros-development-team/AROS/pull/2299) | 2026-11-19 | `303b3d360b` | one IPv6 link-local address per interface; net.inet6.ip6.dad_count |
| [#2332](https://github.com/aros-development-team/AROS/pull/2332) | 2026-11-21 | `af2ef3b324` | the modules name the libraries they link |
| [#2370](https://github.com/aros-development-team/AROS/pull/2370) | 2026-11-24 | `e77b763d38` | no declaration repeated where a header has it |
| [#2448](https://github.com/aros-development-team/AROS/pull/2448) | 2026-11-30 | `d62cf1f624` | what a segment that is not the peer's may change |
| [#2449](https://github.com/aros-development-team/AROS/pull/2449) | 2026-12-03 | `81aa21fc54` | a connection opened again while the last one is in TIME_WAIT |
| [#2450](https://github.com/aros-development-team/AROS/pull/2450) | 2026-12-03 | `341d725eaf` | the configuration's tables by the size of their items (64-bit) |
| [#2456](https://github.com/aros-development-team/AROS/pull/2456) | 2026-12-03 | `158f7a8d0c` | the resolver's query IDs, and what it takes for an answer (RFC 5452) |
| [#2451](https://github.com/aros-development-team/AROS/pull/2451) | 2026-12-12 | `bf15aedc01` | cunit-net-timers: a timer request is its owner's alone |
| [#2731](https://github.com/aros-development-team/AROS/pull/2731) | 2026-12-18 | `1186a7ce14` | bound what the reassembly queues hold, and drain them under a cluster shortage |
| [#2717](https://github.com/aros-development-team/AROS/pull/2717) | 2026-12-18 | `bc5501b432` | a SANA-II read is not lost for want of memory |

# The order and decisions of 2026-12-23

Moved here from the roadmap on 2026-12-24, as recorded then. What is open, and in what order, is in the [roadmap](roadmap.md).

## Status and order (2026-12-23)

The [defect inventory](defects.md) holds each defect with its cause, evidence and state.
The owner authorized the implementation on 2026-12-23. Upstream PRs still need consultation; two
are open: [#2896](https://github.com/aros-development-team/AROS/pull/2896) (tests say what they skip) and [#2897](https://github.com/aros-development-team/AROS/pull/2897) (AT-M04).
The others wait: [PR plan](pr-plan.md). Every next item is qualified with
[the tools here](../../tests/arostcp/README.md), `run-suite.sh` and `run-after.sh`.

| Order | Item | State |
|---|---|---|
| 1 | AT-M04, AT-M07 (count), AT-M08, AT-M09, AT-M10 | corrected and qualified on hosted x86_64, on the fork's `claude/arostcp-send-iovec`. Upstream: AT-M04 open as [#2897](https://github.com/aros-development-team/AROS/pull/2897), the others not submitted |
| 2a | AT-M01 | corrected on the fork 2026-12-23, not submitted, [state](address-inventory.md#at-m01-state-2026-12-23) |
| 2b | AT-M05, needs 2a's third commit | done on the fork 2026-12-23, not submitted, [state](at-m02-design.md#at-m05-and-at-m02-state-2026-12-23). Before AT-M02 since the owner's decision of 2026-12-23: AT-M02 is built on it |
| 2c | AT-M02, needs 2b | done on the fork 2026-12-23, not submitted, [same state](at-m02-design.md#at-m05-and-at-m02-state-2026-12-23) |
| 2d | AT-M14, AT-M03 | done on the fork 2026-12-23, not submitted, [state](address-inventory.md#at-m14-at-m03-at-m18-and-at-m20-state-2026-12-23) |
| 2d | AT-M18, brought forward; AT-M20, found with AT-M14 | done on the fork 2026-12-23, not submitted, same state |
| 2e | AT-M06 | done on the fork 2026-12-23, not submitted, [state](at-m06-design.md#at-m06-state-2026-12-23) |
| 2f | [Integrated qualification](roadmap.md#qualification-still-owed) | Q1 done on hosted x86_64, one CPU and SMP, 2026-12-23: every failure left is in the inventory. **Open:** m68k, big-endian, a real Rust program |

**Order decided by the owner, 2026-12-23.** Each correction on a branch of its own wherever it can be. On the fork only: no
submission upstream is authorized.

| | Item | Decision or condition | State |
|---|---|---|---|
| 3a | AT-M25, the guard in `getifaddrs()` | approved; who owns the memory stays as it is. **Fully qualified only with a real Rust program** | **on the fork**, `claude/at-m25-getifaddrs-guard`, on AT-M02 |
| 3b | AT-P01, no mbuf for a TCP template | approved: the header from the PCB, as FreeBSD came to do; TCP's semantics kept; performance, memory, IPv4, IPv6, SMP to be assessed | **done on the fork**, `claude/at-p01-tcp-header`, independent. [Result](pool-study.md#two-fronts). **Accepted by the owner 2026-12-23 for hosted x86_64, one CPU and SMP; m68k stays to be qualified** |
| 3c | AT-M21, next free number with a generation | brought forward, right after AT-P01 | **done on the fork**, `claude/at-m21-ifindex`, on AT-M14 |
| 3d | AT-M28, reassembly; AT-M29 with AT-M31, options of Neighbor Discovery | AT-M31 found on the way, same cause | **done on the fork**, `claude/at-m28-reassembly`, `claude/at-m29-ndoptions`, independent |
| 3e | AT-M22 with AT-M27 | state by interface | **done on the fork**, `claude/at-m22-ndstate`, `claude/at-m27-perlink`, independent of each other |
| 3f | AT-M23, AT-M24 | on AT-M22's state | **done on the fork**, `claude/at-m23-linkmtu`, `claude/at-m24-solicit`, each on AT-M22 |
| 3g | AT-M32, AT-M33, AT-M34; AT-M35, found with AT-M32 | **approved by the owner 2026-12-23**, before the pool's measures on m68k | **on the fork's side**, each on a branch, tested one by one ([evidence](evidence/2026-12-23-m32-m35/README.md)); summed in `claude/arostcp-integration-4`. **Qualified in integration-5**, x86_64 UP and SMP, m68k |
| 3h | AT-M36, the cause of the connections lost on m68k | a regression of ours (#2155), High | **on the fork's side**, `claude/at-m36-rtobackoff`, independent of the others; **qualified** in `claude/arostcp-integration-5`, x86_64 UP and SMP, m68k. [Origin and genealogy](defects.md#at-m36-inherited-order-our-regression) |
| 3i | AT-M13, AT-M16 and the alias prefix into the sum | **missing there**: qualified only by themselves; AT-M13 is memory corruption, High | open; first of the next sum, `net/if.c` conflicts |
| 4 | Characterization on m68k | before the pool's architecture | **done in emulation, 2026-12-23**: the suite with a network, 519 of 519 tests run; the pool at rest, closed by client, server and both, and exhausted ([evidence](evidence/2026-12-23-m36-m68k/README.md)). Open: a real Amiga, a second interface |
| 5 | AT-P02 with AT-P03, [the pool](pool-study.md) | **architecture open** | the study starts from the [brief](pool-architecture-brief.md), in a session of its own |
| 6 | AT-M12, AT-M15, AT-M17, AT-M19, AT-M11, AT-M30; AT-T03, T05, T08, T09 | | open, lower |
| 7 | AT-E01, with AT-M26 | endianness audit, required by AGENTS.md | open, not started |
| - | AT-P04 | investigation | |

**Whole qualification of the sum, 2026-12-23**, with the validated tools: `claude/arostcp-integration-2` `0a04ac8810` (the earlier sum with
3a to 3d). One CPU: 546 of 546 tests run pass. SMP: 545, the one failure is `AUTOSIZE` (AT-T03, for AT-P03; no mbuf is short in it).
12 checks skipped, known and judged. [Evidence](evidence/2026-12-23-m25-p01-m21-m28-m29/README.md). AT-M28 and AT-M29 are with this
qualified on hosted x86_64, one CPU and SMP. **Then with 3e and 3f**, `claude/arostcp-integration-3` `b4d4e93ad8`: 557 of 557, and 556 on SMP
with the same single failure ([evidence](evidence/2026-12-23-m22-m27-m23-m24/README.md)). **Then with 3g and 3h**, `claude/arostcp-integration-5`
`5a32868f9f`: 569 of 569, 568 on SMP with the same failure, and 519 of 519 on an emulated m68k ([evidence](evidence/2026-12-23-m36-m68k/README.md#5-the-whole-suites)).
**Stay open:** a real m68k, the byte vectors of Q3 (the suite passing on big-endian does not stand for them), a real
Rust program, reloads under load on SMP.

## Integrated qualification: plan

One qualification of the sum of the items, not one for each. Q1 has run, 2026-12-23; **Q2 to Q5 have not.**

| Part | What | Needs | Done when |
|---|---|---|---|
| Q1, SMP: **run**; reloads under load on SMP not | whole suite and the probes of each item with their controls, 4 CPUs, several rounds; reloads under load | exists: the SMP layer and `run-suite.sh` | no failure that is not in the inventory; each control still fails |
| Q2, m68k | the stack, `libnet.a`, the tests of AT-M01 to M06, M14, M18, M20 run, not only compiled; 1 MB pool | **done in emulation, 2026-12-23**: Amiberry, an A2065 board | the same tests pass; memory at rest and code size noted |
| Q3, big-endian | byte vectors for what goes over the wire and for native structures (ports, indices, zones, messages of `NET_RT_IFLIST`), little-endian as control | m68k is big-endian and 32-bit: Q2's guest serves both. With AT-E01 | vectors equal; results for LE and BE recorded apart |
| Q4, Rust | a real program: `std`'s own list, one that calls ours, both in one program with `-lnet` first and last; then LTO | **missing: a Rust toolchain for AROS here.** The patch in the tree is for 1.98.1 | the right pair each time; the list freed |
| Q5, consumers | libwebsockets without its map of `ioctl`; Matter's enumeration; libssh, which declares `if_nametoindex()` | authorization to work in those repositories | as before or better, workarounds removed one by one |

**Order:** Q2 with Q3 next, as they have waited longest. Q4 before AT-M02 and AT-M25 are
submitted. The sum for Q1 includes
`claude/arostcp-send-iovec`, with the corrections of what used to fail.

Since then Q2 has run, in emulation, as its line says; the state in force is in the [roadmap](roadmap.md#qualification-still-owed).
