# AROSTCP defect inventory

Opened 2026-12-23. Goal set by the owner: a regression suite that passes entirely and
reproducibly; no failure is dismissed as pre-existing. Three kinds are kept apart: defects of
the stack, defects of the tests, and legitimate protocol behaviour that looks like a failure.

Corrections are on `claude/arostcp-send-iovec` (from `d02e9b6ff6`, tip `45f9defe00`), on the
owner's fork. **None is upstream.** [Evidence](evidence/2026-12-23-send-ifupdown/README.md);
[how to repeat it](../../tests/arostcp/README.md).

## Defects of the stack

| ID | Defect | Severity | mbuf pool | State |
|---|---|---|---|---|
| AT-M04 | `sendmsg()`/`recvmsg()` change the caller's `iovec` | Medium: wrong data on reuse of the vector | no | corrected, `816a6bd7fa` |
| AT-M07 | `send()` returns `ENOBUFS` after data was taken | High: data duplicated or lost by the caller | exhaustion triggers it | count corrected, `3a19293b0e`; waiting for memory stays in AT-P02 |
| AT-M08 | Interface taken down and up at once stays offline | High: no network until a slower down/up | no | corrected, `45f9defe00` |
| AT-M09 | TCP out of mbufs ends a stream early, or stops | High: truncation with a normal EOF | exhaustion triggers it | corrected, `e79cba0ceb` |
| AT-M11 | With two units of one driver open, an interface taken down does not put its unit offline | Low; read in the source, effect on hardware not measured | no | **open**, not corrected: the count is the device's, not the unit's |
| AT-M10 | Late SANA-II replies act on an interface's new state | Medium; depends on the driver | no | corrected, `45f9defe00` |

