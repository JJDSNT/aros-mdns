# mDNS/DNS-SD roadmap: draft, not in force

> **Proposal**, not decided. In force is [docs/mdns/roadmap.md](../mdns/roadmap.md).

Scope: `mdnsd`, `dnssd.library`, the tools, `.local` names in the resolver, and what programs may count on. Applies to AROS in general;
Matter, network MIDI, MCP and the others are users of it. What it needs of the stack goes to the [AROSTCP roadmap](../arostcp/roadmap.md).

## Where it stands (2026-12-24)

| | |
|---|---|
| **Works, in the upstream** | IPv4 and IPv6, several links; probing, announcing, conflicts, goodbye; browse, resolve, query, registration with subtypes and for another host; a record cache; `.local` in the resolver; `dnssd`, Nearby, Share, Handshake. `bonami.library` retired. [Merged PRs](../mdns/contributions.md#merged) |
| **Waiting for review** | [#2732](https://github.com/aros-development-team/AROS/pull/2732), `DNSSD_FindA()` |
| **In development** | nothing |
| **Next** | 1. follow #2732. 2. The audit below. 3. M14, once #2732 is merged |

Nothing below may be implemented without the owner's word. Last qualification: hosted x86_64, with Avahi as the other side
([#2732's evidence](../../recovered/aros-matter/AI_context/evidence/2026-12-13-netmidid-find/pr.md)). m68k ran in emulation for earlier PRs, not for #2732.

## Next: the audit

Owner's decision of 2026-12-16. Before any new feature, an executable audit of RFC 6762 and 6763 on the local link, against the pinned upstream and #2732 apart.
Result: `rfc-coverage.md` here, each requirement with source, test, what was seen, and one of: conformant, partial, nonconformant, not implemented, not
qualified, not applicable. Only then is the order of M01 to M13 settled. The tests exist: [tests/mdns](../../recovered/aros-matter/tests/mdns/) and
[tests/review](../../recovered/aros-midihub/tests/review/). No production code changes during it.

## Milestones

**Candidates from reading the code on 2026-12-15, not confirmed defects.** Files, RFC sections and acceptance of each: the
[original](../../recovered/aros-matter/docs/mdns-dnssd-roadmap.md). IDs do not change.

| ID | What | Known today |
|---|---|---|
| **I, protocol** | | |
| M01 | NSEC: negative answers and negative cache | no code found |
| M02 | origin of a packet checked before the cache | to be verified |
| M03 | known answers beyond PTR and 16; more than one packet (TC) | **partial**, known |
| M04 | more than eight questions in a packet | limit in the code |
| M05 | duplicate questions and answers suppressed; needs M03, M04 | no code found |
| M06 | multicast rate limit for each record | to be verified |
| M07 | all eligible addresses published | several are listed already: to be qualified |
| M08 | an established name defended | conflicts are handled; an improvement |
| **II, API** | | |
| M09 | the same service name on independent links | concerns #2732 |
| M10 | instances beyond the follow limit kept current; needs M09 | concerns #2732 |
| M11 | reconfirming a record | optional |
| M12 | registering any record | optional |
| **III, integration** | | |
| M13 | reverse names over multicast | to be verified |
| M14 | the tools on `DNSSD_FindA()`, catalogs, without NetServices | written; waits for #2732. Portuguese texts: [translations](../../recovered/aros-matter/translations/DNSSD/) |
| **IV and V, beyond the local link** | | |
| M15 to M17 | unicast DNS-SD, domain enumeration, authenticated update | deferred |
| M18 to M20 | DNS Push, Discovery Proxy, SRP | deferred |

## Known limits, open

From the bug list of aros-matter ([bugs.md](../../recovered/aros-matter/AI_context/bugs.md), Portuguese), with its numbers.

| ID | What |
|---|---|
| B83 | our own packet, heard on another interface more than 1 s later, is taken for another host's: a false conflict. Documented in #2307 |
| B84 | when a link loses a family, the goodbye goes out by the other one only; a listener of the lost family keeps the address until it expires. Documented in #2307 |
| B77 | intervals of 1 s come out as 965 to 994 ms on the emulated m68k; daemon, timer or emulator not separated |
| - | local records are held twice, by their owner and in the cache: an investigation, nothing measured ([followup.md](../../recovered/aros-matter/AI_context/followup.md)) |

## Where to read more

[Contributions](../mdns/contributions.md) · design of [the library](../../recovered/aros-matter/AI_context/research/2026-11-12-dnssd-library-design.md),
[publication](../../recovered/aros-matter/AI_context/research/2026-11-16-mdnsd-publication-architecture.md),
[Find](../../recovered/aros-matter/AI_context/research/2026-11-21-dnssd-find-design.md) ·
[Bonami's part in it](../../recovered/aros-midihub@review_mdns-modernization-plan/docs/dnssd-provenance-inventory-2026-11-09.md)
