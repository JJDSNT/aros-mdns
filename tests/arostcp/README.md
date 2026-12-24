# AROSTCP qualification tools

Everything is built and run in the ignored `.work/`; the SDK pair, the reference image and
the SMP layer are only read. Follow `~/aros-sdk/WORKFLOW.md` for the tree and build used.

| Script | Use |
|---|---|
| `build-tests.sh TREE [TEST...]` | CUnit and the `cunit-net-*` tests of an AROS tree, into `.work/bin` |
| `build-stack.sh TREE BUILD OUT [PATCH...]` | the stack and its modules, optionally with test-only patches of `fault/`; TREE is restored |
| `run-guest.sh NAME TIMEOUT STACK TEST[:ARG]...` | one guest; STACK is `ref` or an OUT |
| `run-suite.sh NAME STACK [SHARDS] [TIMEOUT]` | the whole suite in parallel guests, then `summary.sh` |
| `run-ab.sh NAME STACK BOOTS TEST` | control and STACK in turn under the same load, for what fails now and then |
| `run-after.sh NAME STACK FIRST [TEST...]` | each test right after FIRST, in a guest of its own: what FIRST leaves, and what tests take for granted. After `cunit-net-mcastgone`: a reload of the configuration |
| `summary.sh NAME [control.txt]` | the result of a run, read again at any time |
| `build-probe.sh TREE OUT SOURCE.c...` | a probe of this directory, with a note of what it was built from |
| `poolmatrix.sh NAME PART STACK...` | the mbuf pool under the same load on several stacks (AT-P01, AT-P02) |
| `valid.py RUN` | whether a run's conditions were met; `run-guest.sh` calls it and leaves `verdict.txt` |
| `validcheck.sh NAME TREE BIN`, `test_valid.py` | those checks, tested by themselves with positive and negative controls |
| `skipcheck.sh NAME TREE`, `test_summary.py` | the skip convention and the summary, tested by themselves |

`GUEST_NET=1` gives a guest eth0 on a tap in its own network namespace, `GUEST_NET=2` eth1 too.
They are not the same test: with two units of one driver open, taking an interface down does not
put the device offline, and AT-M08 does not show. `run-suite.sh` runs both. `SETTLE=1`
starts the tests while addresses are still being probed. `SMP_LAYER`, `SMP_BOOT`, `RUNON`,
`NET_CPUS` and `TEST_CPUS` run a hosted SMP guest (see the head of `run-guest.sh`).
`INTERFACES="LINES"` adds interfaces to a guest with `GUEST_NET`. A point-to-point one, without a peer:
`sit0 TUNNEL TDST=192.168.166.1 IP6=2001:db8:99::2 PREFIXLEN=64 GW6=2001:db8:99::1 UP`. It brings a
default IPv6 route, which `cunit-net-addr6` does not allow for (AT-T09).

## Conditions of a run

`frozen.sh`: each script here runs itself again from `.work/scripts/ID`, a read-only copy of this directory
named by its contents. An edit does not reach a run that is going on, and `scripts=ID` in the manifest says
what ran; `origin.txt` beside the copy says of which commit.

`run-guest.sh` checks before the start that everything is there, and after it calls `valid.py`. A run directory has:

| File | |
|---|---|
| `manifest.txt` | run ID, pair, stack and tests with their commits and patches, scripts' ID, configuration, checksums of the inputs |
| `sums-before.txt`, `sums-after.txt` | checksums of the inputs, the pair's bootstrap, libraries and stack, and the SMP layer; they must be equal |
| `guest-wrote.txt` | files of the system that the guest changed; none may be of what is tested |
| `upper/out/PROGRAM.start`, `.txt`, `.rc` | that it began, its output, that it returned, with the run's ID |
| `verdict.txt` | the state of each program and of the run |

