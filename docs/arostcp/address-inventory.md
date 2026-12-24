# The address inventory: contracts for AT-M02 and AT-M05

Written with AT-M01, 2026-12-23, from the sources at upstream `aae1127b75` with the three AT-M01
commits; brought up to date the same day with AT-M05 and AT-M02 (fork, not submitted).

## One inventory

`ifnet` (every interface) and each interface's `ifp->if_addrlist` are the inventory. Nothing is
kept beside it. `in_ifaddr` and `in6_ifaddr` are the families' own lists of the same structures, for
their lookups; no enumeration uses them any more.

| Reader | Gives | Reads at |
|---|---|---|
| `getifaddrs()` in the stack (`api/getifaddrs.c`) | everything, one allocation | API lock and `splimp` |
| `SIOCGIFCONF` | every address, no flags or netmask | API lock and `splimp` (`splimp` since AT-M01) |
| `SIOCGLIFADDR` | the IPv6 addresses, in the same order | API lock and `splimp` (`splimp` since AT-M01) |
| `if_nameindex()`, `if_indextoname()`, `if_nametoindex()` | from the `AF_LINK` entries of `getifaddrs()` | as `getifaddrs()` (`if_nametoindex()` since AT-M14) |
| `SIOCGIFNAME` (AT-M03) | one name by index | API lock |
| `ObtainInterfaceList()` | names only | `splnet`, the same lock |

**For AT-M02 and AT-M05: both format the result of the internal `getifaddrs()`. Neither walks the
lists itself.** Then they cannot disagree with each other but by the moment they were asked.

## Contents of an entry

- Order: interfaces as attached; in each, the `AF_LINK` entry first (`if_attach()`), then IPv4 and
  IPv6 as they were added. An interface without addresses still has its `AF_LINK` entry.
- `ifa_name`: name and unit, at most `IFNAMSIZ` with the zero; one copy for all of its entries.
- `ifa_flags`: `if_flags` as an unsigned 16-bit value, without sign extension.
- `ifa_addr`: never NULL; `sa_len` is the stack's own. `AF_LINK` carries index, type and hardware
  address. `SIOCGIFCONF` rounds `sa_len` up to a `long` (54 becomes 56); this list does not.
- `ifa_netmask`: the whole length and family of the address, although the stack's own IPv4 mask may
  stop before its zero bytes and have no family. NULL for `AF_LINK`.
- `ifa_dstaddr`/`ifa_broadaddr`, one field: the other end if `IFF_POINTOPOINT`, the broadcast address
  if `IFF_BROADCAST` (IPv4 only), else NULL. `ifa_flags` says which.
- `ifa_data`: a copy of the interface's `if_data` with the `AF_LINK` entry, else NULL (since AT-M05).
- Bytes are in network order inside addresses, native elsewhere, as in every `sockaddr`.
- **Not in it:** the state of an IPv6 address (tentative, duplicated, deprecated) and its lifetimes;
  `SIOCGIFAFLAG_IN6` has the state. An address being probed is listed, as on BSD.
- **Zone:** a link-local address, or other end, has its interface's index in `sin6_scope_id` (since AT-M05).
  The inventory itself and the ioctls have 0 there, as before.

## Locks

