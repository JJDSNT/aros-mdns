# The mbuf pool: diagnosis and open design (AT-P01, AT-P02, AT-P03)

2026-12-23. Asked by the owner. **A diagnosis: nothing here is implemented and no architecture is chosen.**
Measured on hosted x86_64 with one CPU unless it says SMP, on three stacks under the same load: the reference (upstream
`d02e9b6ff6`), the sum of AT-M03 to M20 with AT-M06 (`04f3edfdc5`), and that with the send-path corrections
(`8e18e78978`). [Evidence](evidence/2026-12-23-pool/README.md), [tools](../../tests/arostcp/README.md#the-mbuf-pool-at-p01-at-p02).

## Four things that look alike

| | What | Verdict |
|---|---|---|
| Legitimate retention | the protocol control block of a connection in TIME_WAIT, for 60 s (2 MSL) | correct TCP, stays |
| Legitimate retention | the buffers that wait with the network driver for the next packets | correct, but a large fixed share of the pool: below |
| Unnecessary retention | the header template of a connection in TIME_WAIT, one whole mbuf of 256 bytes for 20 that can be rebuilt | **found**: AT-P01 |
| Pressure | mbufs used up while clusters are idle, and the reverse | **found, reproduced on all three stacks**: AT-P02 |
| Leak | memory that nothing will give back | **none found**: after every load the PCBs and the mbufs in use return to what they were |
| Size | 4 MB (1 MB on m68k) for everything | not judged: with the division as it is, more memory only moves the point |

## What a closed connection keeps

300 connections opened, 1 KB carried by each, and closed in three ways. The PCBs are counted in the stack's own list.

| Closed first by | PCBs in TIME_WAIT | `header` mbufs kept | After 60 s |
|---|---|---|---|
| the client | 300 | 300 | both gone |
| the server | 300 | 300 | both gone |
| both at once | 600 | 600 | both gone |

The same on the three stacks, nine runs, one mbuf for each PCB without exception; in one run 599 and 599. A simultaneous
close leaves both ends in TIME_WAIT, as RFC 9293 has it. Clusters and data are given back at once.

**That mbuf is `t_template`** (`tcp_template()`): ports, header length and zeros. Kept as well, from system
memory and not from the pool: `struct tcpcb`, `struct inpcb`, `struct socket` with its semaphores. This is AT-P01's 5 KB.

**Negative result, recorded as such.** The hypothesis was that TIME_WAIT by itself uses up the pool. It does not: 1300
connections one after another leave the pool working on all three stacks, as it still can grow. It does so only together
with a pool that can no longer grow (next section). AT-P01 stays open: its subject is the memory, not that failure.

### Is the template needed?

**As the code is, yes.** In TIME_WAIT a repeated FIN is acknowledged through `tcp_output()`, which copies the template
and calls `panic()` without one; the keepalive timer uses it too. **As information, no:** the ports are in the PCB and the
rest is constant.

| | How a segment's header is made | In TIME_WAIT |
|---|---|---|
| Net/2 | template in an mbuf | kept until the PCB goes |
| AROSTCP, 2009 to today | the same, reduced to the TCP header; the network header is each family's (`inf_output`) | the same |
| FreeBSD | from the PCB for each segment, `tcpip_fillheaders()`. Its comment: the template was in mbufs, "but we now recopy it out of the tcpcb each time to conserve mbufs". One is made and freed for a keepalive | the ordinary PCB; the compact structure it had for twenty years was given up as "no longer relevant on modern machines" |
| NetBSD | template in an mbuf still | "vestigial" PCB, a compact one, optional; and a shorter MSL for near peers, 2 s on the loopback |

**Two alternatives, evaluated and not implemented**

| | A. Free the template on entering TIME_WAIT | B. No template: header from the PCB |
|---|---|---|
| Change | the two places that enter TIME_WAIT; `tcp_output()` has to make one, or do without, to acknowledge | `tcp_output()`, `tcp_respond()`'s callers, `tcp_template()` and its two callers go |
| Pool | one mbuf less for each PCB in TIME_WAIT | one less for **every** connection, open ones too |
| Risk | the answer in TIME_WAIT needs memory when there may be none; losing it is allowed (the peer repeats its FIN) but `panic()` must not be reachable | touches every segment sent; no allocation, so nothing new can fail |
| Failure removed | none | `connect()` and an accepted connection no longer fail with `ENOBUFS` for want of it |
| Speed | as now | five stores instead of a copy of 20 bytes; to be measured on m68k, no difference expected |
| SMP | under `spl`, as now | the same: the ports do not change while connected. FreeBSD asks for the PCB's lock there |
| IPv4, IPv6 | the same: the template has no address | the same |
| Later | undone by B | nothing in the way of the pool's design |

Both are viable. **B is the simpler one** and what FreeBSD did, for this very reason; A is a half of it with one more state. Neither
corrects AT-P02: it only takes one consumer of small mbufs away. Not to be decided apart from it.

## How the pool is used up

1. Mbufs (256 bytes) and clusters (2 KB) are taken from the system in chunks until together they reach
   `mbconf.maxmem`. A chunk stays what it became, and goes back only when the stack stops.
2. `cunit-net-sendmem` stalls hundreds of writers on purpose. Large writes take clusters: at the limit the pool is
   1632 or 1664 clusters and 2816 or 3072 mbufs, 4046 KB. **That division is then fixed for the life of the stack.**
3. Two interfaces keep 512 clusters and about 1024 mbufs of it with their drivers, 256 reads each. A quarter
   of the memory and a third of the mbufs.
4. Every connection takes an mbuf for its template, until 60 s after its end.

`cunit-net-tcpinfo` then opens some 1200 connections in a minute. Just after it, nine runs of nine:

| Stack | Free mbufs of 3072 | Free clusters of 1632 | PCBs in TIME_WAIT | `tcpinfo` failed, second pass | 1 MB then |
|---|---|---|---|---|---|
| reference | 49 to 210 | **1120** | 1818 to 1979 | 3 of 3 | broken 3 of 3 |
| sum with AT-M06 | 14 to 209 | **1120** | 1819 to 2014 | 1 of 3 | broken 2 of 3 |
| integrated | 110 to 115 | **1120** | 1913 to 1918 | 3 of 3 | broken 3 of 3 |

**2.3 MB of clusters are idle while the stack has no mbuf of 256 bytes**, and nothing turns the one into the other.
When TIME_WAIT ends the mbufs are free again and everything works: no leak.

**Control: which of the conditions is needed?** `tcpinfo` watched, each case in a guest of its own, the least of free mbufs:

| | No interface | Two interfaces |
|---|---|---|
| Alone: the pool may still grow | 361 and 360, passes | 92 and 90 (grew to 2816), passes |
| After `sendmem`: division fixed | 487 and 741, passes | **3 and 3, with 1120 clusters free: fails** |

(reference and integrated stack.) It takes both: a division that no longer moves, and the drivers' share. Neither the number
of connections alone, nor exhaustion before, is enough.

**SMP** (4 CPUs, 2 runs of each stack): the same. Three of the four ended with **1** mbuf free of 3328 and 1088 clusters free;
there `connect()` failed too, and `cunit-net-timers`, next in line, failed both its tests; in the fourth, with 71 free, it passed.
The three are both integrated runs and one of the reference. So the failure of `timers` on SMP in the integrated suite is this
one, not one of timers nor of SMP, and pre-existing.

**Pre-existing**, then, not a regression of any of the corrections: the reference does it each time. The integrated stack stalls
more connections (49 to 51 against 18 or 19) and more often breaks the 4 MB transfer. Its `sendmem` ends in 1.4 s instead of 20 to 40,
so more of its connections are still in TIME_WAIT when `tcpinfo` starts; that this is the whole difference is an inference.

### Accounting, recovery, reuse

- **Accounting** of memory and of mbufs by type is right: the sums agree in every sample. **`m_drops` is not
  counted**: the only place that did has it in a comment. `netstat -m` says "0 requests for memory denied" in the middle of
  an exhaustion. An observability defect, AT-M30.
- **Recovery**: `m_reclaim()` drains the protocols: reassembly queues, and nothing of TIME_WAIT. For clusters it
  is left to the slow timer (#2731). It cannot turn clusters into mbufs.
- **Reuse** inside a type works: what is freed is used again at once.
- **No waiting**: `canwait` is ignored, as its comment says.

## Where the design comes from

| | mbufs | clusters | One exhausts the other? |
|---|---|---|---|
| Net/2 (1991) | from the general allocator, and back to it | their own map, never given back | no: apart |
| AmiTCP, in the 2009 import | chunks of 64, never given back | chunks of 4, never given back | **yes: one limit for both**, 1 MB |
| AROSTCP today | the same, chunks of 256, 4 MB; 64 and 1 MB on m68k | chunks of 32 | yes |
| FreeBSD | a zone with its own limit, raised to at least that of all clusters together | a zone with its own limit | not through the limit |
| NetBSD | a pool without a hard limit, with a low-water mark | a pool with its own limit, and a low-water mark | a reserve for each |

So **not turning clusters back is inherited from BSD; the single limit is not.** It came with AmiTCP, whose mbufs could not come
from a general allocator as cheap and as aligned: `dtom()` needs them at multiples of 256. In Net/2 a pool full of
clusters still left mbufs to be had. The import is as far back as our sources go; AmiTCP's own history was not looked at.

The BSDs' answers rest on a page allocator that takes empty slabs back. AROS has `AllocMem()`: no pages to reclaim on
m68k, and fragmentation that a long-running machine does not lose.

### FreeBSD, as a concrete reference

Read in its present source (`kern_mbuf.c`, `tcp_subr.c`, `tcp_timewait.c`). A reference, not a design to be carried over:

| What it does | What it rests on | Here |
|---|---|---|
| `nmbufs` is never less than all clusters together, so clusters cannot leave the stack without mbufs | a budget by real memory, half of it by default | the relation can be had without the zones: it is the invariant that the pool lacks |
| zones that give empty slabs back, a cache for each CPU | the page allocator, `uma` | nothing alike; `AllocMem()` in chunks |
| asks the protocols to drain when a zone reaches its limit, from a task | kernel threads | exists since #2731 for clusters, by the slow timer |
| a writer sleeps for memory (`M_WAITOK`) | sleeping in the kernel without the stack's lock | the fence and `spl` are held by the caller: AT-P02's hardest part |
| header from the PCB for each segment | nothing | can be done as it is |

## Two fronts

They complete each other and can be decided apart, in this order:

1. **Need fewer mbufs.** The template (B above) takes one from every connection and is the largest consumer in every failure
   measured on failure: 1818 to 2283 of some 3000. The drivers' reads are the next: about 1024 with two interfaces, a fixed cost whatever the traffic.
   Small, local, no decision about the pool in advance.
2. **A pool whose division can move, or does not matter.** The options below. Structural.

**The first alone does not cure the second:** other things use small mbufs, and the reverse, no clusters while mbufs are idle,
is left as it is. Its worth is less pressure, and on m68k 256 bytes for each connection.

**The first front is done, 2026-12-23** (`claude/at-p01-tcp-header`, on the fork; [evidence](evidence/2026-12-23-m25-p01-m21-m28-m29/README.md)): alternative B, the header
filled in from the PCB for each segment, as FreeBSD's `tcpip_fillheaders()`.

| | Before | After |
|---|---|---|
| Header mbufs, 300 connections closed by one side / by both | 300 / 600 | 0 / 0 |
| Free mbufs in the failing sequence, some 2350 in TIME_WAIT | 14 to 210; SMP 1 to 71 | **1772**, one CPU and SMP |
| `tcpinfo` after `sendmem`, one CPU | fails 3 of 3 | passes 3 of 3 |
| `timers`, SMP | fails 2 of 2 | passes 2 of 2 |
| Messages, MB, connections per second | | no difference beyond the runs' own spread |

TCP's semantics stay: ports come from the PCB, which nothing changes while connected; `connect()` and `accept()` lose one way to
fail. **AT-P02 stays as it was:** the division is still fixed after exhaustion, and other loads of small mbufs, or of
clusters, can still meet it. What is gone is the load that met it here. m68k: 256 bytes less for each connection, by the code, not measured.

## Options for AT-P02 and AT-P03: open

| | Idea | For | Against, or not known |
|---|---|---|---|
| 1 | limits apart, as FreeBSD | simple; no exhaustion of one by the other | on m68k's 1 MB a fixed division wastes memory |
| 2 | **hybrid: one budget, with a minimum reserved for each** | keeps the budget; the last mbufs cannot become clusters | what the minimum is, by memory and interfaces |
| 3 | give empty chunks back | memory returns to the system | a count for each chunk; one mbuf in use holds a chunk; fragmentation on m68k |
| 4 | carve clusters into mbufs when these run out | uses what is idle | the way back; alignment; long-lived mbufs pin clusters |

What the choice has to answer: recovery after exhaustion; writers that wait or are told, with `select()` saying the truth (AT-M07's
other half); the pool's lock on SMP; fragmentation; speed; m68k's 1 MB; and a share for acknowledgements and other connections.

**Order that keeps the design free:** no correction of one symptom that fixes a division (a larger default, a
special case for TIME_WAIT). First the measure on m68k, which is missing and is where it weighs most.

## AT-P03 and the send buffer on SMP

`AUTOSIZE` of `tcpinfo` (the send buffer grows during a transfer) fails now and then on SMP: 4 of 6 runs of the reference and 4 of 6 of the integrated
stack, no exhaustion involved. **Pre-existing**, AT-T03. Known from there: with several CPUs the reader keeps up, the
buffer does not fill, and it has no reason to grow. So it is not this failure on one CPU, which only looks the same.
Whether a buffer that does not grow costs throughput is AT-P03's question and was not measured.

# The findings behind it, and what binds the study

Moved here from the roadmap on 2026-12-24, as recorded then. What is open, and in what order, is in the [roadmap](roadmap.md).

## Send path, buffer pool and responsiveness: findings from the WebSockets port, W2 (2026-12-23)

Registered at the owner's request. Registered without authorization to implement; see [Status and order](roadmap.md#the-sequence) for what followed. Owner principle: correct the root cause in the infrastructure, so that workarounds in consumers do not become permanent.

Measured on hosted x86_64 with AROS `d02e9b6ff6`; sources read at the same revision, paths under `workbench/network/stacks/AROSTCP/bsdsocket`. Consumer: aros-websockets `dfc8ae0`, libwebsockets `9710f89f8a`. Final library `e3e31d0`, complete results in the [W2 evidence](https://github.com/JJDSNT/aros-websockets/blob/main/AI_context/research/W2-evidence.md): with the workaround every transfer to 40, 80 and 110 slow readers arrived whole. No big-endian measurement was made.

| ID | Subject | Classification |
|---|---|---|
| AT-M07 | `send()` that takes part of the data and returns `ENOBUFS` | **Defect, reproduced without chance** (2026-12-23, `fault-send:6`): -1 with errno 55 after 146,928 bytes had arrived. [Count corrected](defects.md) |
| AT-P02 | mbuf pool: exhaustion, backpressure, sharing between connections | **Deficiency, reproduced.** Its best correction is open |
| AT-P03 | TCP buffer sizes, the pool and the MSS | **Improvement**; effect measured, mechanism not established |
| AT-P04 | Responsiveness under contention | **Investigation.** The stack's part is not shown |

### AT-M07: `send()` under exhaustion

- **Mechanism.** `sosend()` (`kern/uipc_socket.c`) may pass a write to the protocol in several rounds. If mbufs run out in a later round it returns `ENOBUFS`, although earlier rounds are in the send buffer and will be sent. `sendit()` (`api/amiga_sendrecv.c`) turns an error into a short count only for `ERESTART`, `EINTR` and `EWOULDBLOCK`. The caller cannot know what was taken: trying again may duplicate data, giving up cuts the stream.
- **Trap for the correction.** Adding `ENOBUFS` to that list is not enough. `uioread()` advances `uio_resid` for each mbuf filled, and the chain not yet handed over is freed on error, so the count would include data that was dropped. `api/amiga_fdhooks.c` has the same conversion for writes through the descriptor hook.
- **`M_WAIT` does not wait.** `sosend()` asks with `M_WAIT`; `m_clalloc()` documents that the argument is ignored, and `m_retry()` drains once and gives up. Blocking sockets are therefore exposed too (read, not tested).
- **Not affected:** `ENOBUFS` from `ip_output()` is absorbed in `tcp_output()`, which returns 0.
- **Evidence.** 40 clients that read nothing for 3 s: 24 of 40 downloads cut, 190 `send()` calls with errno 55.
- **Workaround.** Writes of 4 KB with `SO_SNDLOWAT` 4096, so that each is taken whole or refused, and `ENOBUFS` treated as `EWOULDBLOCK` ([`lws-aros-send.c`](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/port/aros/src/lws-aros-send.c), patch 0006).
- **Acceptance.** Under forced exhaustion, at every allocation of a write: a stream socket reports exactly the bytes accepted, or an error only when none was; no byte lost or duplicated, compared by content. A nonblocking socket reports "would block" and becomes writable when memory returns; a blocking one waits, and can be interrupted. Atomic protocols keep all-or-nothing. Also `sendmsg()`, `MSG_OOB`, `MSG_EOF` and the descriptor hook. Coordinate with AT-M04, which touches the same code.

### AT-P02: the mbuf pool

[Study of 2026-12-23](pool-study.md): cause of the stalls, where the design comes from, options. Architecture open.

- **Mechanism.** All connections and the interfaces' receive buffers share one pool, `mbconf.maxmem`: 4 MB by default, 1 MB on m68k (`kern/uipc_mbuf.c`). A TCP socket may hold 128 KB to send and as much received (16 KB on m68k). `sbreserve()` only checks a limit and reserves nothing, so a few dozen stalled connections can take everything. Nothing keeps a share for the others or for acknowledgements, and no writer waits for memory: a socket with room in its buffer still counts as writable, so an event loop spins.
- **Evidence.** With 80 slow clients over TLS and `ENOBUFS` already tolerated: 54 complete, 7 cut, 19 stalled for 60 s. With at most 16 KB for each connection: all of 1080 complete ([slow readers](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/AI_context/research/w2-evidence/slow-readers.txt)).
- **Seen once, not reproduced:** with 110 local clients not reading, one more connection waited about 47 s, in two variants of the library. Nine later runs did not show it. Hypothesis, not a finding.
- **Not a defect: memory kept.** The pool goes back to the system only when the stack stops (`uipc_mbuf.c`), up to its maximum. It does not grow without end. This probably explains the 184 to 250 KB left open in AT-P01.
- **Workaround.** After 8 descriptors in a context, new connections get a smaller send buffer. `poll()` pauses 5 ms after an `ENOBUFS`.
- **Acceptance.** With 40, 80 and 110 stalled readers, with and without TLS, over a network and the loopback, and with the workaround removed: every transfer complete, other connections still served in bounded time, no spinning, no stall after the readers resume. Same on m68k with its 1 MB. No regression in throughput or memory at rest.

### AT-P03: buffer sizes and the MSS

- **Fact.** The loopback MTU is 16 KB when 16 MB or more are free (`net/if_loop.c`), so its MSS is 16332; over Ethernet it is about 1448. The same buffer holds one segment there and eleven here.
- **Measured** with bsdsocket alone, one loopback connection ([loop-sndbuf](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/AI_context/research/w2-evidence/loop-sndbuf.txt)): about 3 MB/s with 16 KB, 6 with 32, 12 with 64, 12.8 with 128. With 8 KB and writes of 16 KB, 155 KB/s with gaps of 55 ms. A reader slower than that sees no difference from 16 KB up.
- **Hypothesis refuted.** Delayed acknowledgements of up to 200 ms for each buffer were suspected at 16 KB. The longest gap was 20 ms.
- **Consequence met.** A 16 KB buffer on the loopback made an upstream libwebsockets test fail in 3 of 6 runs; at least four segments, none of 6.
- **Already there.** `tcp_autobuf_grow()` limits growth by a budget of the pool (`netinet/tcp_subr.c`). The base size of each socket is outside that budget. Extending it to the base size is one option to evaluate, not a decision.
- **Workaround.** The reduced buffer is never below four segments.
- **Acceptance.** Defaults that relate number of connections, pool and MSS, written down with their reasons. An explicit `SO_SNDBUF` or `SO_RCVBUF` keeps its meaning. Loopback throughput is not made worse, and external throughput is measured at 10, 50 and 100 ms of round trip.

### AT-P04: responsiveness under contention

What was seen in W2, by where it belongs:

| Observation | Belongs to |
|---|---|
| Stalls and cut transfers with the pool used up | the stack: AT-M07, AT-P02 |
| One large download held up all other clients, up to 6.6 s on Linux too | libwebsockets upstream (LWS-6), corrected in the port |
| "Pauses" of 2 s every 35 s | test environment: the wall clock of WSL is stepped. AROS' monotonic clock is not |
| Slow readers closed with a 16 KB buffer on the loopback | regression of the port, corrected |
| With 10 guests at once, a slow reader is still closed now and then: 2 of 30 with the stack's own `send()`, 1 of 10 in two variants with the port's | **undetermined**: stack, scheduling of the hosted guest, the test's 5 s limit, or libwebsockets ([runs](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/AI_context/research/w2-evidence/ws-server-examples.txt)) |

- **Acceptance.** The last line is attributed with a measurement: the same test on Linux under equal load, and in the guest the time between data ready and task woken, apart from the time without CPU. The existing netdiag counters come first. If the stack has no part in it, this item closes without a change.

### For all four

- **Genealogy.** Follow the [reference hierarchy](address-inventory.md#architecture-and-reference-hierarchy). Compare `sosend()`, `m_clalloc()`, `m_retry()` and `sbreserve()` in Net/2, the 2009 import and today, to tell what was inherited from what came later; not done yet. Then see how FreeBSD, and NetBSD where useful, wait for memory and report partial writes.
- **Contracts kept.** Task-owned bases and errno, Exec signals and `WaitSelect()`, existing consumers' ABI and error values. A change in when `send()` returns `ENOBUFS` needs an audit of those consumers. Nothing may depend on word size or byte order; qualify on x86_64 and on m68k.
- **Order.** AT-M07 is the first structural front (owner, 2026-12-23): it is contained and concerns integrity. It starts only with a separate authorization, after W2 is accepted. Suggested, not decided: then AT-P02 with AT-P03, which are one design. AT-P04 when its cause is known.
- **After the correction: requalify libwebsockets** and try to remove, one by one, the write splitting, the low-water mark, the pause in `poll()`, the reduced buffers and `lws_aros_set_send_buffer()`. Reproductions: `run-limits.sh` with `slow`, `slows`, `local`, `load` and `loads`, [`loop-sndbuf.c`](https://github.com/JJDSNT/aros-websockets/blob/dfc8ae0/port/tests/loop-sndbuf.c) and `ws-server-examples`. The native shared library (W3) should not freeze that function in its ABI before this is settled.

## Relation to other work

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
