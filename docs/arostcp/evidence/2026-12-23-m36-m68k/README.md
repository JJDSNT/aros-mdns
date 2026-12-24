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

## `diagnosis/`: not evidence of qualification

Runs that are UNFINISHED or INVALID, kept because they led to the cause. No number of theirs is used as a result.

- `sendmem-why.txt`: `cunit-net-sendmem` with what the stack says of each connection (`sendwhy.c`, of `w4-*`). `w3-a`: three
  connections stand still with 654 mbufs and 366 clusters free. `w4-c`: 105 of the drops are of the retransmission limit.
- `pool-unfinished.txt`: the first measures of the pool, stopped by their time limit.
- Not kept: a first set of the older stacks, whose headers had been copied while they were compiled. Built again, headers first and compared.
