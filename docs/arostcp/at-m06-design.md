# AT-M06: ioctl() on a socket. Design

Done on the fork 2026-12-23, `claude/at-m06-ioctl`, `6ba58f9a97`, on upstream `aae1127b75`; needs no other
item. [State](roadmap.md#at-m06-state-2026-12-23), [evidence](evidence/2026-12-23-at-m06/README.md).

## What there was

- posixc's `ioctl()` gives a descriptor that is not its own to the hook `fd.library` has for it. The
  stack's, `fdh_sock_ioctl()` (`api/amiga_fdhooks.c`), knew `FIONBIO` and `FIONREAD`; the rest was `EINVAL`.
- `IoctlSocket()` (`api/amiga_generic.c`) has everything: size and direction of the argument, modules
  started on demand, the owner, interfaces, routes, the protocol.
- `EINVAL` is what Solaris says for a buffer that is too small, so libwebsockets' `getifaddrs()`
  doubles its buffer until there is no memory.

## Decision

**One body, two ways in.** What `IoctlSocket()` did is `api_ioctl()`; `IoctlSocket()` and the hook call it.
Nothing is enumerated or translated a second time, and a request added later works both ways.

| Question | Answer |
|---|---|
| Which socket | `IoctlSocket()`: the base's table. The hook: the socket `fd.library` has for the descriptor, checked again under the lock, as the caller's base may be another or none |
| A task without a base | gets a temporary one, as the hook's reads and writes do |
| Modules on demand | before the lock, in the shared body, as before |
| `FIONBIO`, `FIONREAD` | as they were in the hook, the `NULL` query of `fcntl(F_GETFL)` included |
| `FIONREAD`, `SIOCATMARK` | an `int`. `IoctlSocket()`'s are `long`, 8 bytes on a 64-bit target: passed on as they are, 4 bytes beyond the program's `int` would be written |
| `FIOSETOWN`, `FIOGETOWN`, `SIOCSPGRP`, `SIOCGPGRP` | `EINVAL`, as before. Here the owner is a `struct Task *`; a portable program has a process ID, which would be taken for an address |
| A request that is none of a socket's (`TIOCGWINSZ`) | `ENOTTY`, POSIX's answer, and the argument is not touched |
| No argument where one is needed | `EFAULT`, both ways. `IoctlSocket()` used to go on with NULL and die in the stack with the lock held |

**Errors** are `IoctlSocket()`'s: `ENXIO` for an interface that does not exist.

## Native API: who uses FIONREAD and SIOCATMARK, and with what

**The native contract is `long`** and says so twice: the request's number (`_IOR('f', 127, long)`) and the autodoc
("a pointer to a long"). AT-M06 leaves `IoctlSocket()`'s answers as they were.

| Consumer | Argument | |
|---|---|---|
| aros-mcp, `mcp_call.c` (debug build), `connprobe.c` | `LONG av` (32 bits), `IoctlSocket(FIONREAD)` | **incompatible on 64-bit targets, before and after AT-M06:** 8 bytes are zeroed in 4. Their defect against the contract, easily made: `LONG` is 32 bits on AROS. Not changed here |
| `m68kemu_socket.c`, the 68k emulation of `bsdsocket.library` | a union of `long` and `int`, on purpose | right |
| `bpf_ioctl(FIONREAD)` (`rs_bpf.c`) | writes a `long` | another call, not reached by `ioctl()`; as declared |
| `common/lib/net/ioctl.c` | passes the pointer on, so `long` | not a consumer: the file is in no build, `libnet.a` has no `ioctl()` |
| `FIONBIO`, `FIOASYNC`, callers with `int` or `long` | only 4 bytes are read | right on little-endian |
| Rust's `libc` for AROS | the number as declared; programs pass an `int` through posixc's `ioctl()` | right with the hook, which has always written an `int` for `FIONREAD` |
| `SIOCATMARK` | no caller found in the AROS tree, nor in the repositories that hold programs of ours | - |

Searched: the AROS tree and aros-matter, aros-midihub, aros-websockets, aros-inference, aros-agents, aros-mcp,
aros-pestinha, aros-bluzing, files under version control. Third-party binaries cannot be searched.

**Incompatibilities registered**

- **A `LONG` or `int` passed to `IoctlSocket(FIONREAD)`** on a 64-bit target: 4 bytes after it are zeroed. **Reproduced**, the same on the
  reference stack and with AT-M06 ([output](evidence/2026-12-23-at-m06/native-fionread.txt)). A fault of the caller against the
  written contract; the two programs of aros-mcp have it. Its remedy is a `long` there, or `ioctl()`.
- **AT-M26, byte order.** The stack writes the value as an `int` at the start of the `long`, and reads `FIONBIO` the same way.
  Right on 32-bit targets, m68k included, and on 64-bit little-endian. On a 64-bit **big-endian** target `FIONREAD` would be
  multiplied by 2^32 and `FIONBIO` with a `long` 1 would read 0. No such AROS target is known to be in use here; by reading.
- **For m68k nothing changes:** `int`, `long` and `LONG` are all 32 bits.
- **`ioctl(SIOCATMARK)`** was `EINVAL` until now, so nobody depended on its size: `int`, POSIX's own `sockatmark()` tradition.

## Limits, accepted

- `SIOCGIFCONF` still cannot say that the list was cut: that is the request's own contract. The usual
  loop, a larger buffer until there is room to spare, ends.
- `ioctl()` is not a substitute for `getifaddrs()`: no netmask, and flags by a request of their own.
