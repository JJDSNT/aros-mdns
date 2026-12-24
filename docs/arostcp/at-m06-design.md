# AT-M06: ioctl() on a socket. Design

Done on the fork 2026-12-23, `claude/at-m06-ioctl`, `6ba58f9a97`, on upstream `aae1127b75`; needs no other
item. [State](at-m06-design.md#at-m06-state-2026-12-23), [evidence](evidence/2026-12-23-at-m06/README.md).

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

# Results, and the finding it came from

Moved here from the roadmap on 2026-12-24, as recorded then. What is open, and in what order, is in the [roadmap](roadmap.md).

## AT-M06: state, 2026-12-23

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

## Findings from the WebSockets port (2026-12-23)

Registered with the owner's authorization after W1 of [aros-websockets](https://github.com/JJDSNT/aros-websockets) was accepted ([evidence](https://github.com/JJDSNT/aros-websockets/blob/main/AI_context/research/W1-evidence.md)). Measured on hosted x86_64, AROS `d02e9b6ff6`; sources read at `5728b2fb7e`, where the file concerned is identical. Registration only: no priority change and no implementation authorized.

| ID | Classification | Finding | Scope and acceptance |
|---|---|---|---|
| AT-M06 | Deficiency of the existing infrastructure, reproduced | Portable `ioctl()` on a socket cannot list interfaces. posixc dispatches the request to the stack's descriptor hook, and `fdh_sock_ioctl()` (`bsdsocket/api/amiga_fdhooks.c`) handles only `FIONBIO` and `FIONREAD`; every other request returns `EINVAL`. `IoctlSocket()` on the same socket answers `SIOCGIFCONF` correctly. Consumers that take `EINVAL` for "buffer too small", as libwebsockets does, grow the buffer until memory runs out | Interface requests give the same results through `ioctl()` and `IoctlSocket()`, including errors, or an explicit decision to support a subset and return an error that callers do not mistake for a short buffer. Existing `FIONBIO` and `FIONREAD` behavior, including the `NULL` query, unchanged |
| AT-P01 | Investigation and optimization opportunity. **Not a leak, and not a demonstrated defect**. [Diagnosed 2026-12-23](pool-study.md): one mbuf for each PCB in TIME_WAIT, unneeded as information; two alternatives, open | A closed loopback connection keeps about 5 KB of system memory, counting both ends, while in TIME_WAIT (2 × MSL, 60 s). Eight cycles of 50 connections held about 2.1 MB; nearly all of it returned after 60 s. A program using only bsdsocket calls shows the same. 184 to 250 KB remained afterwards, not explained yet | Find what is held (protocol control blocks, socket buffers, mbufs) and whether buffers can be released on entering TIME_WAIT, as BSD descendants do. TIME_WAIT itself and its duration are correct protocol behavior and stay. Measure on m68k, where it weighs most. Repeat the bursts to see whether the remainder is a fixed pool |

**AT-M06 and AT-M02.** They are related but neither replaces the other. AT-M02 adds the public `getifaddrs()`, which can read the inventory inside the stack and does not need `ioctl()`. AT-M06 concerns existing portable code that calls `ioctl(SIOCGIFCONF)` directly, which AT-M02 would not fix. A portable `getifaddrs()` built over `ioctl()`, as the one in libwebsockets, works only with AT-M06. Both should answer from the canonical inventory of AT-M01, so design them together. The current workaround maps `ioctl` to `IoctlSocket` in the port.

Probes: [`mem-probe.c` and `tcp-mem.c`](https://github.com/JJDSNT/aros-websockets/tree/main/port/tests), [memory results](https://github.com/JJDSNT/aros-websockets/blob/main/AI_context/research/w1-evidence/memory-x86_64.txt).