| AT-M12 | A reload of the configuration takes the IPv6 link-local address of an interface that did not change out of use for about 1.7 s | Low to medium: `bind()` gives `EADDRNOTAVAIL`, what is sent from it is lost; ends by itself | no | **open**, not corrected; the same on the control |
| AT-M13 | `SIOCGIFCONF` writes past the end of the caller's buffer when the list does not fit: 28 of 610 buffer sizes, up to 543 bytes; 188 return a length that is not the entries'. **Reproduced** by a program, without any change to the stack | **High: memory corruption** in any program with many addresses for its buffer | no | corrected, `b090a1e7db`, [evidence](evidence/2026-12-23-at-m01/README.md) **Not in the integrated stack**, noticed 2026-12-23 when the patches were gathered: only on `claude/at-m01-2-ifconf` and `claude/arostcp-at-m01`; nor is the alias prefix (`at-m01-1-prefix6`). To be brought in first thing in the next sum |
| AT-M16 | `SIOCGIFCONF` and `SIOCGLIFADDR` read the address lists without `spl`; the stack's task frees an address that expires under them, and the program can die of a bus error in `ifconf()`. **Reproduced each time with the reader held on the address** by a test-only patch, on one CPU and SMP; not seen in 40 s of load without it | Medium: rare, but a crash inside the stack; needs autoconfigured IPv6 addresses that expire | no | corrected: `b090a1e7db` (the first), `46c3d1e536` (the second), [evidence](evidence/2026-12-23-at-m01/race.txt) |
| AT-M14 | `if_nametoindex()`, `MiamiIsOnline()`, `MiamiOnOffline()` and `MiamiPFAddHook()` looked an interface up without the API lock; the filter hook kept the pointer and was called for the next interface at that address; `ifunit()` changed the caller's name meanwhile; NULL killed the caller. **All reproduced**, [evidence](evidence/2026-12-23-at-m14-m03-m18-m20/README.md) | Medium | no | corrected on the fork, `27e354fd3b` |
| AT-M15 | `bpf_ioctl(SIOCGIFADDR)` and `QueryInterfaceTagList()` (address tags) read `if_addrlist` with no lock: an IPv4 address deleted by another program meanwhile is read after it is freed  Also without the lock, found with AT-M14: `bpf_setif()` and `pkt_bpf_write()` (interfaces), the panel's `gui_async_op()` and its lists, `run_dhcp()` | Medium to low; **static analysis**, not reproduced | no | **open**: API lock and `spl` around both, [contract](address-inventory.md#locks) |
| AT-M17 | The routing socket's `RTM_NEWADDR`/`RTM_DELADDR` have the address before the netmask (`rts_newaddrmsg()`). The BSDs put them in the order of the `RTAX_` numbers, netmask first, and a program that reads them so takes one for the other | Medium for a program from a BSD that follows address changes; **static analysis**, not reproduced | no | **open**; the sysctl's messages (AT-M05) are in the right order |
| AT-M18 | `MiamiSysCtl()` with a NULL length, as BSD programs set a value without reading the old one, wrote to address 0 with the API lock held. **Reproduced**: the program dies and the whole stack stops for everyone, [evidence](evidence/2026-12-23-at-m14-m03-m18-m20/README.md) | **High**: any program can, and it is correct BSD use; no memory altered | no | corrected on the fork, `b18c14b389` |
| AT-M19 | `<net/if.h>` needs `<sys/types.h>` before it: alone it does not compile. **Reproduced**, x86_64 and m68k; the suspicion AROS-NET-5 of aros-websockets | Low | no | **open** |
| AT-M20 | `MiamiOnOffline()` did the opposite: online TRUE took the interface down, FALSE brought it up, since the import of 2009. **Reproduced**, [evidence](evidence/2026-12-23-at-m14-m03-m18-m20/README.md) | Medium: loses the network for a program that asks for it | no | corrected on the fork, `46d7c5a131` |
| AT-M06 | `ioctl()` on a socket answered `EINVAL` to all but two requests; libwebsockets' `getifaddrs()` then doubles its buffer until there is no memory. **Reproduced** with that function, [evidence](evidence/2026-12-23-at-m06/README.md) | Medium: portable programs cannot list interfaces | no | corrected on the fork, `6ba58f9a97` |
| AT-M06, found with it | `IoctlSocket()` without its argument went on with NULL and died in the stack, the API's lock held. **Reproduced** | High: stops the network for everyone, but only a wrong program does it | no | corrected, same commit |
| AT-M21 | After 65,535 interfaces created in one run an interface gets index 0, and the next ones numbers in use. **Reproduced** with the counter moved near its end; a filter hook that outlives its interface then acts on another, reproduced too. [Analysis](address-inventory.md#the-index-as-an-identity-what-16-bits-guarantee) | Low: hours of deliberate reloads | no | corrected on the fork, `claude/at-m21-ifindex`: the next free number up to 32767, and a private generation for the filter hooks |
| AT-M22 | Neighbour Discovery keeps its state in a table of 16 by interface index. An interface with a higher one, after 15 or so reloads that recreate it, ignores what a router announces. **Reproduced**: with 4 s between tries announced, an absent neighbour is given up after 12.3 s with index 4 and after 3.1 s with index 24. [Assessment](ipv6-limits.md) | Medium: reachable in ordinary use; IPv6 goes on with defaults | no | corrected on the fork, `claude/at-m22-ndstate`: the state is allocated when the interface comes up and found by the interface. [Evidence](evidence/2026-12-23-m22-m27-m23-m24/README.md) |
| AT-M23 | The MTU of a Router Advertisement is stored and never applied: `nd6_setmtu()` has no caller. **Reproduced**: 1400 announced, the interface stays at 1500. Calling it is not the correction: it would change IPv4's MTU too. [Assessment](ipv6-limits.md) | Medium: on a link with a smaller MTU IPv6 depends on Packet Too Big messages, which a link's own hosts do not send | no | corrected on the fork, `claude/at-m23-linkmtu` (on AT-M22): IPv6's own MTU of a link, for what it sends and for TCP's segments; the interface's stays. [Evidence](evidence/2026-12-23-m22-m27-m23-m24/README.md) |
| AT-M24 | The code that repeats a Router Solicitation never runs, as `rtr_soliciting` is never set. **Reproduced**: exactly one, not up to three at 4 s each (RFC 4861, 6.3.7). The "1 to 3" written here before was wrong: the count took in those of the host at the other end of the tap. [Assessment](ipv6-limits.md) | Low to medium: a lost packet may leave IPv6 waiting for the router's periodic announcement | no | corrected on the fork, `claude/at-m24-solicit` (on AT-M22): three, 4 s apart, until a default router answers. [Evidence](evidence/2026-12-23-m22-m27-m23-m24/README.md) |
| AT-M25 | `getifaddrs()` of `libnet.a` and `freeifaddrs()` of another library in one program, by the order of the link. **Reproduced** with a stand-in, [analysis](at-m02-design.md#one-provider-for-the-pair) | Low probability, high consequence: memory corrupted | no | guard on the fork, `claude/at-m25-getifaddrs-guard`. **Not fully qualified before a real Rust program has run** |
| AT-M26 | On a 64-bit big-endian target `FIONREAD` by `IoctlSocket()` would come out multiplied by 2^32, and `FIONBIO` with a `long` would read 0: the stack uses the first 4 bytes of a `long`. **Static analysis**, [analysis](at-m06-design.md#native-api-who-uses-fionread-and-siocatmark-and-with-what) | None on known targets; m68k is not affected | no | **open**, with AT-E01 |
| AT-M27 | The tables of prefixes (16), default routers (8) and routes from routers (32) are one for all interfaces, and a new entry is refused in silence. **Reproduced**: with 16 prefixes on eth1, eth0 gets no address from its router; the same with 32 routes and with 8 routers. [Assessment](ipv6-limits.md) | Medium: one link takes IPv6 away from another; any host on it can | no | corrected on the fork, `claude/at-m27-perlink`, independent: the limits are each interface's, and what finds no place is counted and logged, once a minute at most. [Evidence](evidence/2026-12-23-m22-m27-m23-m24/README.md) |
| AT-M28 | IPv6 reassembly stops for the whole system at 64 fragments held, before old ones are considered. **Reproduced**: 65 orphans, and no fragmented datagram arrives for 20 to 25 s; then all is well, 20 of 20. [Assessment](ipv6-limits.md) | Medium: 65 small packets every half minute keep it stopped | no | corrected on the fork, `claude/at-m28-reassembly`: the oldest that wait are given up, the limit stays 64 |
| AT-M29 | Of a Router Advertisement only the options in the first mbuf are read. **Reproduced** with frames from the wire: 4 of 20 prefixes, 3 of 3. [Assessment](ipv6-limits.md) | Low to medium: prefixes, routes or DNS servers of a long announcement are lost in silence | no | corrected on the fork, `claude/at-m29-ndoptions`, with AT-M31 |
| AT-M30 | `netstat -m` always shows 0 requests denied: `m_drops` is never counted, its only line is a comment. **Reproduced** during exhaustion | Low: hides what one looks for | observes it | **open**, with AT-P02 |
| AT-M31 | Two more with AT-M29's cause. The options of a Neighbor Solicitation or Advertisement were read to the end of the message from the first mbuf only, so **beyond it, in memory that is not the message's**. A Redirect of more than an mbuf's data was dropped, as `m_pullup()` does not do that much; routers put the redirected packet into it. **Reproduced**: 0 of 10 solicitations with 200 bytes of options answered, a Redirect of 1 KB ignored. What the read beyond can cause besides was not tried. [Evidence](evidence/2026-12-23-m25-p01-m21-m28-m29/README.md) | High: any host on the link can cause the read; Redirects of larger packets never work | no | corrected on the fork with AT-M29 |
| AT-M32 | IPv6 reassembly: a fragment that comes twice, as networks do now and then, and the datagram never arrives. **Reproduced**: 3 fragments, one of them twice. By reading: overlapping fragments keep the queue for 30 s instead of ending it (RFC 8200, 4.5), and nothing checks that the end is within 65535 bytes; such a one did not arrive. [Evidence](evidence/2026-12-23-m25-p01-m21-m28-m29/README.md) | Medium: loss under duplication, until the sender tries again with another number | no | corrected on the fork, `claude/at-m32-fragdup`, on AT-M28: the second is dropped; those at odds end the datagram. [Evidence](evidence/2026-12-23-m32-m35/README.md) |
| AT-M33 | The hop limit a router announces on one link becomes everyone's (`ip6_defhlim`), and the one kept for the interface is not read; the Reachable Time announced is kept and a constant used. **Reproduced**: 33 announced on eth0 is the hop limit to ::1. [Assessment](ipv6-limits.md) | Low | no | corrected on the fork, `claude/at-m33-linkparams`, on AT-M22. [Evidence](evidence/2026-12-23-m32-m35/README.md) |
| AT-M34 | An interface that comes back after its device was offline does not ask for routers again: it has its link-local address already, and only a finished detection asks (RFC 4861, 6.3.7: also when it is initialized again after a failure). The network may be another one. **Reproduced**: down and up, 0 solicitations. | Low to medium: until the next periodic announcement | no | corrected on the fork, `claude/at-m34-resolicit`, on AT-M24. [Evidence](evidence/2026-12-23-m32-m35/README.md) |
| AT-M35 | IPv6 reassembly with a header in front of the Fragment header (Hop-by-Hop Options): the whole datagram's protocol was written into the IPv6 header, so that the header in front was read as UDP or TCP; and the length in front was taken from whichever fragment came first. **Reproduced**: such a datagram never arrives. Found by reading for AT-M32 | Low: few send such | no | corrected on the fork, `claude/at-m35-reasshdr`, on AT-M32. [Evidence](evidence/2026-12-23-m32-m35/README.md) |
| AT-M36 | **A TCP connection without an answer gives up after 26 s, not 100** (RFC 1122, 4.2.3.5): the timeout was doubled from the measured value, some 50 ms on a near network, and only the product raised to the minimum of 200 ms. **Reproduced**, without the pool: 32 s of silence and the connection is gone. **A regression of ours, #2155**, [on an inherited weakness that did no harm](#at-m36-inherited-order-our-regression). Found as the cause of `cunit-net-sendmem`'s lost connections on m68k | **High**: any near connection, half a minute of outage; the peer may wait for good | exhaustion can be the silence; it is not the cause | corrected on the fork, `claude/at-m36-rtobackoff`: the minimum before the doubling, as FreeBSD and NetBSD. 104 s. [Evidence](evidence/2026-12-23-m36-m68k/README.md) |
| AT-P01, AT-P02 | With the pool at its maximum the stack runs out of mbufs of 256 bytes while 2.3 MB of clusters are idle. **Reproduced** in 9 runs of 9, the reference included. [Study](pool-study.md) | High under load: connections stall, transfers break, until TIME_WAIT ends; recovers by itself | **the pool itself** | **P01 corrected** on the fork, `claude/at-p01-tcp-header`; P02 **open**, cause known, no architecture chosen |

### AT-M12: IPv6 after a reload

`NCMD_RELOAD` sets the interfaces up again. For IPv4 the stack remembers the addresses that were
in use and does not probe them again (`arp_dad_reload()`, `net/sana2arp.c`). IPv6 has nothing
like it: `nd6_dad_start()` runs for every link-local address, eth0's too when only eth1 changed.
Seen with `ifstate` before and after `cunit-net-mcastgone`, the same on both stacks. What is
left after that is as it should be: the addresses are ready after 1.7 s (IPv6) and about 5 s
(IPv4 of eth1, which is new), eth1 has a new index, and the routing table is what it was. RFC
4862 asks for detection when an address is assigned; whether a reload has to count as that is
the question for the correction. Found by the qualification, not part of this step.

### AT-M08: down and up at once

- **Reproduction**, independent of `cmsg`: `ifbounce`, or `cunit-net-ifupdown`. On the control
  16 of 16 cycles with 0 ticks between the two requests fail, idle and with traffic; none of
  70 with 1 to 50 ticks. First seen as `cunit-net-cmsg` failing (`ENETDOWN`) after `cunit-net-addr6`.
- **Cause.** `SIOCSIFFLAGS` called `sana_up()` only if no read was with the driver. Reads that
  `sana_down()` aborts count until `sana_poll()` has seen their replies, so `S2_ONLINE` was
  never sent. `IFF_UP` was set all the same, the reads went back to an offline device, failed,
  and the interface went down.
- **Origin.** Not AmiTCP: the 2009 import tests `IFF_UP`. `23816a56a4` (2026-03-01) replaced
  that with `ss_ip.sent == 0`, for DHCP's early `IFF_UP`; `64d00bf2da` made it
  `sana_reading()`. The control with the old test back passes every cycle. That shows the
  cause; builds of the historical revisions and a bisect were not made.
- **Earlier work.** #2806 handles the same window for the carrier event request only, and says
  its path was checked in code only. #2717 (reads lost for want of memory), #2067 (life of the
  event request), #2258 (`tap.device` events) and #2299 (IPv6 link-local; its test is what
  exposed this) neither cause nor cover it.
- **Scope.** The generic stack. The error is in the test before any driver is called. Run with
  `tap.device` only; no other driver was run.
- **Condition.** Shows only when the interface is the one user of its device. `sana_down()` sends
  `S2_OFFLINE` only if `lib_OpenCnt == 1`, and that counts every unit: with eth1 on the same
  driver the control passes all cycles. Tests that take an interface down need a guest with one
  interface; `run-suite.sh` has both. See AT-M11.
- **State of the interface.** `IFF_UP` is the administrative flag, set even if `S2_ONLINE` was
  not sent. `IFF_DRV_RUNNING` says the device is configured and stays set through down/up.
  Neither says the device is online, which is what `SSF_ONLINE` now does. Addresses are kept
  and are not probed again after a down/up; RFC 5227 has no part in this defect.

### AT-M10: late replies

Audit of the requests' life (sent, aborted, replied, counted, sent again):

- A read that comes back with `S2ERR_OUTOFSERVICE` after the interface is up again took it
  down: with `fault-sana`, once for each of 260 reads. Several drivers in the tree use that
  error for a unit that is offline; which of them give it to reads pending at `S2_OFFLINE` was
  not established driver by driver. In AmiTCP's code too.
- An `ONLINE` event answered before `SIOCSIFFLAGS` took the interface down still ran
  `sana_restore()`. In AmiTCP's code too.
- Correction: requests carry the interface's generation; an older reply only gives its request
  back. The outcome does not depend on the order: replies before, after and half before the up,
  oldest or last first, both errors. At rest, reads sent equal reads wanted, sent plus idle
  equal all requests, and clusters in use are those of the start: nothing duplicated or leaked.
- Buffers: a read's cluster is freed or given to the new read by `ioip_alloc_mbuf()`; no
  change was needed.
- **SMP, reproduced without chance.** With the stack on another CPU than the program, the control
  passes `cunit-net-ifupdown`: the stack takes the replies while the program is between its two
  requests, and the window closes. That run shows nothing about the correction. Two others do:
  `fault-sana`, which holds the replies past the second request, fails on the control in 18 of its
  34 cases with stack and program on CPUs 1 and 2; and with both on one CPU `cunit-net-ifupdown`
  fails there as on UP. The corrected stack passes both. The injection is in test builds only.
- SMP: replies are taken and handled under the spl semaphore, as is `SIOCSIFFLAGS`; the
  generation is written and read only there. Passed with the stack and the test on different CPUs.

### AT-M09: TCP without mbufs

`tcp_output()` turned a failed `m_copy()` into an empty segment, and could send the FIN without
the data before it: 146,928 bytes accepted, 130,656 delivered, then a normal end. It also could
return with no timer running, so nothing sent the rest. `fault-send:5` shows the truncation
each time. The stall was seen under real pressure only (`cunit-net-sendmem`).
AT-M07 without this correction made stalls more frequent, so the order of the commits matters.

## Qualification, 2026-12-23

Hosted x86_64, both stacks with the same test programs; the stack built from the branch's tip is
byte for byte the one that ran. No binary here has fault injection or counters, but the
`fault-*` rows, which say so. [Acceptance rule](../../tests/arostcp/README.md#result-and-acceptance).

| Run | Corrected | Control `d02e9b6ff6` |
|---|---|---|
| Suite, one CPU: 80 programs, 4 of them again with one interface | **passed**: 81 PASS, 3 PARTIAL; 511 tests run, 0 failed | as it should: 5 programs EXPECTED, no other failure |
| Each program after a reload of the configuration (66 guests, 132 program runs) | **passed**: 132 PASS | as it should: `iovec` EXPECTED, 131 PASS |
| `fault-sana`, `fault-send:5`, `fault-send:6` | passed | all three show their defect |
| Suite, SMP, stack on CPU 1, tests on CPU 2 | **not passed**: 80 PASS, 3 PARTIAL, 1 FAIL (`tcpinfo`, AT-T03, as often on the control) | one interface: AT-M08 not reproduced there, see AT-M08 |
| `fault-sana`, SMP, two CPUs | passed | shows AT-M08 and AT-M10 |
| `cunit-net-ifupdown`, SMP, one CPU for both | passed | shows AT-M08 |

The SMP suite ran before `modlib` and `netconfig` got their last SKIP lines; nothing else differs.
The four return codes other than 0 of earlier runs (5, 5, 10, 10) were the controls of
`fault-sana` and `fault-send` saying that they found the defect.

### What is left out

12 checks in 3 programs, the same on both stacks:

| Program | Not made | Why |
|---|---|---|
| `modlib`, 1 part of a test | a module that is part of the stack program is refused for unloading | this build has none |
| `modstop`, 8 tests | for `inet` and for `inet6`: stop and start; unload and load; ten cycles of each without losing memory | other programs of the guest hold sockets (4 and 1 users) |
| `netconfig`, 3 tests | a reload reads `db/netdb` and drops the reader; it is refused without the reader; ten reloads leave memory as it was | no `ENV:AROSTCP/db/netdb` in the guest |

## AT-M36: inherited order, our regression

Asked by the owner: what is history, what is an inherited weakness, and what is ours.

**1. The order is inherited.** Twelve retransmissions, each time the timeout times `tcp_backoff[]`, then `TCPT_RANGESET()`:

| | How the timeout is made | Least it can be |
|---|---|---|
| 4.2BSD (1983) | bounded first, then multiplied, and bounded again | 1 s before the backoff |
| 4.3BSD (1986, `tcp_timer.c` 7.1) | multiplied first, **bounded only after**. No reason given that we found | - |
| 4.3BSD-Reno, Net/2, 4.4BSD (1990 to 1995) | the same, with `TCP_REXMTVAL()` | `t_rttmin`, 2 ticks of 500 ms, after the backoff |
| AROSTCP, import of 2009 (`25a943599a`), until #2153 | the same, line for line | the same |

**2. There it did no harm.** Time was counted in ticks of 500 ms, and van Jacobson's estimate, with its bias, rests at 3 ticks, never
under the minimum of 2: bounding before or after gives the same. NetBSD's commit says so ("the old Van Jacobson RTO code would return a
minimum of 3"), and #2155's own text had measured "3 to 5 ticks" here. **By experiment:** the commit before #2155 holds out for more than 140 s.
A weakness that needs somebody to change the estimate, then, and not a defect to be seen.

**3. The BSDs met the same defect, in the same way, 28 years ago.** A finer estimate, and the order that had been harmless:

| | Commit | What it says |
|---|---|---|
| FreeBSD, the cause | [`233e8c18e8`](https://github.com/freebsd/freebsd-src/commit/233e8c18e86b368bf2ce830e320342d4d7be4464), 1996-03-22, Wollman | the estimate after Brakmo and Peterson, "Performance Problems in BSD4.4 TCP" |
| FreeBSD, in part | [`588c92252f`](https://github.com/freebsd/freebsd-src/commit/588c92252f44), 1996-06-03, Polstra | persist state only: "caused perfectly good connections to be dropped [...] over a LAN, where [...] `TCP_REXMTVAL(tp)` returned 0" |
| NetBSD | [`ec14dd70a1`](https://github.com/NetBSD/src/commit/ec14dd70a1676e7e6272c03ecf0aa04a70b80ac3), 1998-03-19, kml | "ensures that `t_rttmin` is used everywhere as a lower bound"; before, "12 retransmissions, each 1 second apart" |
| FreeBSD | [`552b7df4c1`](https://github.com/freebsd/freebsd-src/commit/552b7df4c150cdd39d72efbb07b8766bba57174a), 1998-04-24, Greenman, PR 6068 | "TCP connections could time out extremely quickly (in 12 seconds)"; the bound goes into `TCP_REXMTVAL()` |

**4. The behaviour is ours.** [#2155](https://github.com/aros-development-team/AROS/pull/2155) (`23ca058260`, 2026-11-09) went to milliseconds, as
FreeBSD, with FreeBSD's minimum of 200 ms and a formula of its own that goes down to 50 ms (`TCP_FASTHZ_MS`), but
**without the bound that FreeBSD has in the same macro**: its comment says "the caller bounds it", which is right for the first timeout
and wrong for those after it. **By experiment:** 27 s from that commit on. #2194 and #2208 touch the timers and change nothing of
this: 27 and 26 s. The change itself stays right: it brought recovery from a loss down from over 1 s to 0.2 s.

**Responsibility, stated plainly: this regression is ours.** Pull request #2155, written by us, introduced it, and it has been upstream since
2026-11-09. The order of the operations is history, from 4.3BSD in 1986; it was a weakness and not a fault as long as the estimate could
not fall below the minimum. We removed that condition, took FreeBSD's minimum and not the bound FreeBSD had learned to need, and did not test for it. The correction is FreeBSD's. Its upstream PR waits for the owner, and is worth being early among them.

**What we take from it:** a test of the timers has to go to the *end* of a connection. Those of #2155 measured the first retransmissions, which were right.

## Defects of the tests

| ID | Defect | State |
|---|---|---|
| AT-T01 | `cunit-net-arpqueue` ran while its address was being probed, and its fragment test then passed without testing | corrected, `d7f228efc3`: `st_ready_wait()` asks `SIOCGIFAFLAG_IN`; the skip is printed |
| AT-T02 | `cunit-net-cmsg` depended on `cunit-net-addr6` leaving the interface up | resolved by AT-M08; the test had been right to fail |
| AT-T03 | `cunit-net-tcpinfo`, autosizing, fails now and then on SMP: it needs the sender to outrun the stack | **open**, low, explained: a precondition of the test that is not always there, [see below](#at-t03-the-send-buffer-does-not-grow). Not a regression and not a failure of the growth |
| AT-T04 | Tests left out for lack of a second interface | corrected in `run-guest.sh` (eth1) |
| AT-T06 | Tests that send from the IPv6 link-local address took for granted that it was ready. After the start, or right after `cunit-net-mcastgone` (its reload starts detection again), 17 programs failed or skipped: `nd6limits`, `ndqueue6` and the 15 named in the commit. **Not a regression:** `ndqueue6` failed in 5 of 24 runs on the control and 5 of 24 on the corrected stack; `prefix6if` failed every time on both | corrected, `d7f228efc3`: each waits with `st_ready_wait6()`, which asks `SIOCGIFAFLAG_IN6` every 100 ms, for 10 s at most, and prints what is missing. `ndqueue6` then 0 of 48. `run-after.sh` repeats the sweep |
| AT-T07 | 79 `CU_PASS("... skipping")` and 12 other places left a test without a line in the log | corrected, `c93b89540f`: `ST_SKIP()`, `ST_SKIP_PART()`; a 92nd place is in `cunit-net-ifupdown`, which comes with AT-M08 |
| AT-T08 | `cunit-net-scope6` reads without a time limit: if the datagram does not come, it hangs instead of failing | **open**, low: does not happen once the address is ready; `summary.sh` reports it as UNFINISHED |
| AT-T09 | `cunit-net-addr6` takes any route to a destination for the prefix's own: `has_route()` looks only at whether `RTM_GET` was answered. With a default route (here a 6in4 tunnel's `::/0`) its two deletion tests fail, 2 of 2 times on both stacks. **The stack is right:** `routeleft` shows the prefix's /64 gone and `::/0` answering ([output](evidence/2026-12-23-at-m01/routeleft.txt)) | **open**, low, the test's alone: it should compare the destination and netmask of the answer. Does not show in the suite, which has no default IPv6 route |
| AT-T10 | **A false pass.** A new test of `cunit-net-redirect6` wrote 8 bytes past a buffer, which set `ready` to 0; the next one then skipped by its old `CU_PASS("... skipping")` and was counted as passed, on the corrected stack and on the reference. Found by hand 2026-12-23, reading the output, and corrected; the runs of that form are not counted | the case is corrected, and the class is guarded against, [see below](#at-t10-a-skip-that-counts-as-a-pass) |
| AT-T11 | **Two tests sized for a large machine**, seen on m68k with the reference and our stack alike. `cunit-net-tcpinfo` sent 326640 bytes from a buffer of 28960 (it read past it on every machine) in one task, which on m68k waited for itself for good; `cunit-net-udpio` asks for a receive buffer of 64 KB, which m68k's limit rightly refuses | corrected on the fork, `claude/at-t11-tcpinfo-acks`; both pass on hosted x86_64 and m68k |
| AT-T12 | `sock_wait()` of `socktest.h` has an `fd_set` of 64 descriptors; `cunit-net-sendmem` has over 300 open. A bit was written beside it, and what the stack held there was waited for. Seen on m68k: once, 61 of 160 connections made; that this was the reason is an inference | corrected on the fork, `claude/at-t12-sockwait`: 1024, more is refused |
| AT-T13 | **Three more tests not made for a slow machine or another guest**, first run on m68k with a network 2026-12-23. `cunit-net-route6` gave a new address 3 s to pass duplicate address detection, and failed once in one of two passes; it asks the stack now (1.1 to 2.0 s there, no failure in six runs). `cunit-net-getifaddrs` had 100 rounds of 80 changes with four tasks listing, over ten minutes on m68k; it stops after 20 s and says how many it made. `cunit-net-ndstate6` looks for `eth1` unless told: with one board it skipped all of itself, and passes with `eth0`. That the first was the wait's length is an inference from the repeats | corrected on the fork, in `claude/arostcp-integration-5`; the third needs the argument |
| AT-T05 | 12 checks are not made in these guests: see [what is left out](#what-is-left-out) | **open**, low: give the guest `ENV:AROSTCP/db`; see whether the others can run |

### AT-T10: a skip that counts as a pass

CUnit counts a test that returned without a failure as passed, whatever it did. AT-T07 cured the places known, by
convention: a test had to say so with `ST_SKIP()`. Three things are now done whatever its author did, and need no change in the
tests, those of older branches included:

1. **A test without a single check is a skip.** `honest.c` is linked into every test, in front of CUnit's functions; it notes which
   tests checked something and names the others: "it made no check".
2. **The old `CU_PASS("... skipping")` is a skip**, by the same way.
3. **A skip that nobody knows spoils the qualification.** `skips.txt` names the 12 that are known and judged; any other, also of a test
   that used to run, is listed and the suite does not pass. This is what catches AT-T10's case.

Controls: `skipcheck.sh` (a guest with a test that checks nothing and one of the old form) and `test_summary.py`.
**What it does not see:** a test that checks something, but not what it is for; a loop that ran zero times after one check. For the
probes, `work.h` compares what was to be done with what was. The reference (`ref`) is judged by `control.txt`, not by the list.

### AT-T03: the send buffer does not grow

**Not for want of mbufs:** it fails with some 1770 of them free. What the growth should do on SMP belongs to AT-P03.

Counted inside both stacks with `fault/autosize-count.patch`, for diagnosis only
([numbers](evidence/2026-12-23-send-ifupdown/tcpinfo-autosize-smp.txt)):

- **When the test fails the condition never came up.** In the two failed first runs, one on each
  stack, `tcp_output()` looked 4,222 and 4,266 times; the buffer was never 7/8 full, 64 and
  61 % at most. Growth was not tried once, so it did not fail.
- **When the condition came up the buffer grew,** in all other 18 runs, on both stacks. Of the
  tries, part is refused after the first growths: the limits on the pool in
  `tcp_autobuf_grow()`, which are its policy.
- **Cause.** With the stack on another CPU it empties the buffer while the program writes. With
  both on one CPU, the experimental control, the condition is met 78 to 202 times in 4 MB and
  no run failed (0 of 24 on each stack). On two CPUs 8 of 32 fail on each stack. That the
  counts are equal is not the argument; the counters are. The corrections do not touch the
  condition or the growth.
- **The counters** only read and add, under the lock `tcp_output()` holds already, with at most 64
  comparisons more. The failure stayed as frequent (4 of 20 runs). Growth policy unchanged.
- **Next:** the test has to bring the condition about, or say `ST_SKIP_PART()` when it did not come
  up, which needs a counter it can read. SMP with separate CPUs stays in the qualification.

## Legitimate behaviour

| ID | Behaviour |
|---|---|
| AT-L01 | RFC 5227: for 3 to 7 s after the start an address is tentative; what is sent from it is dropped and `sendto()` reports success. Kept as it is |
| AT-L02 | `ENOBUFS` with nothing taken, and a short count from a nonblocking stream, are correct answers to exhaustion |
| AT-L03 | `ENETDOWN` while an interface is administratively down |

## Not done

No execution on m68k or any big-endian target; the changed files compile for m68k without new
kinds of warnings. No second SANA-II driver. No bisect with historical builds. The injected
late replies were run with one interface only.

# AT-M04 in depth

Moved here from the roadmap on 2026-12-24, as recorded then. What is open, and in what order, is in the [roadmap](roadmap.md).

## AT-M04 historical diagnosis and design

Research recorded 2026-12-17. The source comparison below is verified by static inspection; the Matter consumer workaround was previously exercised on its pinned hosted pair, not a new direct regression test on current upstream.

| Revision | Paths and evidence | Result |
|---|---|---|
| 4.3BSD Net/2, `31de0db` (1991 tree) | [`usr/src/sys/kern/uipc_syscalls.c`, sendmsg L440–L470, recvmsg L701–L745](https://github.com/dspinellis/unix-history-repo/blob/31de0db/usr/src/sys/kern/uipc_syscalls.c#L440-L475) ([receive path](https://github.com/dspinellis/unix-history-repo/blob/31de0db/usr/src/sys/kern/uipc_syscalls.c#L701-L745)); blob `3e92785bb3d7baa33d6fea33efdb11277f09a0ce` | Public system-call entry copies user iovecs into kernel-owned storage and uses the copy for the mutable UIO cursor. The caller's iovec descriptors are not advanced. |
| AROSTCP import, `25a943599a` (2009-01-02) | [`api/amiga_sendrecv.c` L195/L366](https://github.com/aros-development-team/AROS/blob/25a943599a/workbench/network/stacks/AROSTCP/bsdsocket/api/amiga_sendrecv.c#L185-L208), [`kern/uipc_socket.c` L395–396/L624–625](https://github.com/aros-development-team/AROS/blob/25a943599a/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L385-L405) ([receive path](https://github.com/aros-development-team/AROS/blob/25a943599a/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L614-L635)); socket blob `e206610e1bad7ce57e9fc5da4779f981fd2f4e36` | The AmiTCP-derived file passes the caller vector directly to mutable UIO, and the socket helpers advance its base and decrease its length. Present at import, not introduced by recent modernization. |
| Upstream master at inspection, `ac8f8469ba0c2a46f152dbffe4469bc22430d8a3` | [`api/amiga_sendrecv.c`: sendit L195](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/api/amiga_sendrecv.c#L185-L210), [recvit L364](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/api/amiga_sendrecv.c#L350-L380); [`kern/uipc_socket.c`: uioread L407–429](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L407-L435), [uiowrite L652–674](https://github.com/aros-development-team/AROS/blob/ac8f8469ba0c2a46f152dbffe4469bc22430d8a3/workbench/network/stacks/AROSTCP/bsdsocket/kern/uipc_socket.c#L652-L680); blobs `16acc80a80c96e56d7d7fd23f7b4562e17087e2f` / `32cd1f6f20308d11231eeb073ae45e2646480b29` | Same aliasing and in-place mutation remain visible in source. |
| Modern BSD reference | [FreeBSD `uipc_syscalls.c`, `copyiniov` path](https://cgit.freebsd.org/src/tree/sys/kern/uipc_syscalls.c?id=11be09b05638547790aa4e97b80c0530427f5885) | A private working vector at the syscall boundary remains the BSD model. |
| Matter Express, `30995bee9366188aaf1924b823e45f4f89904bc8` | [`SocketContext.cpp`](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/ports/connectedhomeip/aros/SocketContext.cpp), [ME1 socket probes](https://github.com/JJDSNT/aros-matter/blob/30995bee9366188aaf1924b823e45f4f89904bc8/docs/express-me1.md#socket-and-event-loop-build-probes) | Consumer makes a private vector copy to maintain its expected semantics. |

**Interpretation:** mutable UIO is not itself a defect: it is a progress cursor used by the native data mover. The divergence is that the public AROSTCP entry points alias the application's descriptors rather than a separate working vector. The traditional Amiga shared address space makes direct access possible without Unix-style user/kernel copying. Eliminating descriptor copying/allocation may have been a reasonable historical optimization for memory-constrained machines, but no contemporaneous evidence of the original author's intent or a documented promise of caller-vector mutation has been established. Do not claim this is deliberate, or attribute it to a specific AmiTCP release without further evidence. Restoring Net/2-style public semantics is consistent with the stack's lineage, not a requirement to introduce Unix memory protection, a separate kernel address space or a new descriptor architecture.

**Design alternatives for review:** (A) retain existing UIO and make a bounded private copy of iovec *descriptors* at the public boundary (not a second payload copy; consider a small fast path and bounded checked fallback for larger vectors); (B) keep an independent cursor/index/offset in the UIO path without modifying the caller's descriptor array, only if an audit shows all callers and partial-I/O semantics remain compatible and the complexity/cost is justified. First inspect the native AmiTCP/AROS/Roadshow compatibility documentation, SDK signatures, existing callers including any that depend on in-place progress, and adjacent vectored entry points. If a documented legacy contract requires mutation, present additive compatibility alternatives before changing the native API. No chosen buffer threshold, allocation strategy, ABI or internal refactor is frozen here. Avoid introducing Unix copyin/copyout machinery merely to imitate the reference implementation.

**Acceptance gates:** direct regression probes before change; caller iovec bases and lengths unchanged for the selected compatible public contract on success, zero-length vectors, multi-vector and partial transfers, error/interruption and nonblocking paths; validate vector count, total length and allocation arithmetic, failure cleanup and no unbounded stack allocation; correct payload order and returned byte counts; receive payload buffers and legitimate output metadata (address length, ancillary data/length and flags including truncation) still updated. Include TCP and UDP, IPv4 and IPv6, existing native consumers, and compare the Matter adapter before/after without removing it prematurely. Measure descriptor-copy/cursor cost, allocation frequency, stack/memory usage and throughput against pinned baseline, including small messages on hosted x86_64 and m68k when qualified. This is not a wire-protocol RFC defect and carries no requirement for a second full payload copy or permanent monitoring. No code changes or tests performed by this research entry.
