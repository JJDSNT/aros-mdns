# AT-M02: a public getifaddrs(). Design

2026-12-23, sources read at upstream `aae1127b75` with the AT-M01 commits. **Approved by the
owner 2026-12-23: option A, AT-M05 first, two separate items.** Implemented on the fork, [state](at-m02-design.md#at-m05-and-at-m02-state-2026-12-23);
what the implementation settled is at the end. Based on the [inventory's contracts](address-inventory.md).

## What there is

- No `<ifaddrs.h>` and no `getifaddrs()` in the SDK. The one inside the stack takes a `SocketBase` and
  stays private. libwebsockets carries its own, Matter lists with ioctls.
- **Rust for AROS already has a public one** (upstream `20003b5a08`): `getifaddrs()`/`freeifaddrs()`
  are defined in its std, built from ioctls, IPv4 only, MTU in `ifa_data`. Its `libc` crate declares
  `struct ifaddrs` in BSD's layout. So the layout is in use, and the symbol exists in Rust programs.
- `miami.library` has `MiamiSysCtl()` (vector 5) and `if_nameindex()` and its like (46 to 49). The
  sysctl serves `CTL_NET` variables only: `kern_sysctl.c` says there is no `PF_ROUTE` dump. The stack's
  `Readme.md` (6.3) names a `NET_RT_DUMP` sysctl that does not exist.
- `<net/if.h>` has `if_msghdr` and `ifa_msghdr`, `<sys/socket.h>` `NET_RT_IFLIST`; the stack does not
  answer it (AT-M05).

## Where the list comes from

| | How | For | Against |
|---|---|---|---|
| **A, chosen** | the stack answers `sysctl(NET_RT_IFLIST)` from its internal list; `getifaddrs()` in `libnet.a` asks for it and builds the BSD list, as FreeBSD's and KAME's do | no new library vector, no ABI of our own; one snapshot; size and `ENOMEM` are part of the contract; delivers AT-M05 with it; interface data for `ifa_data` | AT-M05's messages have to be right first; the program copies once more |
| B | two new vectors that return the stack's list | least code | a new ABI for good; the memory is the stack's: lost if the program ends without freeing, dangling if the stack ends first |
| C | `libnet.a` builds it from ioctls | works on older stacks | a second enumeration, one request per address, not one snapshot; what AT-M01 set out to end |

With A, AT-M05 is no longer after AT-M02 but its first half. That changes the order in the roadmap.

## Contract

```c
/* <ifaddrs.h>: BSD's layout, the one Rust's libc crate declares */
struct ifaddrs {
    struct ifaddrs  *ifa_next;
    char            *ifa_name;
    unsigned int     ifa_flags;
    struct sockaddr *ifa_addr;
    struct sockaddr *ifa_netmask;
    struct sockaddr *ifa_dstaddr;   /* ifa_broadaddr is the same field */
    void            *ifa_data;
};
int  getifaddrs(struct ifaddrs **);
void freeifaddrs(struct ifaddrs *);
```

- **Memory:** one `malloc()` of the program. It outlives the stack and goes with the program.
- **Result:** the whole list, or -1 with `errno` and the pointer NULL. Never a short one: `ENOMEM` from
  the sysctl means it grew, and it is asked again, a limited number of times.
- **Tasks:** it opens and closes `miami.library` itself in each call and needs no `SocketBase`, so any
  task may call it. `MiamiSysCtl()` returns its error, so nothing depends on whose `errno` a base has.
- **No stack running:** -1, `ENOSYS`. **A stack without the sysctl:** -1, `EOPNOTSUPP`.
- **Entries:** as in the inventory. `ifa_data` is a `struct if_data` on `AF_LINK` entries, else NULL.
- **Zone:** `sin6_scope_id` is the interface's index for link-local addresses, set in the internal
  list. The ioctls keep answering 0: changing them is not needed for this.
- **Linking:** `-lnet`, in an object of its own. A program that defines the function itself (Rust's std,
  libwebsockets' builtin) keeps its own; both functions are weak for that, see below.

## Order

1. **Stack, AT-M05:** `NET_RT_IFLIST` from the internal list: size request, `ENOMEM`, whole messages,
   the family and index filters. Needs AT-M01's third commit.
2. **Header and `libnet.a`, AT-M02:** needs 1.
3. **AT-M03:** `if_nametoindex()` and its like exist as `miami.library` calls. Decide on plain functions in
   `libnet.a`, and `SIOCGIFNAME`, after 2. Closes AT-M14.
4. **AT-M06:** interface requests through `ioctl()`. Depends on none of these.

Each is a PR of its own. Rust's std could use 2 later; that is upstream's and not planned here.

## Tests

- Against `SIOCGIFCONF`, the per-address requests and `if_nameindex()`: same addresses, netmasks and
  flags, with 0, 1 and 40 aliases, a tunnel, and buffers of every size for the sysctl.
- While addresses are added, deleted and expire (`racelist load`), on one CPU and SMP.
- Out of memory; no stack; the list used and freed after the library is closed; several tasks at once.
- Linked with `-lnet`, and with a program that has its own `getifaddrs()`.
- libwebsockets without its builtin, as a consumer, only with authorization for that repository.
- Compiled for m68k; messages checked for alignment to `long`. No big-endian run is available.

## Settled by the implementation

- **BSD.** FreeBSD stable/8's own `getifaddrs.c`, the last to use `NET_RT_IFLIST`, compiled for AROS and
  reading our sysctl, gives the same list field by field. Today's FreeBSD asks for `NET_RT_IFLISTL`,
  which is not answered. OpenBSD's messages have a header length ours have not; not tried.
- **SocketBase.** The function opens `miami.library` for each call and closes it; that opens the task's own
  `bsdsocket.library` base, or counts up the one it has. The program's `errno` pointer and sockets are not
  touched. Tasks with no base of their own call it at the same time.
- **Older stacks** refuse the name with `EOPNOTSUPP`. No fallback on ioctls: it would be the second
  enumeration again, and could lose addresses in silence.
- **Changes meanwhile.** Sizes come with a tenth to spare; if more is added it asks again, 5 times in
  all, then `ENOMEM`. That is FreeBSD's number too.
- **Rust.** An object of its own in `libnet.a` is not enough: with `-lnet` before Rust's std the linker took
  ours first and then found std's twice defined. Weak definitions solve it in either order. Its std
  goes on with its own function, IPv4 only; to use this one is a change upstream, not planned here.
- **Architectures.** Messages and addresses are aligned to a `long`; on 32-bit and 64-bit targets the
  fields are the native structures', address bytes in network order as in every `sockaddr`. m68k:
  compiled, sizes and the call's registers checked in the generated code, not run.
- **ABI added:** the header and two functions in `libnet.a`. No library vector, no new structure in the stack's
  interface; `NET_RT_IFLIST`, the messages and `MiamiSysCtl()` were in the SDK already.

## Weak symbols: decision and what it means for static linking

**Decision, 2026-12-23:** the public functions of `libnet.a` that programs from elsewhere also bring are
weak: `getifaddrs()`, `freeifaddrs()` and, with AT-M03, `if_nametoindex()`, `if_indextoname()`,
`if_nameindex()`, `if_freenameindex()`.

- **A program's own definition wins, in any order of objects and libraries.** Strong, ours would be a
  duplicate and the link fail when `-lnet` comes first. Tried in both orders.
- **It wins in silence.** The linker does not say which one is used: a Rust program goes on with its
  std's list, IPv4 only. `nm` on the program tells: `W` is ours, `T` its own.
- **What allocates and what frees must be of one provider.** A program that defines `getifaddrs()` and not
  `freeifaddrs()` would free its own memory with ours. Ours is a plain `free()`, so it works for
  one `malloc()`ed block and for nothing else. Define both or none.
- **A library linked into the program gets the program's version too.** Its structure has to be BSD's
  layout; Rust's and libwebsockets' are declared so. So `libnet.a`'s own calls do not go through the weak
  name: they use `__net_getifaddrs()`. Tried with a program whose `getifaddrs()` gives nothing.
- **Two weak ones:** the linker takes the first it finds. Nothing else here defines them weak.
- **A weak definition is still fetched from the archive** when nothing before it defines the name.
  Only a weak *reference* would not fetch it, and there is none.
- **Nothing changes for shared libraries or the ABI.** It is settled when the program is linked;
  a correction in `libnet.a` reaches a program when it is linked again.
- **Not tried:** a real Rust link (simulated in C), LTO, linkers other than GNU ld.

## One provider for the pair

Question of the owner, 2026-12-23. An evaluation; **nothing of it is implemented**. AT-M25.

**The risk is real, not only a program that defines half.** The two names are resolved apart. Tried
with another provider whose two functions are in two objects of an archive, and a program that uses both:

| Link order | `getifaddrs()` | `freeifaddrs()` | |
|---|---|---|---|
| the other's archive first | the other's | the other's | right |
| `libnet.a` first | **ours** | **the other's** | run: a function that frees each entry gets our single block |

With Rust's `freeifaddrs()`, which calls `free()` for each entry, the second is a `free()` of addresses
inside a block: memory corrupted. A provider with both in **one** object is safe in any order:
libwebsockets has one file. Rust's std has them in one module; whether its compiled objects keep
them together was **not tried**, there is no toolchain here.

**Correction of the first evaluation, same day.** It recommended binding both names to ours in the header
(E below). Compared further, that breaks a case that works today, and is **no longer recommended**.

**Alternatives**

| | | |
|---|---|---|
| A. Document it | the link above stays wrong, in silence | not enough alone |
| B. Strong names | duplicate definition with Rust and libwebsockets when `-lnet` is first | no: the coexistence is lost |
| C. Recognize our list in `freeifaddrs()` | the other's function is the one that runs, not ours | no |
| D. One allocation for each entry, as Rust's | right for that provider by chance of its layout, not for one that frees names and addresses too, as libwebsockets' | no |
| E. The header binds both names to our own symbols (`__asm__` labels) | changes the contract of the header, and splits a program into those who include it and those who do not | no |
| F. **A guard inside our `getifaddrs()`:** if the program's `freeifaddrs()` is not ours, it fails with `ENOTSUP` and an empty list | no list of ours ever reaches another's `free()`. Header, symbols and layout as they are | **recommended** |

**Compared**, each built and run on hosted x86_64; "other" is a stand-in for another library's pair:

| Case | Today | E, header | F, guard |
|---|---|---|---|
| C, the other's two functions in two objects, `-lnet` first | **ours freed by the other** | right | refused |
| The same in C++ | **ours freed by the other** | right | refused |
| The same with LTO in the program | **ours freed by the other** | right | refused |
| C with our header gives its list to code without it, whose library has a pair in one object (Rust's way) | right, all the other's | **ours freed by the other** | right, all the other's |
| Program that defines only `freeifaddrs()` | **ours freed by the other** | does not link | refused |
| Foreign function interface or C without our header, no other pair | ours | ours | ours |
| configure's test, `char getifaddrs();` | links | links | links |

- **C and C++:** F needs nothing from them; the names in the object files stay the conventional ones.
- **Rust and other languages** declare `getifaddrs` themselves and never see our header. With E a list that crosses
  between C and Rust is made by one library and freed by the other; with F both follow the same symbol.
- **Conventional POSIX-like symbols:** `getifaddrs` is not POSIX but every system gives it by that name. E
  makes the address of the function, and what a debugger or `nm` shows, depend on the header. F does not.
- **The opposite mix,** another's `getifaddrs()` and our `freeifaddrs()`, cannot corrupt: ours is `free()` of the
  first entry. It is right for one block, and loses the rest (a leak) for one allocation for each entry.
- **F's cost:** one comparison for each call. How: `freeifaddrs` a weak alias of a private `__net_freeifaddrs`, and
  `getifaddrs()` compares the two addresses. The same for `if_nameindex()`/`if_freenameindex()`.
- **F refuses, it does not repair:** the program gets an error where it would have had its memory corrupted. Whoever links
  puts the other library first, or defines both.

**Not tried:** a real Rust program or LTO of the Rust side, clang, another linker, LTO of `libnet.a`
itself. F compiles for m68k with the symbols expected (`W freeifaddrs`, `T __net_freeifaddrs`); not run there.

**State:** prototype outside the tree. No change to the public contract, nor to the branch of AT-M02, was made.
If accepted, F is a change to one file of `libnet.a`, before AT-M02 (PR E) is submitted.
[Raw output](evidence/2026-12-23-at-m06/pairs.txt).

**Who owns and frees the memory, with the guard**, 200 lists made and freed in each case, and one freed by another task
(`ifaown`, [output](evidence/2026-12-23-at-m06/ownership.txt)):

| Program | Without the guard | With it |
|---|---|---|
| ours, both | nothing lost | the same |
| its own `getifaddrs()`, our `freeifaddrs()` | runs | the same |
| its own pair | runs | the same: ours is not reached |
| its own `freeifaddrs()` only | gets our list; that function decides what becomes of it | refused every time, `ENOTSUP`, NULL, nothing allocated |

`if_nameindex()` and `if_nametoindex()` work in all of them: they use the private function and `free()`. The guard brings no new owner and
no new way to free. **Approved by the owner, 2026-12-23**, and on the fork, `claude/at-m25-getifaddrs-guard`; `cunit-net-ifaddrspair` is a program with a mixed pair. Fully qualified only with real Rust; LTO of `libnet.a` is open too.

# Results

Moved here from the roadmap on 2026-12-24, as recorded then. What is open, and in what order, is in the [roadmap](roadmap.md).

## AT-M05 and AT-M02: state, 2026-12-23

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