1. Addresses are added, changed and freed at `spl`: by programs (`in_control()`, `in6_control()`)
   and by the stack's own task: router advertisements (`sana_poll()` holds `splnet` while the
   protocols run) and expiry (`in6_tmpaddrtimer()`, under `timer_poll()`'s `splsoftclock`). That task
   takes neither the fence nor the API lock, so **only `spl` keeps it out**.
2. Interfaces are added and removed with the stack fenced (`syscall_fence_obtain()`): `if_attach()`
   takes no `spl`. So a reader **also has to be inside an API call**, which holds the fence shared.
3. So: `ObtainSyscallSemaphore()`, then `splimp()`, both for the whole walk; released in the opposite
   order. Never take the first while holding the second. `bsd_malloc()` is allowed at `splimp`.
4. Sizing and copying are in the same `spl` section. Two sections would need a retry.
5. No hook of a program is called and nothing waits (`tsleep()`) inside it.

A caller that already holds the API lock alone may call `getifaddrs()`: it nests. One at `spl` may not.

**Does `spl` exclude another CPU? Yes.** `spl_n()` (`kern/kern_synch.c`) keeps one exec
`SignalSemaphore`, `spl_semaphore`, from the first raise above zero until the level is zero again.
It is not `Forbid()`, which on SMP stops only the local CPU. The levels do not matter for
exclusion: `splsoftclock`, `splnet` and `splimp` are the same mutex, and it nests in its owner.
(The `Forbid()` variant in `sys/synch.h` is under `#else` of `#if 1`: not built, and it must not
come back on SMP.)

**Is the order right? Yes**, by the documented one (stack `Readme.md` 3.2): `syscall_semaphore`,
`api_semaphore`, `spl`, then `malloc_semaphore`, a leaf. The readers take them so and take nothing else.

**Shown by experiment**, not only read ([results](evidence/2026-12-23-at-m01/race.txt)): with
a reader held on an address about to expire, the address is freed under it each time without `spl` in the
reader (the negative control, on one CPU and on SMP) and on upstream's stack (run on one CPU). The
program then dies of a bus error inside the stack, except in upstream's `SIOCGLIFADDR`, which went on
with the freed entry. With `spl` it stays until the reader is done, on both, and expires afterwards. A deletion by another
program is kept out by the API lock already, on every stack.

### The other readers of `if_addrlist`

Audit of every use at `aae1127b75`; **by reading, none of these was reproduced**.

| Reader | Protection | Verdict |
|---|---|---|
| `bpf_ioctl(SIOCGIFADDR)` (`api/rs_bpf.c`) | none: neither API lock nor `spl` | **defect**, AT-M15 |
| `QueryInterfaceTagList()`, address tags (`api/amiga_netstat.c`) | none, `ifunit()` included | **defect**, AT-M15 |
| `if_nametoindex()`, `MiamiIsOnline()`, `MiamiOnOffline()`, `MiamiPFAddHook()`: `ifunit()` or the `ifnet` list | API lock, since AT-M14 | was a **defect**, reproduced and corrected on the fork |
| `bpf_setif()`, `pkt_bpf_write()`, the panel (`kern/amiga_gui.c`), `run_dhcp()`: the `ifnet` list or a kept interface | none found | **suspect**, added to AT-M15 |
| `SIOCGIFHWADDR` (`net/if.c`) | API lock, no `spl` | sound: stops at the first entry, the `AF_LINK` one, freed only with the interface |
| `ifa_ifwith*()`, `ifaof_ifpforaddr()`, `route.c`, `rtsock.c` | the caller's `spl`: `splnet` of the socket layer, `route_usrreq()`, `rtrequest()`, or the stack's task | sound by the callers read |
| `findid()`, `if_down()`, `if_detach()`, ARP requests | `splimp` | sound |
| `nd6*.c`, `in6.c`, `in_family_udp.c` | stack's task at `spl`, or `in6_control()` | sound |

Neither defect is in the way of AT-M02 or AT-M05, which use `getifaddrs()`. A pointer returned by
`ifa_ifwith*()` is only good while the caller keeps `spl`.

### An interface found by name

Contract since AT-M14. **A function without a lock of its own is not without protection: the
protection is its caller's, and is stated.**

- **Who owns what.** `ifnet` and every `struct ifnet` belong to whoever holds the fence exclusively:
  only then are they added, removed or freed. Everyone else borrows them.
- **`ifunit()` takes no lock and asks for one:** its caller is inside an API call (fence shared), or is
  the stack's side with the fence, and stays so while it uses the pointer. `spl` alone is not enough.
- **Nothing is kept beyond that but the index.** Not the pointer: the memory is used again.
- **A hook of a program is never called, and the hooks' lock never taken, with the lookup's lock
  held.** `MiamiPFAddHook()` copies the index and leaves first. If the interface goes in between, the
  hook is there and never called.
- **The caller's name is only read.** Other tasks may be using the string.
- **Exceptions known:** the readers under AT-M15. `aifunit()` still writes into its name, which is the
  request's own structure.

### The index as an identity: what 16 bits guarantee

Question of the owner, 2026-12-23, on AT-M14. An evaluation; **nothing of it is implemented**.

`if_attach()` does `ifp->if_index = ++if_index`, an `u_short`, and never uses a number again until the
counter wraps. So an index kept after its interface is gone names nothing: this is what AT-M14 relies on,
and it holds for the first 65,535 interfaces created in one run of the stack.

**After that it does not.** With the counter moved near its end (`fault/index-wrap.patch`), six interfaces
created and removed had 65533, 65534, 65535, **0**, **1** and 2:

| | Consequence | Kind |
|---|---|---|
| Index 0 | an interface that works and that `if_nametoindex()` says does not exist; no zone can name it | **defect**, AT-M21 |
| An index in use, 1 | two live interfaces with one number; `if_indextoname(1)` gives lo0; `ifnet_addrs[1]` is the later one's, and is cleared when it goes | **defect**, AT-M21 |
| An index kept by someone, given to a new interface | a filter hook of the old one would be called for the new one | what a generation would answer |

It takes 65,535 creations without a restart: hours of reloads made on purpose. Low severity, but
what it breaks is an invariant the rest is built on.

**Alternatives for the number**

| | Guarantees | |
|---|---|---|
| A. Leave it | nothing after the wrap | no: 0 and duplicates are wrong at any frequency |
| B. The next free one after the last given, never 0 nor one in use, at most 32767 | live interfaces always differ. A number comes back only after some 32,000 others | **recommended**, AT-M21 |
| The lowest free one | live interfaces differ | no: a removed interface's number would go to the next one at once, which is what AT-M14 corrected |

At most 32767 because `ifr_index` is a signed `short`: above it `SIOCGIFINDEX` gives a negative number.

**B alone is not an identity.** Something kept past its interface can meet the number again, on another one. **Tried**
with a hook that stays on sit8 and a counter of 8 numbers, so that the reuse comes at once (`ifindex reuse`):

| Stack | sit9, with other numbers | sit9, with sit8's number |
|---|---|---|
| B (`index-next-free.patch`) | the old hook is not called | **called for each of 5 packets: wrong** |
| B and a generation in the hook (`index-serial.patch`) | not called | not called |

**Who keeps an index inside the stack**

| Holder | When the interface goes | Meets a new one? |
|---|---|---|
| filter hooks (`pfil_ifindex`) | stay until the program removes them | **yes**, the only one |
| owner of a DNS server | removed with it (`ifnet_clear_dns()`) | no |
| addresses kept over a reload (`arp_dad_keep[]`) | expire in 30 s | no, with some 32,000 numbers between |
| sockets, routes, neighbours | cleared when the interface is detached | no |

**Generation or systematic invalidation?**

| | A generation, compared on use | Every holder invalidated on removal |
|---|---|---|
| How | 32 bits in a private table beside `ifnet_addrs[]`; the hook keeps number and generation | the removal walks the hooks and takes the interface off each |
| Locks | none: the holder is passive | needs `pfil_list_lock` while the API's fence is held exclusively. That lock is held while a hook runs, and a hook may call the API: **deadlock**. Without it the walk is unsafe, as hooks are added and removed outside the fence. Only a sweep deferred until after the fence would do, with a window |
| A holder added later | wrong only if it does not keep the generation, seen where it is compared | wrong if anyone forgets it in the removal |
| Cost | one comparison for each packet and hook with an interface | none for each packet |
| Public ABI | none: `struct ifnet` is in the SDK, in the drivers and read in place by netstat, so nothing goes there | none |
| Until it repeats | see below | never |

**Life of a reference.** The program makes the hook and only the program removes it: neither the end of its interface nor
closing the library does. With a generation, a hook whose interface has gone stays in the list, matches nothing, and is
removed as always; an interface of the same name later is another one, and the program adds a hook for it. That a program that
ends without removing its hooks leaves them behind is older than this and not changed by it.

**When the generation itself wraps.** One counter of 32 bits for all interfaces, never 0 (a hook for no interface). A false match
needs the same number **and** the same generation: at least 2^32 creations with one hook held all the time. At ten
reloads of an interface a second, without pause, 13 years; the 16-bit number takes under two hours. Two words of 32 bits
would be free of it, and are not worth it. A counter for each number would wrap no sooner, and be more to keep.

**Preferred for AT-M21 (the owner's preference too): B, with the generation for the filter hooks.** The rest needs nothing. Also looked at: a count of
holders for each number, so that a held one is not given again. No comparison for each packet, but a program that forgets its
hook keeps a number for good. **Implemented** on the fork, `claude/at-m21-ifindex`, [evidence](evidence/2026-12-23-m25-p01-m21-m28-m29/README.md).

**What no design here can give:** a program's zone (`sin6_scope_id`), `IPV6_MULTICAST_IF` or a number from
`if_nametoindex()` is one integer without a generation. **Accepted limitation**, that of every system with this API; a
program that keeps one asks again after a change.

**Found on the way, and nearer than the wrap:** Neighbour Discovery keeps its state for each interface in a
table of 16 by index (`nd6_ndi[ND6_MAXIFS]`). As numbers are not reused, 15 reloads that recreate an
interface are enough to leave the table. AT-M22 in the [inventory of defects](defects.md). State belongs to the
interface, not to its number; a correction by reusing low numbers would undo AT-M14.

## Life of an address

- There is no reference count: `ifa_refcnt` exists and nothing uses it. `in_control()` and
  `in6_purgeaddr()` free the structure at once (`m_free()`), `if_detach()` the `AF_LINK` one.
- So **no pointer into the inventory outlives `splx()`**: copy, never keep.
- The result is a snapshot, correct at one moment, with nothing pointing back into the stack. It
  may be old when it is read. `SBTC_SIG_ADDRESS_CHANGE_MASK` and `RTM_NEWADDR`/`RTM_DELADDR` tell of
  changes: subscribe first, then list.
- An index is never used again after its interface is gone. It has 16 bits: after 65,535 interfaces
  in one run of the stack it would start over. Read, not tried.

## Size and memory

- One block: entries, then addresses, then names; each address is rounded up to a `long`. It is
  sized for a netmask and another end for every address, so it can be larger than needed, never
  smaller. No fixed limit on interfaces or addresses.
- `freeifaddrs()` frees the block; NULL is allowed. Entries must not be freed one by one.
- No memory: -1, `ENOMEM`, `*pif` NULL. Never a shorter list.
- The block is the **stack's** (`bsd_malloc()`).
- The **public** list is the program's: `libnet.a` builds it with the program's `malloc()`, so it outlives
  the stack and goes with the program. The internal function and its header stay private.
- `if_getaddrs()` is the internal one for a caller that holds the API lock already, as the sysctl does.

## Truncation

| Interface | When the room is too small |
|---|---|
| internal `getifaddrs()` | cannot happen |
| `SIOCGIFCONF`, `SIOCGLIFADDR` | success; `ifc_len` is the length of the whole entries that fit. Nothing says that some are missing: the caller asks again with more until at least one largest entry's room is left over (`sizeof(struct ifreq) + sizeof(struct sockaddr_storage)`), as `ifconfig` does |
| public `getifaddrs()` (AT-M02) | complete, or -1 with `errno`; never short |
| `NET_RT_IFLIST` (AT-M05), as BSD | with no buffer, the size needed plus some spare; with a buffer too small, `ENOMEM`; only whole messages. Size and messages from the same snapshot in one call |

The ioctls stay as they are on BSD: programs depend on it. That silence, taken for completeness, is
what lost addresses in the old private `getifaddrs()`.

## Who does what

- **AT-M01:** this inventory, complete and correct, inside the stack; the requests that answer for one address.
- **AT-M02:** public header and ABI, who owns the memory, the zone of link-local addresses.
- **AT-M05:** the routing sysctl's messages, made from the same list, in the core (`sysctl_iflist()`,
  `api/getifaddrs.c`): listing addresses does not load the admin module.
- **AT-M03:** `SIOCGIFNAME`, from `ifnet`; RFC 3493's calls in `libnet.a`, from the public list. **AT-M06:** the same requests through `ioctl()`.

# Scope, contracts and results by item

Moved here from the roadmap on 2026-12-24, as recorded then. What is open, and in what order, is in the [roadmap](roadmap.md).

## Matter-derived socket and interface compatibility gaps (2026-12-17)

**Owner decision (2026-12-17): prioritize this roadmap within the AROSTCP workstream**, ahead of discretionary SANA-II observability work, using the native AROS architecture and the stack's BSD lineage as the design baseline. This supersedes the earlier planning-only priority statement. Keep the Matter Express and mDNS workstreams independent; do not interrupt active deliveries, reopen accepted milestones, or make Matter Express conditional on completing this roadmap. Reconcile historical work and current upstream before implementation. This priority decision is not authorization to submit upstream PRs or introduce an incompatible ABI.

Provenance: aros-matter branch `matter-express`, commit `30995bee9366188aaf1924b823e45f4f89904bc8`; [bring-up notes](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-bringup.md), [ME1 socket probes and IPv6 interface enumeration](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-me1.md). The port's task-owned socket context and native ioctl snapshot are already exercised on hosted AROS; these are consumer adaptations, not qualification of the proposed generic API. Pin and inspect current upstream AROSTCP and SDK before changes, and reproduce each deficiency independently.

| ID | Recovered gap and proposed scope | Acceptance / dependency |
|---|---|---|
| AT-M01 | Accurate per-address interface inventory: IPv6 mask ioctl reported to select the first address rather than the requested alias; private enumeration omits IPv6 masks. Audit existing IPv4/IPv6 ioctl contracts, flags, scopes, prefix lengths and variable-length addresses. | Distinct aliases on one interface with different prefix lengths return the correct mask; preserve link-local zones, flags and interface identity; test additions/removals, empty results and large alias sets. |
| AT-M02 | Public BSD-compatible `getifaddrs()` / `freeifaddrs()` API with an agreed SDK header, ABI and allocator ownership. Existing private `getifaddrs(struct ifaddrs **, struct SocketBase *)` is not the public API and cannot simply be exported unchanged. | Complete IPv4/IPv6 snapshots, accurate masks for aliases, interface flags, names and applicable address fields; correct allocation/free and partial-failure cleanup; task-local socket-base semantics and compatibility with existing consumers. Depends on AT-M01 or equivalent canonical inventory. |
| AT-M03 | Interface index-to-name lookup: `SIOCGIFNAME` reportedly unavailable in the hosted stack; the Matter port uses its snapshot. Audit existing native and public equivalents, then supply the missing contract if confirmed. | Correct round trip between index and name, including invalid and removed indices, bounded output and existing name-to-index behavior; no redundant inventory implementation. Coordinate with AT-M01/M02. |
| AT-M04 | Scatter/gather caller-vector preservation: the Matter wrapper copies `iovec` arrays because `sendmsg()` / `recvmsg()` advance them in-place; static comparison confirms this divergence is present in the 2009 AROSTCP import and absent at the public API boundary in Net/2. See [AT-M04 historical diagnosis](defects.md#at-m04-historical-diagnosis-and-design). Verify advertised native/POSIX compatibility contracts and reproduce before selecting a fix; audit adjacent vectored APIs without expanding scope automatically. | Caller vector bases/lengths preserved where required, correct byte counts and receive metadata, multiple/zero-length vectors, partial transfers, nonblocking errors, IPv4/IPv6 and existing regressions. |
| AT-M05 | BSD routing sysctl interface dump (`NET_RT_IFLIST` or the documented compatible AROS contract): recorded as absent; implement as a planned compatibility feature, independently of the public getifaddrs API's choice of backend. Preserve native ioctl access. | Reconcile existing upstream functionality and define the BSD-compatible public MIB/message layout; test size negotiation, variable-length routing records, interface identity, aliases, address flags/scopes, snapshot changes, malformed requests and memory/error handling. Coordinate with AT-M01/M02; do not duplicate enumeration. |

## Architecture and reference hierarchy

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

## Execution priority and gates

1. **Audit and reproduce (first checkpoint):** pin upstream and SDK/image pair, recover existing PRs and compatibility work, and independently reproduce AT-M01–AT-M05 against the current contracts. Record reference BSD/KAME paths, exact revisions, expected/observed behavior, classification and proposed scope. Do not redo merged work.
2. **High priority — interface inventory:** AT-M01 first, then AT-M02 and AT-M03 in a coordinated sequence. Reuse the canonical inventory and existing public/native helpers. Design review before freezing new header, vector, ABI or allocator conventions.
3. **High priority, independent — AT-M04:** may proceed in parallel or before the interface sequence once reproduced. Prefer the existing native ABI plus a minimal compatible correction; avoid unbounded stack use, unnecessary copying or allocation in data paths, and measure any overhead rather than assume it is zero.
4. **Planned follow-up — AT-M05:** owner confirmed the BSD-compatible routing sysctl interface dump as a non-conditional objective, alongside the existing ioctl mechanism. Implement any confirmed missing functionality after the canonical inventory is established; reuse the inventory rather than duplicate it. AT-M02 need not wait for this work; choose its backend during design review. Do not require proof of a new consumer to retain AT-M05. Audit and reconcile an already implemented compatible interface rather than reimplement it. Broader routing MIB operations are outside this item's scope unless separately approved.
5. **Qualification and handoff:** use current qualified SDK pairs, CUnit and independent BSD-compatible consumer tests; cover IPv4/IPv6, aliases, link-local zones, flags, dynamic removal, partial I/O, errors, allocation failure, old consumers and ABI/word-size/alignment/endianness. Initially hosted x86_64 (little-endian), then m68k (big-endian) where a qualified target exists. Keep wire byte order distinct from native ABI order, follow the shared endianness policy, and never infer runtime qualification from cross-compilation. Measure throughput/CPU/memory and hot-path overhead against pinned baseline, especially for m68k. Inventory queries should be on demand rather than per packet; do not add permanent polling. Validate Matter's adapter tests against the resulting API before deciding whether to remove local workarounds; do not change the consumer automatically. Record qualification blockers explicitly.

The above is the priority order for this roadmap, not a claim that all five deficiencies remain present upstream or a commitment to implementing a particular ABI. Report status, design, evidence and coherent upstream PR boundaries to the owner; upstream publication requires separate authorization.

Not a stack defect by itself: Matter's select/pipe wakeup and POSIX descriptor assumptions are handled by task-owned bsdsocket contexts and Exec signals through WaitSelect; preserve that architecture. WSL/LAN multicast delivery workaround is a bench issue, not evidence of a missing AROSTCP capability.

## AT-M01: state, 2026-12-23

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

## Two questions of design, 2026-12-23

Asked by the owner before AT-M06. Evaluated by experiment, registered, **not implemented**.

| Question | Conclusion | To correct | Accepted limitation |
|---|---|---|---|
| AT-M14: does a 16-bit index identify an interface? | [Yes until it wraps](address-inventory.md#the-index-as-an-identity-what-16-bits-guarantee), then not even live ones differ | AT-M21: next free index, never 0 nor in use, **and** a private generation for the filter hooks, the one holder that outlives its interface; both tried as prototypes | a number kept by a program has no generation, here as in the BSDs |
| AT-M02: do `getifaddrs()` and `freeifaddrs()` always match? | [Not always](at-m02-design.md#one-provider-for-the-pair): the order of the link can mix two providers | AT-M25: a guard inside our `getifaddrs()`, which refuses when the program's `freeifaddrs()` is not ours. The header stays as it is | it refuses, it does not repair: the program has to be linked right |

## AT-M14, AT-M03, AT-M18 and AT-M20: state, 2026-12-23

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
