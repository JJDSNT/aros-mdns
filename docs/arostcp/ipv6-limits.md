# IPv6: fixed tables and router announcements (AT-M22 to AT-M24, AT-M27 to AT-M29)

2026-12-23. Each assessed for itself, as the owner asked. **All six are corrected on the fork since**: AT-M28 and M29 ([evidence](evidence/2026-12-23-m25-p01-m21-m28-m29/README.md)), then AT-M22, M27, M23 and M24 ([evidence](evidence/2026-12-23-m22-m27-m23-m24/README.md)). What follows is the assessment made before. Measured with `ifindex` on hosted
x86_64, two interfaces, on the reference and on the integrated stack (AT-M22 and M23 on the sum with AT-M06): the same on both, so
**all are pre-existing**. [Outputs](evidence/2026-12-23-at-m06/README.md). None depends on the index wrapping.

| | Root cause | Who meets it | Depends on | Priority |
|---|---|---|---|---|
| AT-M22 | state of an interface kept in `nd6_ndi[16]` by its number, and numbers are not used again | a machine whose configuration is reloaded some 15 times | - | **first**: M23 and M24 build on its state |
| AT-M28 | the limit of 64 fragments is checked before anything old is let go | anyone who can send 65 small packets; much traffic with loss | - | **second**: cheap for an attacker, small to correct |
| AT-M27 | three tables for the system, new entries refused | two links, one with many prefixes or a hostile host | - | with M22: the same idea, state by interface |
| AT-M23 | `nd6_setmtu()` was never called; it is not the right function either | links with an MTU below the device's: tunnels, some VPNs | M22 | after M22 |
| AT-M29 | the loop over the options ends with the first mbuf | announcements with more than about 130 bytes of options: four prefixes | - | small, alone |
| AT-M24 | count and timer of solicitations are never set | a lost packet at start | M22 | last |

**AT-M22.** At and above 16 `nd6_ifinfo()` has nothing to give, and its callers go on with defaults: the retransmission time and
the MTU announced are not kept, and the count of neighbours without an answer is shared. The table is from `4c29a51769`; it
became reachable when numbers stopped being used again (`f93780cc5a`), which was right. **Correction:** the state allocated
when the interface attaches, found by the interface and private to the module, as `struct ifnet` is public; defaults if there is no
memory. **Not** a larger table, nor reuse of low numbers: that undoes AT-M14.

**AT-M23.** `nd6_setmtu()` would lower `if_mtu`, IPv4's as well, and never raise it again. **Correction:** IPv6's own MTU
of the link, asked for by what sends and by TCP's segment size (`ip6_output.c`, `in6_family.c`, `tcp_input.c`), as FreeBSD does.

**AT-M24.** `nd6_rs_output()` is called when the detection of an address ends; the timer's code that would repeat it asks
for a count that nobody sets. Earlier called "only one is sent"; then "1 to 3 in 20 s". **The first was right:** the second count took in the solicitations that the host at the other end of the tap sends. By sender, it is one.
**Correction:** count and timer set with the first, stopped by an announcement.

**AT-M27.** 20 prefixes on eth1, one announcement each: 15 got an address there, one place was taken before, and the
one prefix of eth0 got **none**. Routers (8) and routes (32) by reading: the same code. **Decided and made:** a limit for each interface, as FreeBSD
(`ip6_maxifprefixes`); past it a new entry is refused, counted and logged. A host on a link can still fill that link's places, not another's.

**AT-M28.** Resources and service, before and after the limit:

| | 60 orphans of 12 datagrams | 65 orphans of 13 |
|---|---|---|
| A datagram in fragments, at once | arrives | lost |
| Until it works again | never stopped | 25 s; the orphans' life is 30 s |
| 20 in a row afterwards | 20 | 20 |

It recovers whole and leaks nothing. New fragments are refused, also those of a datagram that would be complete, though there is
code to let go the oldest of 16 queues: the limit of fragments comes first. **Correction, made:** at the limit, let go the
oldest incomplete datagram; the limit stays 64, and could come from the pool's size, as #2731 does for TCP. **With AT-P02:** fragments
hold mbufs of the same pool.

**AT-M29.** The loop is within bounds, so nothing is read past the end: what is lost is only what is beyond.
**Since: worse than that, AT-M31.** In Solicitations and Advertisements of neighbours the loop was *not* within bounds, and long Redirects were dropped; one
correction for all, where ICMPv6 hands the message over. **From the wire too**, announcements sent by the host on eth0's tap: with 3 prefixes all 3 are taken; with 20, **4**, though
13 places were free. **Correction:** bring the message together before the loop.

**Found by reading, small:** the Reachable Time announced is stored and a constant used; the hop limit of any interface's router becomes
everyone's (`ip6_defhlim`), while the one kept for the interface is not read. **AT-M33**, apart from AT-M22, on whose state it builds. **Since corrected on the fork.** The limit of 20 multicast groups
for a socket gives an error and is no defect.
