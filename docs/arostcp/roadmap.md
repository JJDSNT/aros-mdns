# AROSTCP evolution roadmap

Scope: general AROSTCP evolution, including fixes, performance, protocol compliance and interoperability, regardless of relation to discovery.

Status: awaiting incremental recovery of existing roadmaps, patches, upstream PRs and qualification evidence. This placeholder does not replace historical milestones. Cross-reference [mDNS/DNS-SD](../mdns/roadmap.md) where relevant. AROS upstream remains the canonical integrated stack.

## Matter-derived socket and interface compatibility gaps (2026-12-17)

**Owner decision (2026-12-17): prioritize this roadmap within the AROSTCP workstream**, ahead of discretionary SANA-II observability work, using the native AROS architecture and the stack's BSD lineage as the design baseline. This supersedes the earlier planning-only priority statement. Keep the Matter Express and mDNS workstreams independent; do not interrupt active deliveries, reopen accepted milestones, or make Matter Express conditional on completing this roadmap. Reconcile historical work and current upstream before implementation. This priority decision is not authorization to submit upstream PRs or introduce an incompatible ABI.

Provenance: aros-matter branch `matter-express`, commit `30995bee9366188aaf1924b823e45f4f89904bc8`; [bring-up notes](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-bringup.md), [ME1 socket probes and IPv6 interface enumeration](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-me1.md). The port's task-owned socket context and native ioctl snapshot are already exercised on hosted AROS; these are consumer adaptations, not qualification of the proposed generic API. Pin and inspect current upstream AROSTCP and SDK before changes, and reproduce each deficiency independently.

| ID | Recovered gap and proposed scope | Acceptance / dependency |
|---|---|---|
| AT-M01 | Accurate per-address interface inventory: IPv6 mask ioctl reported to select the first address rather than the requested alias; private enumeration omits IPv6 masks. Audit existing IPv4/IPv6 ioctl contracts, flags, scopes, prefix lengths and variable-length addresses. | Distinct aliases on one interface with different prefix lengths return the correct mask; preserve link-local zones, flags and interface identity; test additions/removals, empty results and large alias sets. |
| AT-M02 | Public BSD-compatible `getifaddrs()` / `freeifaddrs()` API with an agreed SDK header, ABI and allocator ownership. Existing private `getifaddrs(struct ifaddrs **, struct SocketBase *)` is not the public API and cannot simply be exported unchanged. | Complete IPv4/IPv6 snapshots, accurate masks for aliases, interface flags, names and applicable address fields; correct allocation/free and partial-failure cleanup; task-local socket-base semantics and compatibility with existing consumers. Depends on AT-M01 or equivalent canonical inventory. |
| AT-M03 | Interface index-to-name lookup: `SIOCGIFNAME` reportedly unavailable in the hosted stack; the Matter port uses its snapshot. Audit existing native and public equivalents, then supply the missing contract if confirmed. | Correct round trip between index and name, including invalid and removed indices, bounded output and existing name-to-index behavior; no redundant inventory implementation. Coordinate with AT-M01/M02. |
| AT-M04 | Scatter/gather caller-vector preservation: the Matter wrapper copies `iovec` arrays because `sendmsg()` / `recvmsg()` reportedly advance them in-place. Verify the current advertised native/POSIX compatibility contract before selecting the smallest compatible fix; audit adjacent vectored APIs without expanding scope automatically. | Caller vector bases/lengths preserved where required, correct byte counts and receive metadata, multiple/zero-length vectors, partial transfers, nonblocking errors, IPv4/IPv6 and existing regressions. |
| AT-M05 | BSD routing sysctl interface dump (`NET_RT_IFLIST` or the documented compatible AROS contract): recorded as absent; implement as a planned compatibility feature, independently of the public getifaddrs API's choice of backend. Preserve native ioctl access. | Reconcile existing upstream functionality and define the BSD-compatible public MIB/message layout; test size negotiation, variable-length routing records, interface identity, aliases, address flags/scopes, snapshot changes, malformed requests and memory/error handling. Coordinate with AT-M01/M02; do not duplicate enumeration. |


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