A **probe** (any program that is not CUnit) includes `work.h` and prints what it needs (`WORK_NEED`), how many
operations each phase is to do (`WORK_PLAN`, `WORK_ATLEAST`), how many it did (`WORK_DONE`), a program it ran and its
return code (`WORK_CHILD`; name it in `ALSO` as well) and `WORK_END`. Without them its run is INVALID. Write
in its head comment what it depends on and what its output shows. An operation that the stack refused is done if
the refusal is what is measured, and not if it was needed to reach the state measured. `TEST` may be
`ALIAS=PROGRAM:ARGUMENT`, to run one program more than once in a guest.

Limits of a probe are not the stack's: `st_oneway()` of `socktest.h` uses `select()`, whose `fd_set` holds
fewer descriptors than a program can have open after `SBTC_DTABLESIZE`. A probe that opened 600 wrote past it and
hung (2026-12-23). It was the probe's fault, no defect of AROSTCP; `poolstat idle` does not use it.

Runs before 2026-12-23 19:00 have no `verdict.txt`. `summary.sh` reads them as before.

## Result and acceptance

`summary.sh` gives each program one state: **PASS** (every test ran whole), **PARTIAL** (some
were skipped), **SKIP** (nothing tested), **FAIL**, or **UNFINISHED** (crashed, hung, never
started), or **INVALID** (the conditions of the run were not met: no result, its tests are not
counted). FAIL goes before any skip, whatever came first, and the skips of a failed test are
still counted. A test that began and did not end is `stopped`: named and planned, neither run nor
passed. A return code counts only if it carries the ID of this very run.

- **A run qualifies** if every guest and program finished and none failed. One UNFINISHED
  program spoils it even without a failed assertion. PARTIAL and SKIP do not, but each reason
  has to be written down with the result.
- **A control** (`ref`) is read with `control.txt`, the tests that have to fail there: EXPECTED if
  they did, NOTREPRODUCED if not (the control then shows nothing), FAIL for any other failure.
- **A skip that is not in `skips.txt` spoils the suite**: a test that could run before does not now, and nobody has
  judged it. Judge it, then list it with its reason; take the line away when the test can run. `SKIPS=` turns the list off.
- **A test that makes no check is a skip**, and so is the old `CU_PASS("... skipping")`: `honest.c`, linked into every test by
  `build-tests.sh`, prints the line; the tests' sources do not change ([AT-T10](../../docs/arostcp/defects.md#at-t10-a-skip-that-counts-as-a-pass)).
- Both stacks must run the same test programs; `manifest.txt` has their checksums.

Writing tests, in the AROS tree (`socktest.h` and the AROSTCP `Readme.md`, Test):

- What the machine lacks: `ST_SKIP("reason")`, or `ST_SKIP_PART()` if some was tested, then
  return. Never a bare `return` or `CU_PASS("skipping")`. What the stack must do is asserted.
- A test that sends from an interface's address waits for it, `st_ready_wait()` (IPv4) or
  `st_ready_wait6()`: they ask for its state, up to 10 s. No fixed delay in its place, and
  none in the scripts: it would hide a stack that does not come back.
