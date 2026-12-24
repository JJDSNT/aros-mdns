# mDNS/DNS-SD: where each contribution stands with the upstream

State on 2026-12-24. The daemon `mdnsd`, `dnssd.library` and the tools live in the upstream, `workbench/network/mdns`; this repository holds
what is not there. What comes next: [roadmap](roadmap.md).

| Merged | Submitted, waiting | Ready, not submitted | Set aside |
|---|---|---|---|
| 23 PRs | 1 | 0 | 2 |

## Submitted, waiting for review

| PR | What | Patch |
|---|---|---|
| [#2732](https://github.com/aros-development-team/AROS/pull/2732) | `dnssd.library` 2: `DNSSD_FindA()`, one event for each instance over all links, with text and TXT helpers; netmidid's peers on it | `review/netmidid-find` in `patches/mdns`; its netmidid half is aros-midihub's subject and is in `patches/custody/midihub` |

## Set aside, may be taken up again

| What | Where | State |
|---|---|---|
| The tools on `DNSSD_FindA()`, their catalog and translations (M14) | `archive/dnssd2-pr2447`, `history/mdns/series/prototypes` | from [#2447](https://github.com/aros-development-team/AROS/pull/2447), closed as it stood on #2364. For a PR of its own **after #2732 is merged** |
| Tools version 2, first design | `archive/mdns-tools-v2`, same place | a prototype on the retired `bonami.library` |

## Closed without being merged

| PR | Outcome |
|---|---|
| [#2119](https://github.com/aros-development-team/AROS/pull/2119) | withdrawn: its reading of RFC 6762 on the received TTL was wrong |
| [#2123](https://github.com/aros-development-team/AROS/pull/2123) | replaced by `dnssd.library`, [#2264](https://github.com/aros-development-team/AROS/pull/2264) |
| [#2364](https://github.com/aros-development-team/AROS/pull/2364) | refused by the maintainer: the NetServices commodity is not proposed again |
| [#2447](https://github.com/aros-development-team/AROS/pull/2447) | its library and netmidid parts went on as [#2732](https://github.com/aros-development-team/AROS/pull/2732) |

## Merged

| PR | Merged | Commit | What |
|---|---|---|---|
| [#1560](https://github.com/aros-development-team/AROS/pull/1560) | 2026-10-13 | `dace5b0a2b` | mdnsd: answer for the host's name over multicast DNS |
| [#1591](https://github.com/aros-development-team/AROS/pull/1591) | 2026-10-19 | `f19edd39eb` | mdnsd, bonami.library: register a service over multicast DNS |
| [#1695](https://github.com/aros-development-team/AROS/pull/1695) | 2026-10-22 | `95d9d5ded9` | mdnsd, bonami.library: queued DNS-SD browse and resolve with a lent-request wakeup |
| [#1792](https://github.com/aros-development-team/AROS/pull/1792) | 2026-10-22 | `a8e60e0dfe` | mdnsd: isolate browse view exhaustion and bound cache scans |
| [#1802](https://github.com/aros-development-team/AROS/pull/1802) | 2026-10-24 | `02175e4765` | mdnsd: browse the service types on the link |
| [#1803](https://github.com/aros-development-team/AROS/pull/1803) | 2026-10-25 | `4f2f12c14e` | mdns: dnssd, Nearby, Share and Handshake on queued discovery |
| [#1836](https://github.com/aros-development-team/AROS/pull/1836) | 2026-10-25 | `32d673d556` | mdnsd, bonami.library: queued record queries and host lookup |
| [#1845](https://github.com/aros-development-team/AROS/pull/1845) | 2026-10-26 | `5a702f0398` | mdnsd: gather legacy unicast service answers |
| [#1846](https://github.com/aros-development-team/AROS/pull/1846) | 2026-10-26 | `5127a8beaf` | mdns: complete dnssd record query modes |
| [#1887](https://github.com/aros-development-team/AROS/pull/1887) | 2026-10-28 | `5f58c0fd40` | mdnsd: delay shared type replies and suppress repeats |
| [#1915](https://github.com/aros-development-team/AROS/pull/1915) | 2026-10-28 | `fc8396056c` | mdnsd: reflect local registrations into discovery |
| [#1916](https://github.com/aros-development-team/AROS/pull/1916) | 2026-10-29 | `62249bcc31` | bonami.library: implement TXT record allocation helpers |
| [#1942](https://github.com/aros-development-team/AROS/pull/1942) | 2026-10-29 | `411b4fdf95` | bonami.library: implement daemon status snapshot |
| [#1980](https://github.com/aros-development-team/AROS/pull/1980) | 2026-10-31 | `52c4d0ecd2` | mdnsd: add dual-stack IPv6 mDNS core |
| [#1991](https://github.com/aros-development-team/AROS/pull/1991) | 2026-10-31 | `1eeb60eef8` | mDNS: narrow header variable scope in mdnsd |
| [#2111](https://github.com/aros-development-team/AROS/pull/2111) | 2026-11-05 | `953a184da7` | mdnsd: follow IPv6 address lifecycle |
| [#2118](https://github.com/aros-development-team/AROS/pull/2118) | 2026-11-05 | `fa852eff21` | mdnsd, bonami.library: add DNS-SD subtype support |
| [#2264](https://github.com/aros-development-team/AROS/pull/2264) | 2026-11-16 | `10ff84d828` | mdnsd: native DNS-SD on dnssd.library; bonami.library retired |
| [#2304](https://github.com/aros-development-team/AROS/pull/2304) | 2026-11-21 | `0e219047be` | AROSTCP, mdnsd: the host name in mDNS, .local names in the resolver, mdnsd's timing |
| [#2307](https://github.com/aros-development-team/AROS/pull/2307) | 2026-11-30 | `a2898984da` | mdnsd: names published per link and address family; its own packets on a shared segment |
| [#2330](https://github.com/aros-development-team/AROS/pull/2330) | 2026-11-30 | `746c36819d` | mdns tools: the large buffers off the stack |
| [#2444](https://github.com/aros-development-team/AROS/pull/2444) | 2026-12-05 | `863132fd7e` | mdnsd: what a browse finds in the cache, given as the session reads |
| [#2445](https://github.com/aros-development-team/AROS/pull/2445) | 2026-12-05 | `454792fcbb` | mdnsd: no registration copied onto the stack |

Network MIDI's own PRs (#1586 to #1588, #1679, #1692, #1693, #1742, #1743, #1788, #1793, #1796, #1801) are aros-midihub's.
