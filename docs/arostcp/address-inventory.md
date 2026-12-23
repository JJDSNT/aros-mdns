# The address inventory: contracts for AT-M02 and AT-M05

Written with AT-M01, 2026-12-23, from the sources at upstream `aae1127b75` with the three AT-M01
commits. "Is" describes that code; "for AT-M02/AT-M05" is what those items have to respect, and
**proposed** marks what is still to be decided in their design.

## One inventory

`ifnet` (every interface) and each interface's `ifp->if_addrlist` are the inventory. Nothing is
kept beside it. `in_ifaddr` and `in6_ifaddr` are the families' own lists of the same structures, for
their lookups; no enumeration uses them any more.

| Reader | Gives | Reads at |
|---|---|---|
| `getifaddrs()` in the stack (`api/getifaddrs.c`) | everything, one allocation | API lock and `splimp` |
| `SIOCGIFCONF` | every address, no flags or netmask | API lock and `splimp` (`splimp` since AT-M01) |
| `SIOCGLIFADDR` | the IPv6 addresses, in the same order | API lock and `splimp` (`splimp` since AT-M01) |
| `if_nameindex()`, `if_indextoname()`, `if_nametoindex()` | from the `AF_LINK` entries of `getifaddrs()` | as `getifaddrs()`; see AT-M14 |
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
- `ifa_data`: always NULL. **Proposed** for AT-M05: `if_msghdr` counters come from the `ifnet`, so
  the internal entry needs them added there, in the same walk.
- Bytes are in network order inside addresses, native elsewhere, as in every `sockaddr`.
- **Not in it:** the state of an IPv6 address (tentative, duplicated, deprecated) and its lifetimes;
  `SIOCGIFAFLAG_IN6` has the state. An address being probed is listed, as on BSD.
- **To decide in AT-M02:** a link-local address has `sin6_scope_id` 0 (the stack does not set it, nor
  embeds the zone in the address). Callers of a public `getifaddrs()` expect the interface's index
  there. Setting it in the internal list gives it to AT-M05 too.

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
| `if_nametoindex()`, `MiamiIsOnline()`, `MiamiOnOffline()`, `MiamiPFAddHook()`: `ifunit()` or the `ifnet` list | none; only the interfaces, not addresses | **defect**, AT-M14 |
| `SIOCGIFHWADDR` (`net/if.c`) | API lock, no `spl` | sound: stops at the first entry, the `AF_LINK` one, freed only with the interface |
| `ifa_ifwith*()`, `ifaof_ifpforaddr()`, `route.c`, `rtsock.c` | the caller's `spl`: `splnet` of the socket layer, `route_usrreq()`, `rtrequest()`, or the stack's task | sound by the callers read |
| `findid()`, `if_down()`, `if_detach()`, ARP requests | `splimp` | sound |
| `nd6*.c`, `in6.c`, `in_family_udp.c` | stack's task at `spl`, or `in6_control()` | sound |

Neither defect is in the way of AT-M02 or AT-M05, which use `getifaddrs()`. A pointer returned by
`ifa_ifwith*()` is only good while the caller keeps `spl`.

## Life of an address

- There is no reference count: `ifa_refcnt` exists and nothing uses it. `in_control()` and
  `in6_purgeaddr()` free the structure at once (`m_free()`), `if_detach()` the `AF_LINK` one.
- So **no pointer into the inventory outlives `splx()`**: copy, never keep.
- The result is a snapshot, correct at one moment, with nothing pointing back into the stack. It
  may be old when it is read. `SBTC_SIG_ADDRESS_CHANGE_MASK` and `RTM_NEWADDR`/`RTM_DELADDR` tell of
  changes: subscribe first, then list.
- An index is never used again after its interface is gone.

## Size and memory

- One block: entries, then addresses, then names; each address is rounded up to a `long`. It is
  sized for a netmask and another end for every address, so it can be larger than needed, never
  smaller. No fixed limit on interfaces or addresses.
- `freeifaddrs()` frees the block; NULL is allowed. Entries must not be freed one by one.
- No memory: -1, `ENOMEM`, `*pif` NULL. Never a shorter list.
- The block is the **stack's** (`bsd_malloc()`).
- **To decide in AT-M02:** who frees a public list. Proposed: the link library allocates in the
  program's own C library and copies, so that the list outlives `CloseLibrary()` and is freed with the
  program. The internal two-argument function and its header stay private.

## Truncation

| Interface | When the room is too small |
|---|---|
| internal `getifaddrs()` | cannot happen |
| `SIOCGIFCONF`, `SIOCGLIFADDR` | success; `ifc_len` is the length of the whole entries that fit. Nothing says that some are missing: the caller asks again with more until at least one largest entry's room is left over (`sizeof(struct ifreq) + sizeof(struct sockaddr_storage)`), as `ifconfig` does |
| AT-M02, proposed | complete, or -1 with `errno`; never short |
| AT-M05, proposed, as BSD | with no buffer, the size needed plus some spare; with a buffer too small, `ENOMEM`; only whole messages. Size and messages from the same snapshot in one call |

The ioctls stay as they are on BSD: programs depend on it. That silence, taken for completeness, is
what lost addresses in the old private `getifaddrs()`.

## Who does what

- **AT-M01:** this inventory, complete and correct, inside the stack; the requests that answer for one address.
- **AT-M02:** public header and ABI, who owns the memory, the zone of link-local addresses.
- **AT-M05:** the routing sysctl's messages, made from the same list. The routing socket's code is in
  the admin module, so the function has to be put in the core's table (`net/netcore.def`) then.
- **AT-M03:** `SIOCGIFNAME`, from `ifnet_addrs[]` or this list. **AT-M06:** the same requests through `ioctl()`.
