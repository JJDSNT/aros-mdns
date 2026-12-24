# AROSTCP roadmap

Scope: general AROSTCP evolution, including fixes, performance, protocol compliance and interoperability. AROS upstream remains the canonical integrated stack.
mDNS/DNS-SD has [its own roadmap](../mdns/roadmap.md).

**This page is enough to know where the project is going and what is open.** "None recorded" under "accepted when" means that no criterion was written, not that there is none to meet. Behind it: [contributions](contributions.md) for the state of each correction with the upstream,
[defects](defects.md) for causes and evidence.

## At a glance, 2026-12-24

The items are grouped by four themes, to be read more easily. **The themes are not milestones and set no order**; the order is [the sequence](#the-sequence), one for all.
"Done" is about the items of this roadmap: corrected and tested **on the owner's fork, not in the upstream**. What the upstream has accepted is in the [contributions](contributions.md#merged).

| Theme | Items | Done | Open |
|---|---|---|---|
| [1. Functional modernization](#1-functional-modernization) | interfaces and addresses, socket API, IPv6, TCP | AT-M01 to M06, M08, M10, M14, M18, M20 to M25, M27 to M29, M31 to M36 | AT-M13, M16 and the alias prefix (AT-M01) into the integrated stack; AT-M11, M12, M15, M17, M19 |
| [2. Performance and memory management](#2-performance-and-memory-management) | send path, mbuf pool, buffers | AT-M07 (count), M09, P01 | **AT-P02 with P03, architecture open**; AT-P04, M30, T03 |
| [3. Portability and endianness](#3-portability-and-endianness) | m68k, byte order, qualification of the sum | Q1, one CPU and SMP, **but on SMP one test fails now and then (`AUTOSIZE`, AT-T03) and reloads under load were not run**; Q2, m68k, in emulation only | AT-E01 with M26; Q3 to Q5; a real Amiga |
| [4. Evolution of the integration with SANA-II](#4-evolution-of-the-integration-with-sana-ii) | observability of the interfaces | - | AT-S00 to S06, planned, not begun |

**Integrated stack:** `claude/arostcp-integration-5`, `5a32868f9f`. Suite: hosted x86_64, one CPU 569 of 569; SMP 568 of 569 (`AUTOSIZE`, AT-T03); m68k, emulated, 519 of 519
([evidence](evidence/2026-12-23-m36-m68k/README.md)). **Upstream:** two PRs open, #2896 and #2897; the rest waits for the owner.

## The sequence

Decided by the owner on 2026-12-17 and 2026-12-23.

| Step | What | Theme | State |
|---|---|---|---|
| 1, 2a to 2e | AT-M01 to AT-M10, M14, M18, M20 | 1, 2 | done on the fork; AT-M04 submitted, #2897 |
| 2f | [Qualification](#qualification-still-owed), Q1 to Q5 | 3, 1 | Q1 and Q2 done but for what is listed there; Q3 to Q5 open |
| 3a to 3h | AT-M25, P01, M21, M28, M29 with M31, M22, M27, M23, M24, M32 to M36 | 1, 2 | done on the fork. AT-M25 owes a real Rust program |
| **3i** | **AT-M13, AT-M16 and the alias prefix into the integrated stack** | 1 | **open, first of the next sum** |
| 4 | Characterization on m68k, before the pool's architecture | 3, for 2 | done in emulation. Open: a real Amiga, a second interface |
| **5** | **AT-P02 with AT-P03, the pool** | 2 | **architecture open**; a session of its own |
| 6 | AT-M12, M15, M17, M19, M11, M30; AT-T03, T05, T08, T09 | 1, 2; T05, T08, T09 all | open, lower |
| 7 | AT-E01, with AT-M26 | 3 | open, not started |
| - | AT-P04, an investigation | 2 | open |
| after AT-M | AT-S00 to AT-S06 | 4 | planned; implementation not authorized |

AT-M comes before discretionary AT-S work; a critical defect that is demonstrated does not wait for that order.

## 1. Functional modernization

**Done**

- Not submitted: **interfaces and addresses** (AT-M01 to M03, M05, M06, M14, M18, M20, M21, M25): one inventory inside the stack, read by all, with public `getifaddrs()`,
  names and indices, the routing sysctl and `ioctl()`; **IPv6** (AT-M22 to M24, M27 to M29, M31 to M35): state and limits for each interface, reassembly, options; **TCP** (AT-M36): the timeout, a regression of ours.
- Not submitted, **interfaces and their drivers**, which touch SANA-II: AT-M08, an interface down and up at once; AT-M10, late replies that acted on its new state. Seen only with `tap.device`.
- Submitted, waiting for review (#2897): AT-M04, the caller's `iovec` left alone.

**Open**

| Step | Item | Accepted when |
|---|---|---|
| 3i | AT-M13, AT-M16, alias prefix: qualified only by themselves, **missing in the integrated stack**. AT-M13 is memory corruption, High. First of the next sum | none recorded |
| 6 | AT-M11: with two units of one driver open, one taken down does not put its unit offline. By reading; effect on hardware not measured | none recorded |
| 6 | AT-M12: a configuration reload takes an unchanged interface's IPv6 link-local address out of use for about 1.7 s | open question: [does a reload count as an assignment](defects.md#at-m12-ipv6-after-a-reload) (RFC 4862)? |
| 6 | AT-M15: address and interface lists read without a lock. By reading, not reproduced | API lock and `spl` around the readers ([contract](address-inventory.md#locks)) |
| 6 | AT-M17: the routing socket's address messages in another order than the BSDs'. By reading, not reproduced | none recorded |
| 6 | AT-M19: `<net/if.h>` does not compile alone | none recorded |

## 2. Performance and memory management

**Done**

- AT-M07, `send()` counts what it took; AT-M09, TCP out of mbufs neither ends early nor stops; AT-P01, no mbuf kept for each closed connection.
- Measured: all connections share one pool, 4 MB by default and 1 MB on m68k; a socket's buffer reserves nothing, so a few dozen stalled connections can take it all ([study](pool-study.md)).

**Open**

| Step | Item | Accepted when |
|---|---|---|
| 5 | **AT-P02, the pool**: exhaustion, waiting for memory (AT-M07's other half), sharing between connections. No architecture is chosen; the study starts from the [brief](pool-architecture-brief.md) | With 40, 80 and 110 stalled readers, with and without TLS, over a network and the loopback, and with the workaround removed: every transfer complete, other connections still served in bounded time, no spinning, no stall after the readers resume. Same on m68k with its 1 MB. No regression in throughput or memory at rest. From AT-M07: a nonblocking socket reports "would block" and becomes writable when memory returns; a blocking one waits, and can be interrupted |
| 5 | **AT-P03, buffer sizes and the MSS**, one design with AT-P02 | Defaults that relate number of connections, pool and MSS, written down with their reasons. An explicit `SO_SNDBUF` or `SO_RCVBUF` keeps its meaning. Loopback throughput is not made worse, and external throughput is measured at 10, 50 and 100 ms of round trip |
| 6 | AT-M30: `netstat -m` never counts a denied request; with AT-P02. **Divergence on record, to be judged later:** the [brief](pool-architecture-brief.md) of the pool would have it done first; the order in force is step 6 | none recorded |
| 6 | AT-T03: on SMP the send buffer may not grow; for AT-P03 | none recorded |
| - | AT-P04, responsiveness under contention: the stack's part is not shown | The last observation is [attributed with a measurement](pool-study.md#at-p04-responsiveness-under-contention): the same test on Linux under equal load, and in the guest the time between data ready and task woken, apart from the time without CPU. The existing netdiag counters come first. If the stack has no part in it, this item closes without a change |

**Binding on the study**

- P01, P02 and P03 are one problem: no correction of one settles a division of the pool. A larger default, or a special case for TIME_WAIT, only moves the point.
- Do not duplicate what exists: #2731 (reassembly bounded, protocols drained), #2717 (interfaces' reads), `ca92f92f29` (the pool's own locks), `7330da0475` (a smaller pool on a small machine).
- Compare `sosend()`, `m_clalloc()`, `m_retry()` and `sbreserve()` in Net/2, the 2009 import and today; then how FreeBSD, and NetBSD where useful, wait for memory.
- A change in when `send()` returns `ENOBUFS` needs an audit of its consumers.
- Afterwards, requalify libwebsockets and try to remove its workarounds one by one.

## 3. Portability and endianness

Nothing may depend on word size or byte order; a compilation does not stand for a run.

**Done.** The whole suite ran on m68k, 32-bit and big-endian, with a network, in emulation; the pool was measured there at rest, closed by client, server and both, and exhausted.

**Open**

| Step | Item | Accepted when |
|---|---|---|
| 7 | AT-E01: the endianness audit required by AGENTS.md, with AT-M26: `FIONREAD` and `FIONBIO` by `IoctlSocket()` on a 64-bit big-endian target. By reading; no known target has it | see [AGENTS.md](../../AGENTS.md); byte vectors with Q3 |
| 4 | m68k: a real Amiga; a second interface | as Q2, below |

### Qualification still owed

One qualification of the sum, not one for each item. It concerns all four themes.

| Part | What | Needs | Done when |
|---|---|---|---|
| Q1, SMP: **run**, but for reloads under load | whole suite and the probes of each item with their controls, 4 CPUs, several rounds; reloads under load | exists: the SMP layer and `run-suite.sh` | no failure that is not in the inventory; each control still fails |
| Q2, m68k: **done in emulation** | the stack, `libnet.a`, the tests of AT-M01 to M06, M14, M18, M20 run, not only compiled; 1 MB pool | a real machine | the same tests pass; memory at rest and code size noted |
| Q3, big-endian: **open, next** | byte vectors for what goes over the wire and for native structures (ports, indices, zones, messages of `NET_RT_IFLIST`), little-endian as control | Q2's guest; with AT-E01 | vectors equal; results for LE and BE recorded apart. The suite passing on big-endian does not stand for them |
| Q4, Rust: **open** | a real program: `std`'s own list, one that calls ours, both in one program with `-lnet` first and last; then LTO | **a Rust toolchain for AROS, missing here**; the patch in the tree is for 1.98.1 | the right pair each time; the list freed. **Before AT-M02 and AT-M25 are submitted** |
| Q5, consumers: **open** | libwebsockets without its map of `ioctl`; Matter's enumeration; libssh, which declares `if_nametoindex()` | authorization to work in those repositories | as before or better, workarounds removed one by one |

The tests' own open defects, step 6: AT-T05 (12 checks not made in these guests), AT-T08 (a read without a time limit), AT-T09 (a wrong assumption about routes).

## 4. Evolution of the integration with SANA-II

How AROSTCP uses SANA-II, not a redesign of the specification: the use, in the stack, of the statistics and diagnostics SANA-II already has: the gap is in the stack, not in the specification. A driver's limitations are a separate matter.

**Open**

| Step | Item | Accepted when |
|---|---|---|
| after AT-M | AT-S00: inventory of counters and statistics, reproduced | gates and acceptance of each in [SANA-II observability](sana2-observability.md#proposed-delivery-gates) |
| | AT-S01: the stack's own counters right (`netstat -i`) | |
| | AT-S02, S03: the driver's statistics, by type of packet and global | |
| | AT-S04: error events; may go on its own once the life of requests is proven | |
| | AT-S05: one coherent view, through what exists | |
| | AT-S06: integrated qualification, and what each driver supports | |

`netdiag` stays what it is, the direct reading of a stalled stack; no second set of counters. AT-S does not depend on AT-M, nor AT-M05 on it.

## Rules for every item

- **Authorization.** Implementation of the AT-M and AT-P items was authorized on 2026-12-23, except the pool's architecture. **Every upstream PR needs the owner's word.** AT-S is planning only.
- **One inventory.** One canonical list of interfaces and addresses in the stack; `getifaddrs()`, names, indices and the sysctl read it and never walk on their own.
- **An Amiga stack.** Task-owned library bases and errno, Exec signals and `WaitSelect()`, native lifetimes, the SANA-II abstraction. BSD and POSIX surfaces are added where useful, not a Unix layer nor a
  rewrite. Where one conflicts with a documented native contract, the alternatives are recorded and approval is sought.
- **References, in this order.** The [genealogy](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/AI_context/research/2026-12-12-arostcp-genealogy.md): 4.3BSD Net/2, AmiTCP/IP, the import of 2009 (`25a943599a`), KAME for IPv6. FreeBSD first for modern contracts,
  NetBSD and OpenBSD where useful. Linux is for interoperability, not the model. Revisions, reasons and licences are recorded.
- **Kinds kept apart.** Protocol obligations, API semantics, optional management features and intended differences are not the same thing.
- **Reproduce first,** on the pinned upstream and SDK; do not redo merged work. Each correction on a branch of its own wherever it can be.
- **Qualify** with [the tools here](../../tests/arostcp/README.md): IPv4 and IPv6, aliases, link-local zones, removal while in use, partial I/O, errors, failed allocations, old consumers, ABI, word size, alignment and
  byte order. Hosted x86_64 first, then m68k. Throughput, CPU and memory against the pinned baseline. No polling; inventories on demand.
- **Consumers.** Correct the cause in the stack, so that workarounds do not become permanent; but a consumer is not changed automatically. Matter Express and mDNS do not wait for this roadmap.
