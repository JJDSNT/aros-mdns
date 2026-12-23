# The mbuf pool, 2026-12-23 (AT-P01, AT-P02, AT-P03)

Raw output behind [the study](../../pool-study.md). Hosted x86_64, one CPU unless it says SMP (4 CPUs, stack on one).
Each run has its manifest and verdict; `inputs_sha256` is that of the run's list of checksums, compared before and after.

| Stack | Commit |
|---|---|
| ref | the central pair's, upstream `d02e9b6ff6` |
| sum06 | `claude/arostcp-m03-to-m20`, `04f3edfdc5` |
| integ | `claude/arostcp-integration`, `8e18e78978`. Built again afterwards: the same files, byte for byte |

| File | What | Repeat |
|---|---|---|
| `close.txt` | 300 connections closed by client, server, both | `poolmatrix.sh pm close ref STACK...` |
| `exhaust.txt` | the pool during `sendmem` and 70 s on | `poolmatrix.sh pm exhaust ...` |
| `sequence.txt` | the failing order of the suite, 3 runs of each stack | `poolmatrix.sh pm sequence ...` |
| `sequence-smp.txt` | the same on SMP, 2 runs of ref and integ | with `SMP_LAYER` and the rest |
| `split.txt` | the control: with and without `sendmem`, with and without interfaces | `poolmatrix.sh ps split ...` |
| `afterclose.txt` | **negative result**: 200 and 1300 closed connections alone do no harm | `afterclose N` |
| `autosize-smp.txt` | `tcpinfo` alone on SMP: `AUTOSIZE` fails now and then on both | `run-guest.sh` |
| `inputs.sha256` | programs and stack files of the sequence | - |
| `validcheck.txt` | the tools' own controls, positive and negative | `validcheck.sh` |

**Notes**

- `sequence-smp.txt`: `valid.py` first called these four INVALID, a fault of its own (it did not know the line of `RunOn`). Corrected,
  with a control on SMP added to `validcheck.sh`, and judged again from what the runs had left; nothing was run again.
- **Discarded:** a first set in which the probe's program was not in the guest, so there was no load. It is no evidence of anything
  but a pool at rest and is not kept here. It is why a run without its load is now INVALID.
- **Discarded:** a probe that hung with 600 descriptors, more than `select()`'s `fd_set` holds. The probe's fault, not AROSTCP's.
- `afterclose.txt` and `autosize-smp.txt` are from before the runs had verdicts. Their loads are in their own output.
- `failed` programs of the reference besides `tcpinfo` and `timers` are defects already corrected on the fork, or functions it has not.
- Not measured: m68k, big-endian, real hardware, a network with latency.
