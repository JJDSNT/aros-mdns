# AT-M05 and AT-M02: the interface list sysctl and the public getifaddrs()

Hosted x86_64, 2026-12-23. AT-M05: `claude/at-m05-iflist` `e08509ea48`; AT-M02:
`claude/at-m02-getifaddrs` `132ca22a64`; both on AT-M01's third commit `46c3d1e536`, upstream
`aae1127b75`. AT-M02 does not touch the stack, so one stack served both.

| File | What | Result |
|---|---|---|
| `results.txt` | both tests and `getifa` on the new stack, on the one before (control), on the central pair's, and with none | new: all pass; older: `EOPNOTSUPP`, 0 of 5 and 0 of 2; none: `ENOSYS`; a list in hand is unchanged after the stack ended |
| `bsd-reader.txt` | FreeBSD stable/8's own `getifaddrs()` on our sysctl, beside ours | 11 entries, the same in every field compared |
| `faults.txt` | each `malloc()` failing; the list growing between its size and itself | an errno, NULL, nothing leaked; up to 4 growths are followed, a fifth is `ENOMEM` |
| `smp-load.txt` | 3 boots with the stack on CPU 1 and the tests on CPU 2; 2 more with the tests on 2 or 3 CPUs; 40 s of load with addresses that expire | all pass; no list mixed or short |
| `header-link.txt` | the header from C and C++, x86_64 and m68k; a program with its own pair, each link order | all right, since the functions are weak; before, one order failed |
| `suite.txt` | the whole suite, one CPU | 82 programs, 4 FAIL: `cmsg` and `arpqueue` with one interface (AT-M08, PR 5), `arpqueue` and `nd6limits` (PR 3). The same four as [AT-M01's third commit alone](../2026-12-23-at-m01/suite-3-inventory.txt); no new one |

With the tests on one CPU, list and change took turns strictly (10400 mixed-in lists each time),
which is why the runs on several CPUs were added.

**Limits.** m68k: stack sources, function and tests compile, and the library call's registers were
checked in the generated code; not run. Nothing big-endian ran. The whole suite did not run on SMP.
Rust: simulated in C, no Rust toolchain here. In `smp-load.txt` the public function saw addresses added
and deleted; expiry by the stack's own task was tried through the internal list, the same code.

**Two false alarms, both of the setup:** the first version of the new test left 40 addresses on the old
stack, which made `ifnames` overflow its own array; `racelist load` counts exactly three interfaces and
failed on the control too until it had them.
