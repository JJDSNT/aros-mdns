# AT-M14, AT-M03, AT-M18 and AT-M20: evidence, 2026-12-23

Hosted x86_64, one CPU and SMP (4 CPUs, stack on CPU 1, tests on 0, 2 and 3). Fork only.
Sum: `claude/arostcp-m03-m14-m18-m20`, `9af93c8ae8`, on upstream `aae1127b75` with AT-M01's third commit, AT-M05 and AT-M02.

| Item | Control, without it | With it |
|---|---|---|
| AT-M18 | `MiamiSysCtl()` with a NULL length: bus error in the stack, and another program's `socket()` never returns ([raw](sysctl-null.txt)) | value set; a buffer without a length is `ENOMEM`; `cunit-net-sysctl` 13 of 13 |
| AT-M14, the lock | a reader held inside the call: the reload takes the interface away in 40 to 60 ms ([raw](lookup-race.txt)) | the reload waits, 4.5 to 5 s, until the reader has left |
| AT-M14, identity | the filter hook of the removed sit8 was called 60 times for sit9 (one CPU; on SMP the memory was not used again) ([raw](ifgone.txt)) | never |
| AT-M14, the name | on SMP another CPU saw the caller's name altered in 327,757 of 828 million looks | never, in up to 1.8 thousand million |
| AT-M14, bad names | "lo0x" is lo0; NULL kills the caller in the stack | refused |
| AT-M03 | `SIOCGIFNAME` fails; a successful `if_indextoname()` clears errno | `cunit-net-ifname` 2 of 2; 1 and 3 interfaces; removed index `ENXIO` by every way ([raw](ifname.txt)) |
| AT-M20 | `MiamiOnOffline(name, 1)` takes the interface down, 0 brings it up | as named; `cunit-net-ifgone` 6 of 6 |

**Tools:** `sysctlnull`, `lookrace` with `fault/race-lookup.patch`, `ifnamegone`, `onoff`.
The race patch holds a reader; it is for tests only and is in no commit.

**What the ordinary load does not show.** `cunit-net-ifgone` looks names up during 16 reloads and
passes without the lock too: the window is too small to be hit by chance. The lock's proof is `lookrace`.

**The items together.** The first suite run on the sum failed in `cunit-net-rtiflist`: AT-M05 answered
a NULL length with `EINVAL`, AT-M18 makes it `ENOMEM`. FreeBSD's `userland_sysctl()` and
`sysctl_old_user()` give `ENOMEM`; AT-M05's special case was removed in a commit of its own on the
sum. Whichever of the two is submitted second takes that commit with it.

**Whole suite on `9af93c8ae8`, one CPU:** 84 programs, 77 pass, 3 partial, 4 fail; 502 of 507 tests run
pass ([summary](suite.txt)). The four are those AT-M01's third commit has alone: `cmsg` and `arpqueue` with
one interface (AT-M08, PR 5), `arpqueue` and `nd6limits` (PR 3).

**Compiled:** the seven stack sources changed, for m68k; the headers in either order, C and C++,
x86_64 and m68k; in the AROS build `libnet.a`, the network commands, the DHCP client and the tests.

**Not run:** m68k; anything big-endian; the whole suite on SMP; a real Rust program; libssh, which
declares its own `if_nametoindex()` of the same type and was not built.
