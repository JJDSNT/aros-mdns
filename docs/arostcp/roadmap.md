# AROSTCP evolution roadmap

Scope: general AROSTCP evolution, including fixes, performance, protocol compliance and interoperability, regardless of relation to discovery.

Status: awaiting incremental recovery of existing roadmaps, patches, upstream PRs and qualification evidence. This placeholder does not replace historical milestones. Cross-reference [mDNS/DNS-SD](../mdns/roadmap.md) where relevant. AROS upstream remains the canonical integrated stack.

## Matter-derived socket and interface compatibility gaps (2026-12-17)

Owner interest: cover the generic AROSTCP gaps discovered during the Matter Express port. This is an incremental recovery/planning item; it does not authorize production changes, upstream PRs, a new execution priority, or a blocker for Matter Express. Reconcile with historical AROSTCP work before implementation.

Provenance: aros-matter branch `matter-express`, commit `30995bee9366188aaf1924b823e45f4f89904bc8`; [bring-up notes](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-bringup.md), [ME1 socket probes and IPv6 interface enumeration](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-me1.md). The port's task-owned socket context and native ioctl snapshot are already exercised on hosted AROS; these are consumer adaptations, not qualification of the proposed generic API. Pin and inspect current upstream AROSTCP and SDK before changes, and reproduce each deficiency independently.

| ID | Recovered gap and proposed scope | Acceptance / dependency |
|---|---|---|
| AT-M01 | Accurate per-address interface inventory: IPv6 mask ioctl reported to select the first address rather than the requested alias; private enumeration omits IPv6 masks. Audit existing IPv4/IPv6 ioctl contracts, flags, scopes, prefix lengths and variable-length addresses. | Distinct aliases on one interface with different prefix lengths return the correct mask; preserve link-local zones, flags and interface identity; test additions/removals, empty results and large alias sets. |
| AT-M02 | Public BSD-compatible `getifaddrs()` / `freeifaddrs()` API with an agreed SDK header, ABI and allocator ownership. Existing private `getifaddrs(struct ifaddrs **, struct SocketBase *)` is not the public API and cannot simply be exported unchanged. | Complete IPv4/IPv6 snapshots, accurate masks for aliases, interface flags, names and applicable address fields; correct allocation/free and partial-failure cleanup; task-local socket-base semantics and compatibility with existing consumers. Depends on AT-M01 or equivalent canonical inventory. |
| AT-M03 | Interface index-to-name lookup: `SIOCGIFNAME` reportedly unavailable in the hosted stack; the Matter port uses its snapshot. Audit existing native and public equivalents, then supply the missing contract if confirmed. | Correct round trip between index and name, including invalid and removed indices, bounded output and existing name-to-index behavior; no redundant inventory implementation. Coordinate with AT-M01/M02. |
| AT-M04 | Scatter/gather caller-vector preservation: the Matter wrapper copies `iovec` arrays because `sendmsg()` / `recvmsg()` reportedly advance them in-place. Verify the current advertised native/POSIX compatibility contract before selecting the smallest compatible fix; audit adjacent vectored APIs without expanding scope automatically. | Caller vector bases/lengths preserved where required, correct byte counts and receive metadata, multiple/zero-length vectors, partial transfers, nonblocking errors, IPv4/IPv6 and existing regressions. |
| AT-M05 | Routing sysctl interface dump: recorded as absent; evaluate BSD routing sysctl compatibility as a distinct feature rather than a prerequisite for getifaddrs. Prefer existing native inventory when sufficient. | Identify intended public MIB/message layout and actual consumers, test size negotiation, variable-length records, aliases, address flags/scopes, and snapshot changes; decide whether a new routing sysctl is justified or an existing equivalent satisfies the requirement. Coordinate with AT-M01/M02; do not duplicate enumeration. |


**Proposed architectural preference:** establish one canonical interface/address inventory in AROSTCP, with correct per-address masks, flags, scope and identity. Implement public getifaddrs/freeifaddrs, index/name lookup and any justified routing sysctl view as consumers/adapters of that shared inventory, not as independent enumeration engines. Keep the native stack's ownership and lifetime contracts; audit existing infrastructure first and reuse it rather than introducing an unnecessary replacement. Confirm the design before implementation.

Execution: audit/reproduce first; proposed order AT-M01 → AT-M02, AT-M03 coordinated with them; AT-M04 independent; AT-M05 needs a separate scope decision. Keep public ABI additive, maintain native socket task ownership, handle lengths/byte order explicitly, and follow the shared endianness policy. Initially qualify on hosted x86_64 with CUnit and an independent SDK-compatible consumer; record other architecture qualification or blockers separately. Validate Matter's relevant adapter tests against the resulting API before considering removal of local workarounds. No inference of runtime qualification from cross-compilation.

Not a stack defect by itself: Matter's select/pipe wakeup and POSIX descriptor assumptions are handled by task-owned bsdsocket contexts and Exec signals through WaitSelect; preserve that architecture. WSL/LAN multicast delivery workaround is a bench issue, not evidence of a missing AROSTCP capability.


## SANA-II interface observability (2026-12-17)

Owner requested a dedicated roadmap for AROSTCP's use of existing SANA-II
statistics and diagnostics. See [AT-S00–AT-S06](sana2-observability.md):
stack-owned counters, per-type and global driver statistics, optional error
events, coherent presentation and qualification. The primary gap is in the
stack, not the SANA-II specification. Driver-specific limitations remain
separate evidence/follow-ups. No B3 or AT-M dependency is assumed; preserve
existing priorities and do not authorize implementation or upstream PRs by
this planning entry.