- `cunit-net-ifupdown` and `cunit-net-sendmem` run their tests once, on purpose (over a minute;
  all the stack's buffers). The others run them twice. No number is required.

`ifstate.c` shows the state of the interfaces' addresses over time, before and after a program.
`ifbounce.c` is the minimal reproduction of AT-M08; `acd-state.c` shows an address's state
against what `sendto()` returns. Both are plain programs of the SDK's compiler.

`ifdump.c` prints every address with its flags, netmask and other end as the ioctls give them; on a
stack built with `fault/inventory-dump.patch` the stack prints its own list to the log in the same
form, to compare. `routeleft.c` shows which route answers for a prefix before and after its address
is deleted; it needs the include paths of `build-tests.sh`.

## On m68k

```sh
TARGET=m68k tests/arostcp/build-tests.sh <AROS tree>            # into .work/bin-m68k
tests/arostcp/run-m68k.sh NAME 300 ref cunit-net-tcp cunit-net-inet6
```

The central pair's image in Amiberry (68030, 64 MB), with the manifest, checks and judge of `run-guest.sh`. Big-endian and 32 bits are real
there; times are the emulator's and prove nothing. **`GUEST_NET=1`** puts an A2065 board on the tap aros0 of a network namespace of its own
(eth0 192.168.166.2; driver `A2065=FILE`); without it, loopback only, and a test that needs an interface skips. There is no second
interface. At most four to six guests at once, with 900 s and more: with nine, one takes three minutes to start.
Tests of `getifaddrs()` need `NETLIB=DIR` with an m68k `libnet.a`.

## Fault injection (`fault/`)

Reusable for AT-P02 and AT-P03. **The patches are for test builds only**: never commit them
to an AROS branch. `build-stack.sh` applies them for one build and takes them out again.
A program asks for faults through a public port; without it the patched stack behaves
normally, and on a stack without the patch the programs print SKIP.

- `mbuf-fault.patch`, `mbfault.h`: fail mbuf and cluster allocations, from the Nth on, a
  given number of them, of one task or of everybody. `fault-send [0-6]` fails every
  allocation of a write in turn and compares what `send()` said with what arrived, by content.
- `sana-fault.patch`, `sanafault.h`: hold the replies of a SANA-II interface, give them back
  in another order or with `S2ERR_OUTOFSERVICE`, and read the request counters and clusters
  in use. `fault-sana` uses it.
- `autosize-count.patch`, `autosize-count.py`: how often the send buffer's growth was looked at, its
  condition met (growth tried) and the buffer grown (AT-T03, AT-P03). It changes no policy. Its
  table of 64 connections fills up, so only the first of the program's two runs is read.
- `race-point.patch`, `race-point-nospl.patch`, `race-point-upstream.patch`: hold a reader of the address
  lists on one address and say whether the stack freed it meanwhile (AT-M16). `racelist
  conf|lif|names|del` uses them; the second is the negative control (AT-M01 without `spl` in the
  readers), the third for upstream's stack. `racelist load SECONDS` needs no patch.
- `ablation-amitcp-ifup.patch`: the control with the test `SIOCSIFFLAGS` had before
  `23816a56a4`. For `d02e9b6ff6` only.

```sh
T=<AROS tree>; B=<its build>; S=$PWD/.work/stacks
tests/arostcp/build-stack.sh $T $B $S/fault mbuf-fault.patch sana-fault.patch
CC=~/aros-sdk/hosted-x86_64/current/bin/x86_64-aros-gcc
for p in fault-send fault-sana; do
  $CC -O2 -I$T/developer/debug/test/net/socket -I.work/src/cunit-3.5.5/CUnit \
      -Itests/arostcp/fault -o .work/bin/$p tests/arostcp/fault/$p.c -lposixc
done
GUEST_NET=1 tests/arostcp/run-guest.sh sana 250 $S/fault fault-sana
GUEST_NET=1 tests/arostcp/run-guest.sh send6 280 $S/fault fault-send:6
```

A new build with other patches changes `sys/mbuf.h` in BUILD: build once without patches at
the end, so that BUILD holds the plain stack.

## The public getifaddrs() (AT-M02)

`build-tests.sh` links a test that includes `<ifaddrs.h>` with `NETLIB=DIR` (default `.work/at-m25`):
`include/ifaddrs.h` and `lib/libnet.a` of a build, as the central pair has neither.

- `getifa [stop]`: the list and `errno` on whatever stack there is; `stop` ends the stack with the list in
  hand. `NO_STACK=1 run-guest.sh` starts none.
- `getifa-fault`: the function with its `malloc()` failing and the list growing under it.
- `getifa-bsd`: FreeBSD stable/8's own function on this stack's sysctl, beside ours. Its source is
  fetched, not kept here.
- `racelist load` counts exactly lo0, eth0 and eth1: `GUEST_NET=2`, no tunnel, else every list "misses" something.

## Interfaces that go away, and the sysctl's length (AT-M14, AT-M03, AT-M18, AT-M20)

- `lookrace`, on a stack built with `fault/race-lookup.patch`: a task held inside `MiamiIsOnline()` or
  `MiamiOnOffline()` while a reload removes the interface; `[RACE]` on the serial log says whether it went.
- `sysctlnull set|read|both`: `MiamiSysCtl()` without a length, then whether the stack still answers.
- `onoff IFNAME`: what `MiamiOnOffline()` does with 0 and 1 (needs a tunnel, `INTERFACES` with `GUEST_NET=1`).
- `ifnamegone`, linked with `NETLIB`'s `libnet.a`: a removed interface asked by name and by index.
- `lookrace` and `ifnamegone` include `cunit-net-ifgone.c` of the tree: `-I` its directory and link CUnit.
- For the current tests `NETLIB` also needs `include/net/if.h` and `include/clib/miami_protos.h` (AT-M03).

## The index of an interface, and ioctl() (AT-M21 to AT-M23, AT-M06)

- `ifindex mtu N`, `GUEST_NET=2`: eth1 is recreated after N other interfaces, then gets a Router Advertisement
  with an MTU and a retransmission time; prints whether either took effect. N of 15 or more leaves ND's table.
- `ifindex rs`: the Router Solicitations of an interface that nobody answers. `ifindex tables`: whether the
  prefixes of one link use up those of another. `ifindex frag`: IPv6 reassembly below and past its limit of
  64 fragments, and how long until it works again.
- `ifindex wire`, `GUEST_NET=1 HOST="ra-send.py aros0"`: announcements from the host's end of the tap. `HOST` runs a command of this
  directory in the guest's network namespace; its output is `host.log`.
- `ifindex reuse` and `wrap` on a stack with `fault/index-small.patch` (for AT-M21's branch and later): 8 numbers, the generation about to wrap.
- `fragdup`: a fragment that comes twice, one that overlaps, an end beyond 65535 (AT-M32).
- `tcpbench`: messages, megabytes and connections per second over the loopback (AT-P01). Two stacks in turn, several runs, nothing else running.
- `ifindex wrap`, on a stack built with `fault/index-wrap.patch` (counter moved near 65535): what the last
  numbers and the first after them do.
- `ifindex reuse`: a filter hook that outlives its interface, and a new interface with the same number. With
  `fault/index-next-free.patch` (next free of 8 numbers) it matches; with `fault/index-serial.patch` (that and a
  generation in the hook) it must not.
- `fionread`: the size that `FIONREAD` and `SIOCATMARK` write, by `IoctlSocket()` and by `ioctl()`.
- `ifaown`: `getifaddrs()` and who frees what, alone or with `-DOWNGET`, `-DOWNFREE` or both and `-DOWNPAIR`, linked with
  `libnet.a` as it is or with `fault/getifa-guard.patch` (AT-M25).
- `ifindex` includes `cunit-net-ifgone.c`, as `lookrace` does.
- `lwsifa`: libwebsockets' `lib/misc/getifaddrs.c`, not kept here, on this stack. Build it with
  `-DLWS_HAVE_STRUCT_SOCKADDR_SA_LEN`, which its configuration finds, and stand-ins for `libwebsockets.h` and
  `private-lib-core.h` that map `lws_malloc`, `lws_zalloc` and `lws_free`, with a limit of 1 MB and `largest`
  set to the size asked for.

## The mbuf pool (AT-P01, AT-P02)

- `poolstat [SECONDS [STEP]]`: the pool's composition, the PCBs by state, and whether a connection and 1 MB go through.
- `poolstat during C:PROGRAM`: the same, whenever it moves by much, while PROGRAM runs.
- `rtolife [LIMIT]`: how long a connection that gets no answer holds out (AT-M36); asks for nothing newer than `SO_ERROR`, to run on old stacks.
- `pairopen ROUNDS [PAIRS]`: opens connections, many at once, and says at which step one fails (AT-T12).
- `poolstat idle N client|server|both`: N connections closed by one end first or by both; what stays, and for how long.
- `afterclose N`: N connections one after another, then whether new ones work.
