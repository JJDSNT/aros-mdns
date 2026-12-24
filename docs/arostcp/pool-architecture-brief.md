# AT-P02 and AT-P03 together: what the architectural study starts from

2026-12-23. **Input for a study, not a design.** Nothing is implemented and no direction is chosen; the owner decides after seeing the
alternatives with their evidence. Replacing the allocator is **not** assumed: alternatives that keep it are compared on equal terms.
Background, options and what the BSDs do: [pool study](pool-study.md). Raw output: [x86_64](evidence/2026-12-23-pool/README.md),
[m68k](evidence/2026-12-23-m36-m68k/README.md).

## Established by experiment

| | hosted x86_64, 4 MB | m68k, 1 MB |
|---|---|---|
| Who fills it | hundreds of stalled writers | 160 connections with 32 KB buffers fill it in about 3 s |
| Division at the limit, before AT-P01 | 2816 to 3072 mbufs, 1632 to 1664 clusters | 1024 mbufs, 380 clusters |
| The same, with AT-P01 | not measured apart | 768 mbufs, 412 clusters |
| Idle clusters with no mbuf left (16 or fewer free), before | 1120, that is 2.2 MB, 55% | 73 to 192, up to 384 KB, 37% |
| The same, with AT-P01 | not met by the loads tried: 1772 mbufs stay free | 0 to 70, up to 140 KB, 14%. Mostly **both classes run out together** |
| 300 closed connections keep | 300 mbufs before, 0 after | the same; 0 as well when the server closes, or both (567 PCBs in TIME_WAIT then) |
| Memory for 600 open, idle connections | | 170 KB before, 40 KB after |
| Recovery | everything is free again, in both classes | the same: 766 of 768 and 412 of 412 |
| Given back to the system | never | never: 1021 KB stay taken until the stack stops |
| `netstat -m`, "denied" | 0 in the middle of it (AT-M30) | the same |

**What follows, and what does not**

- On m68k, with AT-P01, the fixed division is no longer the main loss. The budget itself is: 160 connections may ask for
  5 MB of a pool of 1 MB. That is AT-P03's side, and why the two are studied together.
- On x86_64 the loss by division was large, and AT-P01 took away the load that showed it, not the mechanism.
- The transfers cut short on m68k were **not** the pool's fault alone: AT-M36, a connection that gave up after 26 s. The pool
  only made the silence. A design must not be credited with curing it.
- No leak was found, on either.

## Constraints

- AROS has no pages to take back on m68k: `AllocMem()`, chunks, and fragmentation that a long-running machine keeps.
- `dtom()` needs mbufs at multiples of 256 bytes.
- The caller of `send()` holds the stack; it cannot sleep for memory as FreeBSD's `M_WAITOK` does.
- The allocator is entered from the drivers' side too; its lock is taken for every packet on SMP.
- Upstream has worked here lately (#2731, reclaiming clusters by the slow timer): evolve with it.
- ABI, errno and `WaitSelect()` as consumers know them; independent of byte order and word size.

## Alternatives to compare

| | Idea | Keeps the allocator |
|---|---|---|
| 0 | as it is, AT-P01 and AT-M30 in, sizes tuned | yes |
| 1 | **admission**: what sockets may hold in all is bounded by the pool, not each socket alone; a reserve for ACKs and control | yes |
| 2 | one budget, with a minimum for each class | yes, its growth rule changes |
| 3 | separate limits, as FreeBSD and NetBSD | mostly |
| 4 | idle clusters carved into mbufs | extended |
| 5 | empty chunks given back to the system | extended |
| 6 | another allocator, by CPU or by zone | no |

They can be combined; 1 with 2 is worth a look first, as 1 is the only one that answers what m68k shows. **A hypothesis, to be tried.**

## Measures each one has to face

The same loads and tools for all, alternative 0 as the control, three runs at least, on x86_64 (one CPU, SMP) and m68k.

| Question | Measure | Tool |
|---|---|---|
| Does one class starve while the other is idle? | the least free of each, at the same moment | `poolstat during` |
| Do others live while some hoard? | a new connection and 1 MB, during and after | `poolstat`, `cunit-net-sendmem` |
| Does everything arrive? | bytes taken against bytes arrived | `cunit-net-sendmem` |
| Does it come back? | free of each class after 70 s; memory given back | `poolstat` |
| What does it cost at rest? | KB after start and with 600 idle connections; code size | `poolstat idle` |
| What does it cost per packet? | time of allocation and release; MB/s; m68k first | **missing: to be written** |
| Contention on SMP? | time waited for the pool's lock, 1 to 4 CPUs | **missing**; `netdiag`'s lock counters may do |
| Fragmentation? | largest free block and number of free blocks after hours of varied load | **missing** |

## Method: how the BSDs got there, not only where they are

Asked by the owner after [AT-M36](defects.md#at-m36-inherited-order-our-regression), which is the case for it. Our #2155 followed FreeBSD's
*present* code and left out one bound in one macro. The reason for that bound is not in the code; it is in its history:

| | Commit | Why |
|---|---|---|
| FreeBSD | `233e8c18e8`, 1996-03-22 | a finer RTT estimate (Brakmo and Peterson): the change that made an old order of operations harmful |
| FreeBSD | `588c92252f`, 1996-06-03 | the first symptom, in the persist state only: good LAN connections dropped |
| NetBSD | `ec14dd70a1`, 1998-03-19 | the minimum as a lower bound "everywhere": 12 retransmissions 1 s apart |
| FreeBSD | `552b7df4c1`, 1998-04-24, PR 6068 | the bound in `TCP_REXMTVAL()`: connections timed out "in 12 seconds" |
| AROSTCP | `23ca058260`, #2155, 2026-11-09 | **the same mistake, ours**: the finer estimate without the bound |

So, for each solution of the pool that is studied:

1. **When it came, and against what**: the commit, its message, the problem report; what was there before and how it failed.
2. **What it silently rests on**: a page allocator, a clock's grain, sleeping in the kernel, the memory of its day. Ask of each if AROS has it, m68k first.
3. **What was tried and given up**, and why; a solution withdrawn is as good a source as one kept.
4. **What had to be corrected afterwards.** Copy the correction with the solution, or say why not.
5. **What was harmless here only because of something we are about to change.** Then test the far end, not only the near one: AT-M36
   passed every test of the first retransmissions.

Where to begin; the reasons are still to be looked up: FreeBSD's mbufs from `malloc()` in Net/2 to a map of their own, to `mballoc`
and to zones, with the limits by class; the compact TIME_WAIT structure that came and went; NetBSD's pools, their low-water marks, and
its reclaiming under pressure. AmiTCP's single limit is where ours departs from BSD, and its own reasons were not found yet.

## Open questions

- What is a fair share when memory is short: by socket, by task, or first come? What do `send()` and `select()` say then (AT-M07's other half)?
- The least that must stay for ACKs, ARP, neighbour discovery and socket options.
- The drivers' reads, about 1024 mbufs and 512 clusters with two interfaces on x86_64: a fixed cost, not measured on m68k.
- Does a send buffer that does not grow on SMP cost throughput (AT-T03's `AUTOSIZE`)?
- Real hardware, and a network with latency: nothing measured.

**Not in the study's way:** AT-M30 (count what is denied) is small and would make every measure easier to read; to be done first.
