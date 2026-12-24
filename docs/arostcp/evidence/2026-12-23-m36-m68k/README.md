# AT-M36, and the pool on m68k, 2026-12-23

Three questions, kept apart. What each run was made of is in its manifest lines; the verdicts are `valid.py`'s.

## 1. Where the early end of a silent connection comes from: `origin.txt`

`rtolife`: the loopback's host route is made to reject, and the connection looked at each second. Hosted x86_64, one CPU, one run each.
The four older stacks are `workbench/network` of their commit, built with today's tree around it and its headers compared; the reference
(`d02e9b6ff6`) has all three pull requests in it and so says nothing of the origin.

| Stack | Gives up after |
|---|---|
| `7a6f9850fa`, the commit right before #2155 | **not within 140 s**; the data then arrived |
| `23ca058260`, #2155 | **27 s** |
| `fa93417c95`, #2194 | 27 s |
| `e0f2b1e9c5`, #2208 | 26 s |
| the reference, `d02e9b6ff6` | 27 s |
| `claude/arostcp-integration-5`, with the correction | **104 s** (RFC 1122, 4.2.3.5: at least 100) |

## 2. The correction: `rtobackoff.txt`

32 s of silence. Before, reference and `arostcp-integration-4`: the connection is gone, its data never arrives. With it, x86_64 and m68k:
it is there, and the data arrives.

## 3. Whether connections recover from exhaustion, m68k: `sendmem.txt`

160 connections fill the pool of 1 MB, four ways of writing, then all is read.

| | Cases with connections lost or stalled |
|---|---|
| without the correction (`integration-3`, `p2-during-m68k-i3`) | 1 of 4: 1 with bytes missing, 7 stalled |
| with it, three runs | **0 of 12** |

The failure came and went without it, so 0 of 12 agrees with the cause and does not prove it by itself; that the drops counted were
those of the retransmission limit (`tcps_timeoutdrop`), with the pool free again meanwhile, is in `diagnosis/`.

**One of the 12 cases failed otherwise:** `m36-mem-c`, 61 of 160 connections made. None lost anything. The test's `sock_wait()` had room for 64
descriptors and was given up to 335 (AT-T12). That this is why the 62nd failed is an **inference**: the same count was not seen again
(with the old `sock_wait()`, 4800 opens on x86_64 and 1920 on m68k, 160 kept open at a time, none failed).

## 4. The pool on m68k: `pool.txt`

The reference and `integration-3`: 300 connections opened, used and closed by the client, then 70 s; and the pool during `cunit-net-sendmem`.
Summed up in the [brief](../../pool-architecture-brief.md).

`arostcp-integration-5`, the other ways to close (`m5s-pool2`, `m5s-pool`; 300 connections, 600 PCBs, mbufs and clusters in use):

| Closed by | In TIME_WAIT right after | mbufs in use, before / after | Left after 60 s |
|---|---|---|---|
| the server | 300 | 72 / 72 | 10 PCBs, those of the probe's own transfers |
| both at once | 567 | 72 / 72 | 9 |

Closed by both, most connections leave **both** ends in TIME_WAIT (simultaneous close, RFC 9293, 3.6), so twice the PCBs for a minute; without
AT-P01 each would hold an mbuf. The pool grew to 225 and 249 KB with the probe's transfers of 1 MB and does not shrink.

## 5. The whole suites

`claude/arostcp-integration-5`, the same 93 programs everywhere. The stack is built from `1fafeed102`; the commits after it change tests only.

| | Programs | Tests | |
|---|---|---|---|
| hosted x86_64, one CPU: `suite-x86_64.txt` | 97 runs of 93: 94 pass, 3 partial | **569 of 569** | |
| hosted x86_64, SMP: `suite-x86_64-smp.txt` | 93 pass, 3 partial, 1 fails | **568 of 569** | `AUTOSIZE`, AT-T03, as before |
| m68k with a network: `suite-m68k.txt` | 83 pass, 7 partial, 3 skip | **519 of 519** run | see below |

- **m68k was not one run.** The first pass was partly INVALID and UNFINISHED; every program of such a guest was run again, and only valid, ended guests
  count. Three tests were corrected on the way (AT-T11, AT-T13), and run again after it. `cunit-net-route6` had failed once before its correction.
- Skipped on m68k: what needs a second interface (`nd6cache`, `mcastgone` and `prefix6if` whole; parts of `bindtodev6`, `mcast6if`, `pktinfo`, `pmtu6`),
  and what is skipped on x86_64 as well (`modlib`, `modstop`, `netconfig`, AT-T05).
- The reference was not run over the same m68k suite with a network: no failure was left to compare.
- Two binaries were built just before their tests were committed (`tests_changes=2`); built again from the commit they are the same, byte for byte.
- It is an emulated 68030, not an Amiga. **Not in this sum:** AT-M13, AT-M16 and the alias prefix ([order](../../../../patches/README.md#order-and-dependencies)).
- The tools' controls pass, those that have to fail included (`validcheck.sh`, `skipcheck.sh`).

## `diagnosis/`: not evidence of qualification

Runs that are UNFINISHED or INVALID, kept because they led to the cause. No number of theirs is used as a result.

- `sendmem-why.txt`: `cunit-net-sendmem` with what the stack says of each connection (`sendwhy.c`, of `w4-*`). `w3-a`: three
  connections stand still with 654 mbufs and 366 clusters free. `w4-c`: 105 of the drops are of the retransmission limit.
- `pool-unfinished.txt`: the first measures of the pool, stopped by their time limit.
- Not kept: a first set of the older stacks, whose headers had been copied while they were compiled. Built again, headers first and compared.
