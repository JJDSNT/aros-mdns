# AROSTCP — SANA-II interface observability roadmap

Recorded 2026-12-17 at the owner's request. Dedicated workstream for using
the monitoring facilities already provided by SANA-II in AROSTCP. The
initial scope is the stack, not redesigning SANA-II or implementing missing
commands across every driver. Driver-specific defects discovered by
qualification are independent follow-ups; no generic driver rewrite.

Status: proposed backlog, static findings verified against upstream
`ac8f8469ba0c2a46f152dbffe4469bc22430d8a3`; no implementation authorized by this record,
no new execution priority, no gate for Matter Express, no conformance claim.
Keep this independent of B3 recovery work (#2717/#2731) and the AT-M
interface/socket compatibility workstream.

## Evidence and protocol boundary

- [PR #2717](https://github.com/aros-development-team/AROS/pull/2717):
  "Known limitations" explicitly records missing input/interface counters
  and unused `S2_GETTYPESTATS`, despite `S2_TRACKTYPE`. Its proposed
  `if_iqdrops` accounting and receive-refill watchdog are separate recovery
  work; #2731 concerns reassembly and drain. Reconcile merge state before use.
- [if_sana.c](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/net/if_sana.c):
  `S2_TRACKTYPE` at lines 460–468; `S2_ONEVENT` link/online/offline masks
  at 509–511, 1238–1239, 1459–1460, 1512–1514; `S2_READORPHAN` at 1105;
  existing byte accounting (1218, 1570), TX packet and error accounting
  (1598, 1737, 1749). No use of `S2_GETTYPESTATS`,
  `S2_GETGLOBALSTATS` or `S2_GETSPECIALSTATS` in this pinned file.
  This is a static observation, not proof of all drivers' behavior.
- [SANA-II header](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/compiler/include/devices/sana2.h):
  existing native commands, structs and event flags. Use supported header
  contract; do not invent new SANA-II commands or require later revisions.
- [tap.device dispatch](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/arch/all-unix/devs/networks/tap/command.c#L530-L553):
  dispatches TRACKTYPE, UNTRACKTYPE, GETTYPESTATS, GETGLOBALSTATS and ONEVENT
  to handlers. Dispatch presence is not proof that each counter is correct;
  qualify directly before using it as oracle.
- [PR #2258](https://github.com/aros-development-team/AROS/pull/2258):
  hosted tap link events, accepted 2026-11-14; preserve actual link semantics.
  [PR #2067](https://github.com/aros-development-team/AROS/pull/2067):
  accepted event-request lifetime fix; preserve cleanup/abort/WaitIO behavior.
- [SANA-II specification](https://megaburken.net/~patrik/NDK3.2R4/SANA%2BRoadshowTCP-IP/doc/SANA-II.pdf)
  sections on statistics and events, and [autodocs](https://wiki.amigaos.net/wiki/Revision_2_%2B_3).
  Pin revision and applicable extensions at audit. The existing AROS
  CONNECT/DISCONNECT extensions must remain compatible with earlier drivers.
  `S2EVENT_RX` and `S2EVENT_TX` are **receive/transmit error** events, not
  notifications of successful packet arrivals or sends. `S2EVENT_BUFF`
  concerns buffer management callbacks; it does not report every internal
  stack mbuf allocation failure. Event bits may overlap for one error;
  a completion mask is not an authoritative packet-loss count.

## Proposed delivery gates

| ID | Scope | Acceptance |
|---|---|---|
| AT-S00 | Inventory and reproduce. Pin upstream and SDK, reconcile pending PRs, review all existing interface counters and netstat data paths. Inspect track/untrack ownership, revision/capability handling and current driver statistics. | Static map of counter producers and consumers; direct driver probe vs stack-visible readings with controlled traffic/no-read loss. Record supported, absent, erroneous and unverified capabilities separately; baseline hosted x86_64 tests. |
| AT-S01 | Correct stack-owned interface counters in if_sana.c/related code: input/output packets, bytes, errors, drops, multicast or other existing counters as applicable. Preserve existing TX/byte accounting; define attempted, completed and delivered semantics from the native BSD contract. | Controlled IPv4, IPv6, ARP and failed I/O, verify exact accounting at the selected observation point; no double count at completion, protocol delivery, retry or recycle. Preserve B3 drop accounting if merged. |
| AT-S02 | Consume per-packet-type SANA-II statistics via GETTYPESTATS. Reuse existing TRACKTYPE registration; verify opener ownership, duplicate registration, UNTRACKTYPE, reset and removal. | Direct vs stack snapshot parity per supported link type (IPv4/IPv6/ARP); packet/byte counters and PacketsDropped with no matching pending read; unsupported command and failed track request are explicitly unavailable, never fabricated zero. |
| AT-S03 | Consume global device statistics via GETGLOBALSTATS; evaluate GETSPECIALSTATS as a bounded, optional driver-specific diagnostic view after baseline. | PacketsReceived/Sent, BadData, Overruns, UnknownTypesReceived, Reconfigurations and LastStart with verified driver semantics; bounded special-record count/length, unknown types handled safely; reset, wrap, offline and unsupported/error cases. No claim of specific hardware counters without evidence. |
| AT-S04 | Extend asynchronous ONEVENT diagnostics where supported: ERROR, RX, TX, BUFF, HARDWARE, SOFTWARE. Preserve existing online/offline/connect/disconnect behavior and separate error subscriptions from link lifecycle. | Controlled event combinations, repeated rearm, no immediate-state busy loop, BAD_EVENT/unsupported fallback, cancellation/close/reload with pending replies and no leak/use-after-free. No assumption of one event per dropped frame or of mandatory support for every distinct event. |
| AT-S05 | Expose coherent stack/device snapshots through existing native interface statistics and netstat, evaluating a separate additive diagnostics view only if required. | Existing netstat/interface ABI remains compatible; identify source, availability and reset/width semantics; clearly separate per-interface, per-type and event diagnostics; independent SDK consumer and exact controlled traffic parity. |
| AT-S06 | Integrated observability qualification; driver-side compatibility matrix and independent follow-up defects. | Direct SANA-II probe and stack tests, normal and stress/recovery cases, legacy/partial driver stubs, real available drivers. Correct accounting during interface reload/close and pressure; no new races, bounded cost; upstream-compatible focused patches with evidence. |

Preferred sequence AT-S00 → AT-S01 → AT-S02/03 → AT-S04 → AT-S05 → AT-S06,
subject to review of dependencies. AT-S04 may proceed independently after
the request-lifetime contract is proven. Ordinary BSD counters (S01) should
work even without usable monitoring commands in a driver. Driver audits at
S00/S06 establish the evidence; fixes outside AROSTCP are separate owner
decisions. Do not couple this workstream to B3 merge order unless an actual
code conflict or counter dependency is demonstrated.

## Counter ownership and sampling rules

| Observation domain | Examples | Rule |
|---|---|---|
| Stack acceptance and completion | if_ipackets/if_opackets, if_ibytes/if_obytes, stack processing errors | Update at precise stack transition, once, using existing counter contracts. |
| Stack drops | interface input-queue overflow, mbuf/refill recycle drop | Stack-owned counters (including if_iqdrops where semantically appropriate), do not assume all drops were seen by device. |
| Driver global statistics | overrun, bad data, unknown type, total packets | Read from driver; do not blindly add to stack counters or sum across opens. Attribute to driver and documented lifetime. |
| Driver type statistics | sent/received packets and bytes, PacketsDropped | Snapshot for successfully tracked link types. No assumption that an unknown type and per-type drop are disjoint or that driver totals equal delivered packets. |
| Event diagnostics | S2EVENT_* error and link bits | Count diagnostic notifications/bit occurrences separately, never infer exact losses; overlapping bits are not independent errors. |

Keep raw counters or explicitly labelled deltas according to documented
semantics. Define sample interval and cost before selecting a polling policy;
prefer bounded on-demand/statistics cache with in-flight limits; avoid a
per-packet I/O query or blocking under splnet/locks or on the reply path.
Use separate request ownership/ports or proven existing asynchronous
mechanisms, bounded timeout/error behavior, abort/drain before freeing
resources, no monitor task/request leak. Audit races with reload, interface
detach, driver close and concurrent netstat. Handle native fixed-width counter
wrap, reset/last-start or tracking-generation changes, stale snapshots and
driver errors; don't synthesize bogus totals through wrap or reset. Avoid ABI
breakage in existing if_data, public headers and netstat. Assess additive
interfaces only after actual consumer need.

## Qualification matrix

- Synthetic driver or fixture: exact counts, unsupported command/event,
  delayed completion, abort, counter wrap/reset, bad special-stat length,
  multiple event bits, track/untrack lifetimes.
- Linux hosted x86_64 tap.device: direct driver probes vs AROSTCP snapshots on
  known IPv4/IPv6/ARP traffic, transmit/receive errors, deliberately absent
  matching reads, queue overflow and pressure/recovery; netstat before/after,
  link down/up and multi-interface reload/removal. If tap cannot generate a
  particular statistic, mark it unavailable in this lane; use a controlled
  fixture rather than fabricating driver values.
- Compare normal and monitoring-enabled path for throughput, CPU, memory,
  requests, bounded latency and no reply starvation; repeat under constrained
  pools, confirm B3 behavior where fixed, and run full applicable CUnit suites.
- Physical or emulated driver (including m68k when available) and
  no-monitoring/partial-monitoring control; publish actual architecture
  evidence and explicit blockers. Use shared endian independence policy:
  preserve native structure ABI, explicit wire EtherType/byte order handling,
  alignment and width checks. Do not infer BE from LE tests or cross-builds.
- Review SMP safety of counter updates/snapshot consistency and driver
  requests; no current SMP claim and no dependency on hostedSMP project.
  Use the appropriate stack synchronization, not global Forbid assumptions.

Each accepted stage must record pinned baseline, exact test recipe, expected
results and negative control, actual logs, resource overhead, residual
limitations, upstream PR scope and current merge state. The canonical
integrated implementation remains AROS upstream.
