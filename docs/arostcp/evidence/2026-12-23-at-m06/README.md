# AT-M06, and the assessments made with it, 2026-12-23

Hosted x86_64. Stacks: `ref`, upstream `d02e9b6ff6`; `m06-a`, `claude/at-m06-ioctl` `6ba58f9a97`; `sum06`, `04f3edfdc5`; `integ`, `8e18e78978`.

| File | What | Shows |
|---|---|---|
| `suite-sum06.txt`, `suite-sum06smp.txt` | the whole suite with AT-M06, one CPU and SMP | 4 and 3 programs fail, all in the inventory |
| `suite-integ.txt`, `suite-integsmp.txt` | the same with the send path's corrections | 1 and 2: `tcpinfo`, `timers`, [explained](../2026-12-23-pool/README.md) |
| `libwebsockets.txt` | that library's own `getifaddrs()` over `ioctl()` | out of memory on `ref`, the list with AT-M06 |
| `native-fionread.txt` | what `FIONREAD` and `SIOCATMARK` write | 8 bytes by `IoctlSocket()`, 4 by `ioctl()`; the same before and after |
| `pairs.txt` | two providers of `getifaddrs()`, three designs (AT-M25) | [analysis](../../at-m02-design.md#one-provider-for-the-pair) |
| `ownership.txt` | who frees what, with and without the guard | refused only where the pair is mixed |
| `index-reuse.txt` | a hook that outlives its interface (AT-M21) | next free number alone: called for another; with a generation: not |
| `nd-table.txt` | retransmission time with index 4 and 24 (AT-M22), MTU (AT-M23) | obeyed, ignored; never applied |
| `ipv6-limits.txt` | solicitations, tables, reassembly, options from the wire (AT-M24, M27, M28, M29) | [assessment](../../ipv6-limits.md); the same on `ref` and `integ` |

The runs of the suites, `libwebsockets.txt`, `pairs.txt` and `nd-table.txt` are from before runs had a verdict. In `native-fionread.txt`
and `ipv6-limits.txt` the verdict is that of the guest, which ran both programs' probes.

`index-reuse.txt` is of two **test** stacks, built with `fault/index-next-free.patch` and `fault/index-serial.patch`.
**Compiled only:** m68k. Not run: big-endian, a real Rust program.
