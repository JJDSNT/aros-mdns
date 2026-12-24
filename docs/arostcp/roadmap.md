# AROSTCP evolution roadmap

Scope: general AROSTCP evolution, including fixes, performance, protocol compliance and interoperability, regardless of relation to discovery.

Status: awaiting incremental recovery of existing roadmaps, patches, upstream PRs and qualification evidence. This placeholder does not replace historical milestones. Cross-reference [mDNS/DNS-SD](../mdns/roadmap.md) where relevant. AROS upstream remains the canonical integrated stack.

## Status and order (2026-12-23)

The [defect inventory](defects.md) holds each defect with its cause, evidence and state.
The owner authorized the implementation on 2026-12-23. Upstream PRs still need consultation; two
are open: [#2896](https://github.com/aros-development-team/AROS/pull/2896) (tests say what they skip) and [#2897](https://github.com/aros-development-team/AROS/pull/2897) (AT-M04).
The others wait: [PR plan](pr-plan.md). Every next item is qualified with
[the tools here](../../tests/arostcp/README.md), `run-suite.sh` and `run-after.sh`.

| Order | Item | State |
|---|---|---|
| 1 | AT-M04, AT-M07 (count), AT-M08, AT-M09, AT-M10 | corrected and qualified on hosted x86_64, on the fork's `claude/arostcp-send-iovec`. Upstream: AT-M04 open as [#2897](https://github.com/aros-development-team/AROS/pull/2897), the others not submitted |
| 2a | AT-M01 | corrected on the fork 2026-12-23, not submitted, [state](#at-m01-state-2026-12-23) |
| 2b | AT-M05, needs 2a's third commit | done on the fork 2026-12-23, not submitted, [state](#at-m05-and-at-m02-state-2026-12-23). Before AT-M02 since the owner's decision of 2026-12-23: AT-M02 is built on it |
| 2c | AT-M02, needs 2b | done on the fork 2026-12-23, not submitted, [same state](#at-m05-and-at-m02-state-2026-12-23) |
| 2d | AT-M14, AT-M03 | done on the fork 2026-12-23, not submitted, [state](#at-m14-at-m03-at-m18-and-at-m20-state-2026-12-23) |
| 2d | AT-M18, brought forward; AT-M20, found with AT-M14 | done on the fork 2026-12-23, not submitted, same state |
| 2e | AT-M06 | done on the fork 2026-12-23, not submitted, [state](#at-m06-state-2026-12-23) |
| 2f | [Integrated qualification](#integrated-qualification-plan) | Q1 done on hosted x86_64, one CPU and SMP, 2026-12-23: every failure left is in the inventory. **Open:** m68k, big-endian, a real Rust program |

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

**How AT-P01, P02 and P03 hang together.** P01's templates are what fills the mbufs; P02's fixed division is why nothing
gives way; P03's buffers are what turned the pool into clusters. So no correction of one that settles a division of the
pool: a larger default, or a special case for TIME_WAIT, would only move the point.

**For AT-P02/P03, do not duplicate what exists:** #2731 bounds the reassembly queues
(`nmbclusters / 16`) and drains the protocols on a cluster shortage; #2717 keeps the interfaces'
reads through a shortage; `ca92f92f29` gave the pool and the socket buffers their own locks and
hands a write over as one chain; `7330da0475` starts with a smaller pool on a small machine.
From AT-T03, for AT-P03: on SMP the send buffer may never fill, and then does not grow, in about
a quarter of the transfers over the loopback; whether that costs throughput was not measured. With
one CPU 73 to 93 % of the tries to grow are refused by the pool's limits, near 400 to 490 KB of a
ceiling of 768 KB. `fault/autosize-count.patch` counts both.
Not found among them: a share kept for each connection, and waiting for memory. The
[fault injection](../../tests/arostcp/README.md#fault-injection-fault) is ready for it.

## Matter-derived socket and interface compatibility gaps (2026-12-17)

**Owner decision (2026-12-17): prioritize this roadmap within the AROSTCP workstream**, ahead of discretionary SANA-II observability work, using the native AROS architecture and the stack's BSD lineage as the design baseline. This supersedes the earlier planning-only priority statement. Keep the Matter Express and mDNS workstreams independent; do not interrupt active deliveries, reopen accepted milestones, or make Matter Express conditional on completing this roadmap. Reconcile historical work and current upstream before implementation. This priority decision is not authorization to submit upstream PRs or introduce an incompatible ABI.

Provenance: aros-matter branch `matter-express`, commit `30995bee9366188aaf1924b823e45f4f89904bc8`; [bring-up notes](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-bringup.md), [ME1 socket probes and IPv6 interface enumeration](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-me1.md). The port's task-owned socket context and native ioctl snapshot are already exercised on hosted AROS; these are consumer adaptations, not qualification of the proposed generic API. Pin and inspect current upstream AROSTCP and SDK before changes, and reproduce each deficiency independently.

| ID | Recovered gap and proposed scope | Acceptance / dependency |
|---|---|---|
| AT-M01 | Accurate per-address interface inventory: IPv6 mask ioctl reported to select the first address rather than the requested alias; private enumeration omits IPv6 masks. Audit existing IPv4/IPv6 ioctl contracts, flags, scopes, prefix lengths and variable-length addresses. | Distinct aliases on one interface with different prefix lengths return the correct mask; preserve link-local zones, flags and interface identity; test additions/removals, empty results and large alias sets. |
| AT-M02 | Public BSD-compatible `getifaddrs()` / `freeifaddrs()` API with an agreed SDK header, ABI and allocator ownership. Existing private `getifaddrs(struct ifaddrs **, struct SocketBase *)` is not the public API and cannot simply be exported unchanged. | Complete IPv4/IPv6 snapshots, accurate masks for aliases, interface flags, names and applicable address fields; correct allocation/free and partial-failure cleanup; task-local socket-base semantics and compatibility with existing consumers. Depends on AT-M01 or equivalent canonical inventory. |
| AT-M03 | Interface index-to-name lookup: `SIOCGIFNAME` reportedly unavailable in the hosted stack; the Matter port uses its snapshot. Audit existing native and public equivalents, then supply the missing contract if confirmed. | Correct round trip between index and name, including invalid and removed indices, bounded output and existing name-to-index behavior; no redundant inventory implementation. Coordinate with AT-M01/M02. |
| AT-M04 | Scatter/gather caller-vector preservation: the Matter wrapper copies `iovec` arrays because `sendmsg()` / `recvmsg()` advance them in-place; static comparison confirms this divergence is present in the 2009 AROSTCP import and absent at the public API boundary in Net/2. See [AT-M04 historical diagnosis](#at-m04-historical-diagnosis-and-design). Verify advertised native/POSIX compatibility contracts and reproduce before selecting a fix; audit adjacent vectored APIs without expanding scope automatically. | Caller vector bases/lengths preserved where required, correct byte counts and receive metadata, multiple/zero-length vectors, partial transfers, nonblocking errors, IPv4/IPv6 and existing regressions. |
| AT-M05 | BSD routing sysctl interface dump (`NET_RT_IFLIST` or the documented compatible AROS contract): recorded as absent; implement as a planned compatibility feature, independently of the public getifaddrs API's choice of backend. Preserve native ioctl access. | Reconcile existing upstream functionality and define the BSD-compatible public MIB/message layout; test size negotiation, variable-length routing records, interface identity, aliases, address flags/scopes, snapshot changes, malformed requests and memory/error handling. Coordinate with AT-M01/M02; do not duplicate enumeration. |


### AT-M06: state, 2026-12-23

`claude/at-m06-ioctl`, `6ba58f9a97`, on upstream `aae1127b75`, alone. [Design](at-m06-design.md),
[evidence](evidence/2026-12-23-at-m06/README.md). With the others: `claude/arostcp-m03-to-m20`, `04f3edfdc5`.

- **`ioctl()` and `IoctlSocket()` are one body**, so results and errors are the same. `FIONBIO` with its NULL
  query and `FIONREAD` as before.
- **Accepted when** the two agree for every request about an interface, errors included; the usual loop for
  `SIOCGIFCONF` ends; what is an `int` for programs writes an `int`; tasks without a base are served.
  `cunit-net-ioctl` 5 of 5, 0 of 5 on the reference stack.
- **libwebsockets' own `getifaddrs()`**, unchanged but for a limit on its allocator, lists the interfaces;
  before, it asked for memory without end. The port's map of `ioctl` to `IoctlSocket` can go when the
  stack it runs on has this; nothing was changed there.
- **Suite**, whole, 2026-12-23. With AT-M06 (`04f3edfdc5`): one CPU 78 PASS, 3 PARTIAL, 4 FAIL of 85 programs, the four known;
  SMP 79, 3, 3. Integrated with the send path (`claude/arostcp-integration`, `8e18e78978`): one CPU 86, 3, 1 of 90; SMP 85, 3, 2. The four known
  failures are gone. What is left is `tcpinfo` and, on SMP, `timers`: the [pool](pool-study.md) and AT-T03, both on the reference
  as well. **No regression found.**
- **Functional acceptance given by the owner, 2026-12-23, for hosted x86_64, one CPU and SMP.** The other platforms stay to be qualified.

### Two questions of design, 2026-12-23

Asked by the owner before AT-M06. Evaluated by experiment, registered, **not implemented**.

| Question | Conclusion | To correct | Accepted limitation |
|---|---|---|---|
| AT-M14: does a 16-bit index identify an interface? | [Yes until it wraps](address-inventory.md#the-index-as-an-identity-what-16-bits-guarantee), then not even live ones differ | AT-M21: next free index, never 0 nor in use, **and** a private generation for the filter hooks, the one holder that outlives its interface; both tried as prototypes | a number kept by a program has no generation, here as in the BSDs |
| AT-M02: do `getifaddrs()` and `freeifaddrs()` always match? | [Not always](at-m02-design.md#one-provider-for-the-pair): the order of the link can mix two providers | AT-M25: a guard inside our `getifaddrs()`, which refuses when the program's `freeifaddrs()` is not ours. The header stays as it is | it refuses, it does not repair: the program has to be linked right |

### Integrated qualification: plan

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

### AT-M14, AT-M03, AT-M18 and AT-M20: state, 2026-12-23

Four items, each with its own branch, test and acceptance. [Evidence](evidence/2026-12-23-at-m14-m03-m18-m20/README.md).

| Item | Branch, commit | Contract | Accepted when | Result, hosted x86_64 |
|---|---|---|---|---|
| AT-M18 | `claude/at-m18-sysctl-length`, `b18c14b389`, on upstream | what serves a name always has a length, 0 if the caller gave none | set without a length works; a buffer without one is `ENOMEM` and untouched, as FreeBSD | yes; the control stops the stack |
| AT-M14 | `claude/at-m14-iflookup`, `27e354fd3b`, on AT-M01's `46c3d1e536` | [who may use an interface found by name](address-inventory.md#an-interface-found-by-name) | a reload cannot free an interface in use; nothing kept names another interface; the caller's name is only read | yes, with a control for each; one CPU and SMP |
| AT-M03 | `claude/at-m03-ifname`, `b744af5b25`, `34aab8346a` and one for net.lib, on AT-M02 | RFC 3493's four calls in `libnet.a`; `SIOCGIFNAME` | every way agrees; `ENXIO` for invalid and removed; at most `IFNAMSIZ` written; errno kept on success | yes; one CPU and SMP |
| AT-M20 | `claude/at-m20-onoffline`, `46d7c5a131`, on AT-M14 | TRUE is online | as named, repeated calls too | yes |

- **Why AT-M18 came forward.** It was thought medium; reproduced, one correct BSD call stops the
  network of the whole machine. One line, needs nothing, beside AT-M05's work.
- **AT-M03 adds no enumeration and no vector.** The four calls format `getifaddrs()`'s list, as the BSDs'
  do. `SIOCGIFNAME` was in `<sys/ioctl.h>` already. `<clib/miami_protos.h>` got RFC 3493's types, the
  same registers. `if_index` of `struct if_nameindex` stays `unsigned long`, not RFC 3493's
  `unsigned int`: `miami.library` gives that structure to programs.
- **Together:** `claude/arostcp-m03-m14-m18-m20`, `9af93c8ae8`, with [one commit more](evidence/2026-12-23-at-m14-m03-m18-m20/README.md) for AT-M05 and AT-M18.
- **Not done:** m68k and big-endian runs, the whole suite on SMP, a real Rust program.

### AT-M05 and AT-M02: state, 2026-12-23

**Accepted by the owner as working in the environment tested, 2026-12-23** (hosted x86_64).
Qualification still owed: m68k, big-endian, a real Rust program, the whole suite on SMP.

Two items, two commits, each with its own test and acceptance. [Design, approved](at-m02-design.md),
[contracts](address-inventory.md), [evidence](evidence/2026-12-23-at-m05-m02/README.md).

| Item | Branch, commit | Accepted when | Result, hosted x86_64 |
|---|---|---|---|
| AT-M05 | `claude/at-m05-iflist`, `e08509ea48`, on AT-M01's `46c3d1e536` | the sysctl has what `SIOCGIFCONF` has, in its order, with flags, netmask, other end and zone; family and index filters; whole messages or `ENOMEM` for a buffer of any size; malformed names refused; FreeBSD's own reader understands it | `cunit-net-rtiflist` 5 of 5, 0 of 5 without the commit; FreeBSD stable/8's `getifaddrs()` gives the list ours gives |
| AT-M02 | `claude/at-m02-getifaddrs`, `132ca22a64`, on the above | the list agrees with every request; no base needed, any task; memory is the program's; whole or an error; old and absent stacks answered; lives with a program's own pair | `cunit-net-getifaddrs` 2 of 2, 0 of 2 on the older stack; `getifa`, `getifa-fault`, link tests |

Not done: run on m68k or any big-endian target (compiled for m68k only); the whole suite on SMP; a
real Rust program (no toolchain here, the link was simulated in C); libwebsockets or Matter on it.

### AT-M01: state, 2026-12-23

Three commits, each on a branch of its own from upstream `aae1127b75`, none needing another nor PRs 1
to 5; together on the fork's `claude/arostcp-at-m01`. [Evidence](evidence/2026-12-23-at-m01/README.md),
[the inventory's contracts](address-inventory.md), [submission plan](pr-plan.md#at-m01-three-prs-proposed).

| Branch, commit | What was wrong | Now |
|---|---|---|
| `claude/at-m01-2-ifconf`, `b090a1e7db` | `SIOCGIFCONF` wrote past the caller's buffer (AT-M13) and read the lists while the stack could free an address (AT-M16) | whole entries only, and `spl` |
| `claude/at-m01-1-prefix6`, `df4c2bd350` | `SIOCGIFNETMASK_IN6` and `SIOCGIFDSTADDR_IN6` answered for the first address, whichever was named; the second also on interfaces that are not point-to-point | the address named; `EINVAL` where there is no other end |
| `claude/at-m01-3-inventory`, `46c3d1e536` | the stack's own list lost addresses and interfaces in silence, had IPv6 twice, no flags, no netmask; `SIOCGLIFADDR` in another order and without `spl` (AT-M16) | one complete list from `if_addrlist`, the same for all |

- **The silent loss.** The private `getifaddrs()` asked `SIOCGIFCONF` with 1024 bytes and
  `SIOCGLIFADDR` with 32 entries. Neither request says that something did not fit, and it did not ask
  again. Visible outside: with 40 aliases on lo0, `eth0`, `eth1` and `sit0` had no index and no name.
  That was AT-M01's to correct, as it is the inventory. AT-M02's part is what a program sees: the
  header, who frees the memory, the zone of link-local addresses.
- **Point-to-point, qualified** with a 6in4 tunnel: two addresses, each with its own other end and
  prefix; the internal list and the ioctls say the same for IPv4 and IPv6
  ([dump](evidence/2026-12-23-at-m01/inventory.txt)).
- **For AT-M02 and AT-M05** the source is the internal `getifaddrs()`; neither adds another walk.
- **Audit of the other readers of `if_addrlist`:** AT-M14 and AT-M15 registered, by static analysis, not corrected here.
- **Shared lines only:** `mmakefile.src` (neighbouring test names) and, on submission, `version.h`.
- **Qualified** on hosted x86_64: each commit alone and the sum, whole suite on one CPU, no failure that
  upstream does not have; the new tests and the race test also on SMP.
- **Not run:** the whole suite on SMP; m68k (compiled); any big-endian or 32-bit target.

### Findings from the WebSockets port (2026-12-23)

Registered with the owner's authorization after W1 of [aros-websockets](https://github.com/JJDSNT/aros-websockets) was accepted ([evidence](https://github.com/JJDSNT/aros-websockets/blob/main/AI_context/research/W1-evidence.md)). Measured on hosted x86_64, AROS `d02e9b6ff6`; sources read at `5728b2fb7e`, where the file concerned is identical. Registration only: no priority change and no implementation authorized.

| ID | Classification | Finding | Scope and acceptance |
|---|---|---|---|
| AT-M06 | Deficiency of the existing infrastructure, reproduced | Portable `ioctl()` on a socket cannot list interfaces. posixc dispatches the request to the stack's descriptor hook, and `fdh_sock_ioctl()` (`bsdsocket/api/amiga_fdhooks.c`) handles only `FIONBIO` and `FIONREAD`; every other request returns `EINVAL`. `IoctlSocket()` on the same socket answers `SIOCGIFCONF` correctly. Consumers that take `EINVAL` for "buffer too small", as libwebsockets does, grow the buffer until memory runs out | Interface requests give the same results through `ioctl()` and `IoctlSocket()`, including errors, or an explicit decision to support a subset and return an error that callers do not mistake for a short buffer. Existing `FIONBIO` and `FIONREAD` behavior, including the `NULL` query, unchanged |
| AT-P01 | Investigation and optimization opportunity. **Not a leak, and not a demonstrated defect**. [Diagnosed 2026-12-23](pool-study.md): one mbuf for each PCB in TIME_WAIT, unneeded as information; two alternatives, open | A closed loopback connection keeps about 5 KB of system memory, counting both ends, while in TIME_WAIT (2 × MSL, 60 s). Eight cycles of 50 connections held about 2.1 MB; nearly all of it returned after 60 s. A program using only bsdsocket calls shows the same. 184 to 250 KB remained afterwards, not explained yet | Find what is held (protocol control blocks, socket buffers, mbufs) and whether buffers can be released on entering TIME_WAIT, as BSD descendants do. TIME_WAIT itself and its duration are correct protocol behavior and stay. Measure on m68k, where it weighs most. Repeat the bursts to see whether the remainder is a fixed pool |

**AT-M06 and AT-M02.** They are related but neither replaces the other. AT-M02 adds the public `getifaddrs()`, which can read the inventory inside the stack and does not need `ioctl()`. AT-M06 concerns existing portable code that calls `ioctl(SIOCGIFCONF)` directly, which AT-M02 would not fix. A portable `getifaddrs()` built over `ioctl()`, as the one in libwebsockets, works only with AT-M06. Both should answer from the canonical inventory of AT-M01, so design them together. The current workaround maps `ioctl` to `IoctlSocket` in the port.

Probes: [`mem-probe.c` and `tcp-mem.c`](https://github.com/JJDSNT/aros-websockets/tree/main/port/tests), [memory results](https://github.com/JJDSNT/aros-websockets/blob/main/AI_context/research/w1-evidence/memory-x86_64.txt).

### Send path, buffer pool and responsiveness: findings from the WebSockets port, W2 (2026-12-23)

Registered at the owner's request. Registered without authorization to implement; see [Status and order](#status-and-order-2026-12-23) for what followed. Owner principle: correct the root cause in the infrastructure, so that workarounds in consumers do not become permanent.

Measured on hosted x86_64 with AROS `d02e9b6ff6`; sources read at the same revision, paths under `workbench/network/stacks/AROSTCP/bsdsocket`. Consumer: aros-websockets `dfc8ae0`, libwebsockets `9710f89f8a`. Final library `e3e31d0`, complete results in the [W2 evidence](https://github.com/JJDSNT/aros-websockets/blob/main/AI_context/research/W2-evidence.md): with the workaround every transfer to 40, 80 and 110 slow readers arrived whole. No big-endian measurement was made.

| ID | Subject | Classification |
|---|---|---|
| AT-M07 | `send()` that takes part of the data and returns `ENOBUFS` | **Defect, reproduced without chance** (2026-12-23, `fault-send:6`): -1 with errno 55 after 146,928 bytes had arrived. [Count corrected](defects.md) |
| AT-P02 | mbuf pool: exhaustion, backpressure, sharing between connections | **Deficiency, reproduced.** Its best correction is open |
| AT-P03 | TCP buffer sizes, the pool and the MSS | **Improvement**; effect measured, mechanism not established |
| AT-P04 | Responsiveness under contention | **Investigation.** The stack's part is not shown |

#### AT-M07: `send()` under exhaustion

- **Mechanism.** `sosend()` (`kern/uipc_socket.c`) may pass a write to the protocol in several rounds. If mbufs run out in a later round it returns `ENOBUFS`, although earlier rounds are in the send buffer and will be sent. `sendit()` (`api/amiga_sendrecv.c`) turns an error into a short count only for `ERESTART`, `EINTR` and `EWOULDBLOCK`. The caller cannot know what was taken: trying again may duplicate data, giving up cuts the stream.
- **Trap for the correction.** Adding `ENOBUFS` to that list is not enough. `uioread()` advances `uio_resid` for each mbuf filled, and the chain not yet handed over is freed on error, so the count would include data that was dropped. `api/amiga_fdhooks.c` has the same conversion for writes through the descriptor hook.
- **`M_WAIT` does not wait.** `sosend()` asks with `M_WAIT`; `m_clalloc()` documents that the argument is ignored, and `m_retry()` drains once and gives up. Blocking sockets are therefore exposed too (read, not tested).
- **Not affected:** `ENOBUFS` from `ip_output()` is absorbed in `tcp_output()`, which returns 0.
- **Evidence.** 40 clients that read nothing for 3 s: 24 of 40 downloads cut, 190 `send()` calls with errno 55.
- **Workaround.** Writes of 4 KB with `SO_SNDLOWAT` 4096, so that each is taken whole or refused, and `ENOBUFS` treated as `EWOULDBLOCK` ([`lws-aros-send.c`](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/port/aros/src/lws-aros-send.c), patch 0006).
- **Acceptance.** Under forced exhaustion, at every allocation of a write: a stream socket reports exactly the bytes accepted, or an error only when none was; no byte lost or duplicated, compared by content. A nonblocking socket reports "would block" and becomes writable when memory returns; a blocking one waits, and can be interrupted. Atomic protocols keep all-or-nothing. Also `sendmsg()`, `MSG_OOB`, `MSG_EOF` and the descriptor hook. Coordinate with AT-M04, which touches the same code.

#### AT-P02: the mbuf pool

[Study of 2026-12-23](pool-study.md): cause of the stalls, where the design comes from, options. Architecture open.

- **Mechanism.** All connections and the interfaces' receive buffers share one pool, `mbconf.maxmem`: 4 MB by default, 1 MB on m68k (`kern/uipc_mbuf.c`). A TCP socket may hold 128 KB to send and as much received (16 KB on m68k). `sbreserve()` only checks a limit and reserves nothing, so a few dozen stalled connections can take everything. Nothing keeps a share for the others or for acknowledgements, and no writer waits for memory: a socket with room in its buffer still counts as writable, so an event loop spins.
- **Evidence.** With 80 slow clients over TLS and `ENOBUFS` already tolerated: 54 complete, 7 cut, 19 stalled for 60 s. With at most 16 KB for each connection: all of 1080 complete ([slow readers](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/AI_context/research/w2-evidence/slow-readers.txt)).
- **Seen once, not reproduced:** with 110 local clients not reading, one more connection waited about 47 s, in two variants of the library. Nine later runs did not show it. Hypothesis, not a finding.
- **Not a defect: memory kept.** The pool goes back to the system only when the stack stops (`uipc_mbuf.c`), up to its maximum. It does not grow without end. This probably explains the 184 to 250 KB left open in AT-P01.
- **Workaround.** After 8 descriptors in a context, new connections get a smaller send buffer. `poll()` pauses 5 ms after an `ENOBUFS`.
- **Acceptance.** With 40, 80 and 110 stalled readers, with and without TLS, over a network and the loopback, and with the workaround removed: every transfer complete, other connections still served in bounded time, no spinning, no stall after the readers resume. Same on m68k with its 1 MB. No regression in throughput or memory at rest.

#### AT-P03: buffer sizes and the MSS

- **Fact.** The loopback MTU is 16 KB when 16 MB or more are free (`net/if_loop.c`), so its MSS is 16332; over Ethernet it is about 1448. The same buffer holds one segment there and eleven here.
- **Measured** with bsdsocket alone, one loopback connection ([loop-sndbuf](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/AI_context/research/w2-evidence/loop-sndbuf.txt)): about 3 MB/s with 16 KB, 6 with 32, 12 with 64, 12.8 with 128. With 8 KB and writes of 16 KB, 155 KB/s with gaps of 55 ms. A reader slower than that sees no difference from 16 KB up.
- **Hypothesis refuted.** Delayed acknowledgements of up to 200 ms for each buffer were suspected at 16 KB. The longest gap was 20 ms.
- **Consequence met.** A 16 KB buffer on the loopback made an upstream libwebsockets test fail in 3 of 6 runs; at least four segments, none of 6.
- **Already there.** `tcp_autobuf_grow()` limits growth by a budget of the pool (`netinet/tcp_subr.c`). The base size of each socket is outside that budget. Extending it to the base size is one option to evaluate, not a decision.
- **Workaround.** The reduced buffer is never below four segments.
- **Acceptance.** Defaults that relate number of connections, pool and MSS, written down with their reasons. An explicit `SO_SNDBUF` or `SO_RCVBUF` keeps its meaning. Loopback throughput is not made worse, and external throughput is measured at 10, 50 and 100 ms of round trip.

#### AT-P04: responsiveness under contention

What was seen in W2, by where it belongs:

| Observation | Belongs to |
|---|---|
| Stalls and cut transfers with the pool used up | the stack: AT-M07, AT-P02 |
| One large download held up all other clients, up to 6.6 s on Linux too | libwebsockets upstream (LWS-6), corrected in the port |
| "Pauses" of 2 s every 35 s | test environment: the wall clock of WSL is stepped. AROS' monotonic clock is not |
| Slow readers closed with a 16 KB buffer on the loopback | regression of the port, corrected |
| With 10 guests at once, a slow reader is still closed now and then: 2 of 30 with the stack's own `send()`, 1 of 10 in two variants with the port's | **undetermined**: stack, scheduling of the hosted guest, the test's 5 s limit, or libwebsockets ([runs](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/AI_context/research/w2-evidence/ws-server-examples.txt)) |

- **Acceptance.** The last line is attributed with a measurement: the same test on Linux under equal load, and in the guest the time between data ready and task woken, apart from the time without CPU. The existing netdiag counters come first. If the stack has no part in it, this item closes without a change.

#### For all four

- **Genealogy.** Follow the [reference hierarchy](#architecture-and-reference-hierarchy). Compare `sosend()`, `m_clalloc()`, `m_retry()` and `sbreserve()` in Net/2, the 2009 import and today, to tell what was inherited from what came later; not done yet. Then see how FreeBSD, and NetBSD where useful, wait for memory and report partial writes.
- **Contracts kept.** Task-owned bases and errno, Exec signals and `WaitSelect()`, existing consumers' ABI and error values. A change in when `send()` returns `ENOBUFS` needs an audit of those consumers. Nothing may depend on word size or byte order; qualify on x86_64 and on m68k.
- **Order.** AT-M07 is the first structural front (owner, 2026-12-23): it is contained and concerns integrity. It starts only with a separate authorization, after W2 is accepted. Suggested, not decided: then AT-P02 with AT-P03, which are one design. AT-P04 when its cause is known.
- **After the correction: requalify libwebsockets** and try to remove, one by one, the write splitting, the low-water mark, the pause in `poll()`, the reduced buffers and `lws_aros_set_send_buffer()`. Reproductions: `run-limits.sh` with `slow`, `slows`, `local`, `load` and `loads`, [`loop-sndbuf.c`](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/port/tests/loop-sndbuf.c) and `ws-server-examples`. The native shared library (W3) should not freeze that function in its ABI before this is settled.

### Architecture and reference hierarchy

Use [the verified AROSTCP genealogy](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/AI_context/research/2026-12-12-arostcp-genealogy.md): 4.3BSD Net/2 → AmiTCP/IP → AROSTCP (2009 import `25a943599a`), with KAME-derived IPv6 and subsequent FreeBSD-inspired mechanisms. Net/2 is the historical IPv4/socket baseline, not 4.4BSD-Lite2; KAME is the IPv6 baseline. Compare the ancestor, AmiTCP/2009 import and current AROSTCP to locate inherited and later divergences. Inspect FreeBSD first for modern BSD socket/management contracts, NetBSD/OpenBSD where useful, and existing AROS/AmiTCP/Roadshow-compatible SDK and ABI contracts before selecting a design. Linux is an interoperability reference, not the implementation template. Record source revisions, rationale, licensing/provenance of any reused code.

| ID | Contract classification | Reference / interpretation |
|---|---|---|
| AT-M01 | BSD/native inventory correctness | KAME/BSD IPv6 interface address and ioctl semantics; accurate metadata for each address, not a demonstrated violation of an IPv6 wire-protocol RFC. |
| AT-M02 | BSD-origin public API extension (not a POSIX requirement) | BSD `getifaddrs/freeifaddrs` contract, e.g. [OpenBSD getifaddrs(3)](https://man.openbsd.org/getifaddrs.3); establish the target BSD semantics and AROS-compatible header, vectors/wrappers and allocation ownership explicitly. |
| AT-M03 | RFC/POSIX public interface-name/index contract; BSD-specific implementation mechanism | [RFC 3493 §4](https://www.rfc-editor.org/rfc/rfc3493.html#section-4) specifies public mappings, not `SIOCGIFNAME` or `NET_RT_IFLIST` as required mechanisms. Audit existing public `if_indextoname/if_nametoindex` and native equivalents first; add an ioctl only if justified by actual compatibility needs. RFC 3493 is informational; do not claim wire-protocol nonconformance. |
| AT-M04 | BSD/POSIX API behavior | Compare `sendmsg/recvmsg` with the advertised AROS ABI, BSD implementations and POSIX function contracts; verify vector mutation and caller expectations before classifying the exact defect. Preserve receive-side metadata updates, byte counts, error and partial-I/O semantics. Do not silently break callers relying on an existing native contract. |
| AT-M05 | BSD-specific management API extension | `sysctl` routing MIB/interface dump is a BSD management API, not a POSIX or mandatory RFC mechanism. Owner decision: support it alongside native ioctl because both fit AROSTCP's BSD lineage; new consumer demand is not a precondition. Audit existing AROS APIs, BSD reference ABI and cost; scope is the interface dump, not automatic implementation of every routing MIB. |

Preserve the AROS-specific design: task-owned `bsdsocket.library` bases and errno, Exec signals and `WaitSelect`, native resource lifetime and descriptor semantics, SANA-II driver abstraction. Provide additive BSD/POSIX-compatible surfaces where useful, not a Unix emulation layer or rewrite. Where compatibility conflicts with a documented native contract, record alternatives and seek design approval. Separate RFC protocol obligations, public API semantics, optional management features and intentional architectural differences.

**Architectural direction:** establish one canonical interface/address inventory in AROSTCP, with correct per-address masks, flags, scope and identity. Implement public getifaddrs/freeifaddrs, index/name lookup and the planned routing sysctl view as consumers/adapters of that shared inventory, not as independent enumeration engines. Keep the native stack's ownership and lifetime contracts; audit existing infrastructure first and reuse it rather than introducing an unnecessary replacement. Confirm the design before implementation.

### AT-M04 historical diagnosis and design

Research recorded 2026-12-17. The source comparison below is verified by static inspection; the Matter consumer workaround was previously exercised on its pinned hosted pair, not a new direct regression test on current upstream.

| Revision | Paths and evidence | Result |
|---|---|---|
| 4.3BSD Net/2, `31de0db` (1991 tree) | [`usr/src/sys/kern/uipc_syscalls.c`, sendmsg L440–L470, recvmsg L701–L745](https://github.com/dspinellis/unix-history-repo/blob/31de0db/usr/src/sys/kern/uipc_syscalls.c#L440-L475) ([receive path](https://github.com/dspinellis/unix-history-repo/blob/31de0db/usr/src/sys/kern/uipc_syscalls.c#L701-L745)); blob `3e92785bb3d7baa33d6fea33efdb11277f09a0ce` | Public system-call entry copies user iovecs into kernel-owned storage and uses the copy for the mutable UIO cursor. The caller's iovec descriptors are not advanced. |
| AROSTCP import, `25a943599a` (2009-01-02) | [`api/amiga_sendrecv.c` L195/L366](https://github.com/aros-development-team/AROS/blob/25a943599a/workbench/network/stacks/AROSTCP/bsdsocket/api/amiga_sendrecv.c#L185-L208), [`kern/uipc_socket.c` L395–396/L624–625](https://github.com/aros-development-team/AROS/blob/25a943599a/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L385-L405) ([receive path](https://github.com/aros-development-team/AROS/blob/25a943599a/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L614-L635)); socket blob `e206610e1bad7ce57e9fc5da4779f981fd2f4e36` | The AmiTCP-derived file passes the caller vector directly to mutable UIO, and the socket helpers advance its base and decrease its length. Present at import, not introduced by recent modernization. |
| Upstream master at inspection, `ac8f8469ba0c2a46f152dbffe4469bc22430d8a3` | [`api/amiga_sendrecv.c`: sendit L195](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/api/amiga_sendrecv.c#L185-L210), [recvit L364](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/api/amiga_sendrecv.c#L350-L380); [`kern/uipc_socket.c`: uioread L407–429](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L407-L435), [uiowrite L652–674](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L652-L680); blobs `16acc80a80c96e56d7d7fd23f7b4562e17087e2f` / `32cd1f6f20308d11231eeb073ae45e2646480b29` | Same aliasing and in-place mutation remain visible in source. |
| Modern BSD reference | [FreeBSD `uipc_syscalls.c`, `copyiniov` path](https://cgit.freebsd.org/src/tree/sys/kern/uipc_syscalls.c?id=11be09b05638547790aa4e97b80c0530427f5885) | A private working vector at the syscall boundary remains the BSD model. |
| Matter Express, `30995bee9366188aaf1924b823e45f4f89904bc8` | [`SocketContext.cpp`](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/ports/connectedhomeip/aros/SocketContext.cpp), [ME1 socket probes](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-me1.md#socket-and-event-loop-build-probes) | Consumer makes a private vector copy to maintain its expected semantics. |

**Interpretation:** mutable UIO is not itself a defect: it is a progress cursor used by the native data mover. The divergence is that the public AROSTCP entry points alias the application's descriptors rather than a separate working vector. The traditional Amiga shared address space makes direct access possible without Unix-style user/kernel copying. Eliminating descriptor copying/allocation may have been a reasonable historical optimization for memory-constrained machines, but no contemporaneous evidence of the original author's intent or a documented promise of caller-vector mutation has been established. Do not claim this is deliberate, or attribute it to a specific AmiTCP release without further evidence. Restoring Net/2-style public semantics is consistent with the stack's lineage, not a requirement to introduce Unix memory protection, a separate kernel address space or a new descriptor architecture.

**Design alternatives for review:** (A) retain existing UIO and make a bounded private copy of iovec *descriptors* at the public boundary (not a second payload copy; consider a small fast path and bounded checked fallback for larger vectors); (B) keep an independent cursor/index/offset in the UIO path without modifying the caller's descriptor array, only if an audit shows all callers and partial-I/O semantics remain compatible and the complexity/cost is justified. First inspect the native AmiTCP/AROS/Roadshow compatibility documentation, SDK signatures, existing callers including any that depend on in-place progress, and adjacent vectored entry points. If a documented legacy contract requires mutation, present additive compatibility alternatives before changing the native API. No chosen buffer threshold, allocation strategy, ABI or internal refactor is frozen here. Avoid introducing Unix copyin/copyout machinery merely to imitate the reference implementation.

**Acceptance gates:** direct regression probes before change; caller iovec bases and lengths unchanged for the selected compatible public contract on success, zero-length vectors, multi-vector and partial transfers, error/interruption and nonblocking paths; validate vector count, total length and allocation arithmetic, failure cleanup and no unbounded stack allocation; correct payload order and returned byte counts; receive payload buffers and legitimate output metadata (address length, ancillary data/length and flags including truncation) still updated. Include TCP and UDP, IPv4 and IPv6, existing native consumers, and compare the Matter adapter before/after without removing it prematurely. Measure descriptor-copy/cursor cost, allocation frequency, stack/memory usage and throughput against pinned baseline, including small messages on hosted x86_64 and m68k when qualified. This is not a wire-protocol RFC defect and carries no requirement for a second full payload copy or permanent monitoring. No code changes or tests performed by this research entry.

### Execution priority and gates

1. **Audit and reproduce (first checkpoint):** pin upstream and SDK/image pair, recover existing PRs and compatibility work, and independently reproduce AT-M01–AT-M05 against the current contracts. Record reference BSD/KAME paths, exact revisions, expected/observed behavior, classification and proposed scope. Do not redo merged work.
2. **High priority — interface inventory:** AT-M01 first, then AT-M02 and AT-M03 in a coordinated sequence. Reuse the canonical inventory and existing public/native helpers. Design review before freezing new header, vector, ABI or allocator conventions.
3. **High priority, independent — AT-M04:** may proceed in parallel or before the interface sequence once reproduced. Prefer the existing native ABI plus a minimal compatible correction; avoid unbounded stack use, unnecessary copying or allocation in data paths, and measure any overhead rather than assume it is zero.
4. **Planned follow-up — AT-M05:** owner confirmed the BSD-compatible routing sysctl interface dump as a non-conditional objective, alongside the existing ioctl mechanism. Implement any confirmed missing functionality after the canonical inventory is established; reuse the inventory rather than duplicate it. AT-M02 need not wait for this work; choose its backend during design review. Do not require proof of a new consumer to retain AT-M05. Audit and reconcile an already implemented compatible interface rather than reimplement it. Broader routing MIB operations are outside this item's scope unless separately approved.
5. **Qualification and handoff:** use current qualified SDK pairs, CUnit and independent BSD-compatible consumer tests; cover IPv4/IPv6, aliases, link-local zones, flags, dynamic removal, partial I/O, errors, allocation failure, old consumers and ABI/word-size/alignment/endianness. Initially hosted x86_64 (little-endian), then m68k (big-endian) where a qualified target exists. Keep wire byte order distinct from native ABI order, follow the shared endianness policy, and never infer runtime qualification from cross-compilation. Measure throughput/CPU/memory and hot-path overhead against pinned baseline, especially for m68k. Inventory queries should be on demand rather than per packet; do not add permanent polling. Validate Matter's adapter tests against the resulting API before deciding whether to remove local workarounds; do not change the consumer automatically. Record qualification blockers explicitly.

The above is the priority order for this roadmap, not a claim that all five deficiencies remain present upstream or a commitment to implementing a particular ABI. Report status, design, evidence and coherent upstream PR boundaries to the owner; upstream publication requires separate authorization.

Not a stack defect by itself: Matter's select/pipe wakeup and POSIX descriptor assumptions are handled by task-owned bsdsocket contexts and Exec signals through WaitSelect; preserve that architecture. WSL/LAN multicast delivery workaround is a bench issue, not evidence of a missing AROSTCP capability.


## SANA-II interface observability (2026-12-17)

Owner requested a dedicated roadmap for AROSTCP's use of existing SANA-II
statistics and diagnostics. See [AT-S00–AT-S06](sana2-observability.md):
stack-owned counters, per-type and global driver statistics, optional error
events, coherent presentation and qualification. The primary gap is in the
stack, not the SANA-II specification. Driver-specific limitations remain
separate evidence/follow-ups. No B3 or AT-M dependency is assumed. Retain this roadmap as an independent
follow-up; the owner has prioritized AT-M above discretionary observability
work within AROSTCP. Do not defer an independently demonstrated critical
stability/security fix merely because of this ordering. No SANA-II
implementation or upstream PRs are authorized by this planning entry.

Existing diagnostic infrastructure is an architectural reference: see
[netdiag / AROSTCP.diag and observation contracts](sana2-observability.md#existing-arostcp-diagnostics-netdiag--arostcpdiag).
Preserve its direct-read stall diagnosis, reuse existing counters for internal
regressions, and distinguish it from the AT-M05 structured BSD interface dump
and driver-owned SANA-II statistics. No dependency between these mechanisms,
no mandatory netdiag expansion or duplicate counter database. AT-M remains
prioritized over discretionary AT-S work.
