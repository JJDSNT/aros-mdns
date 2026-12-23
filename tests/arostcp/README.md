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
| `skipcheck.sh NAME TREE`, `test_summary.py` | the skip convention and the summary, tested by themselves |

`GUEST_NET=1` gives a guest eth0 on a tap in its own network namespace, `GUEST_NET=2` eth1 too.
They are not the same test: with two units of one driver open, taking an interface down does not
put the device offline, and AT-M08 does not show. `run-suite.sh` runs both. `SETTLE=1`
starts the tests while addresses are still being probed. `SMP_LAYER`, `SMP_BOOT`, `RUNON`,
`NET_CPUS` and `TEST_CPUS` run a hosted SMP guest (see the head of `run-guest.sh`).
`INTERFACES="LINES"` adds interfaces to a guest with `GUEST_NET`. A point-to-point one, without a peer:
`sit0 TUNNEL TDST=192.168.166.1 IP6=2001:db8:99::2 PREFIXLEN=64 GW6=2001:db8:99::1 UP`. It brings a
default IPv6 route, which `cunit-net-addr6` does not allow for (AT-T09).

## Result and acceptance

`summary.sh` gives each program one state: **PASS** (every test ran whole), **PARTIAL** (some
were skipped), **SKIP** (nothing tested), **FAIL**, or **UNFINISHED** (crashed, hung, never
started). FAIL goes before any skip, whatever came first, and the skips of a failed test are
still counted. A test that began and did not end is `stopped`: named and planned, neither run nor
passed. A return code counts only if it carries the ID of this very run.

- **A run qualifies** if every guest and program finished and none failed. One UNFINISHED
  program spoils it even without a failed assertion. PARTIAL and SKIP do not, but each reason
  has to be written down with the result.
- **A control** (`ref`) is read with `control.txt`, the tests that have to fail there: EXPECTED if
  they did, NOTREPRODUCED if not (the control then shows nothing), FAIL for any other failure.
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

`build-tests.sh` links a test that includes `<ifaddrs.h>` with `NETLIB=DIR` (default `.work/at-m02`):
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
