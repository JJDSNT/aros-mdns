# AROSTCP and mDNS/DNS-SD for AROS

The engineering workspace for two parts of [AROS](https://github.com/aros-development-team/AROS): its TCP/IP stack **AROSTCP** (`bsdsocket.library`), being
modernized, and its **mDNS/DNS-SD** (`mdnsd`, `dnssd.library`). They share this repository for convenience; neither depends on the other's roadmap.

The product is the upstream's: what is accepted lives there. Here is **what is not there yet** (corrections as patches), and why, how it was tested, and what comes next.

## Where we are (2026-12-24)

| | AROSTCP | mDNS/DNS-SD |
|---|---|---|
| Goal | a stack that is right by the RFCs, compatible with BSD programs, and dependable on small and large machines | discovery any AROS program can count on, right by RFC 6762 and 6763 |
| **In the upstream** | [60 PRs merged](docs/arostcp/contributions.md#merged) | [23 PRs merged](docs/mdns/contributions.md#merged) |
| **Submitted, waiting** | [2 PRs](docs/arostcp/contributions.md#submitted-waiting-for-review) | [1 PR](docs/mdns/contributions.md#submitted-waiting-for-review) |
| **Ready, not submitted** | [the corrections of 2026-12-23](docs/arostcp/contributions.md#ready-not-submitted), waiting for the owner's word | nothing |
| **Integrated and qualified** | `claude/arostcp-integration-5`: hosted x86_64, one CPU 569 of 569 tests, SMP 568; m68k, emulated, 519 of 519 | hosted x86_64, for the open PR |
| **Known, open** | [defects](docs/arostcp/defects.md); the memory pool's architecture | an audit against the RFCs, not started |
| **What comes next** | [roadmap](docs/arostcp/roadmap.md#status-and-order-2026-12-23) | [roadmap](docs/mdns/roadmap.md) |

## Where to find what

| To | Read |
|---|---|
| pick up the work | [current state](AI_context/current_state.md), then the roadmap; [agents' rules](AGENTS.md) |
| know what happened to a contribution | contributions: [AROSTCP](docs/arostcp/contributions.md), [mDNS](docs/mdns/contributions.md) |
| see how AROSTCP got here, before starting something new | [the legacy roadmap and what became of it](docs/arostcp/legacy-roadmap.md): a reference, not a queue |
| get the code back, without any fork | [patches](patches/README.md) |
| run the tests | [tests/arostcp](tests/arostcp/README.md); mDNS's are in [recovered](recovered/README.md) |
| see what a claim rests on | [evidence](docs/arostcp/evidence/) |
| read a design, or why something was refused | `docs/arostcp/`, and [recovered](recovered/README.md) for the work done in aros-matter and aros-midihub |

| Directory | |
|---|---|
| `docs/arostcp`, `docs/mdns` | roadmap, contributions, designs, evidence, each its own |
| `patches/arostcp`, `patches/mdns` | **active**: finished or submitted, not in the upstream |
| `patches/history` | prototypes and earlier versions that may still be of use. No pending contribution is there |
| `patches/external`, `patches/custody` | other projects': what the evidence was built on, and what waits for its own repository |
| `tests/arostcp` | probes, runners, the rules of a valid run |
| `tools/preserve` | [export, rebuild, check](tools/preserve/README.md); knows nothing of this project, meant for aros-sdk |
| `recovered` | mDNS and AROSTCP work done in other projects, as it was there |

## Origins

mDNS began as a port of [Bonami](https://github.com/amigazen/Bonami) by [amigazen](https://github.com/amigazen), and became `mdnsd` and `dnssd.library`; `bonami.library` was
retired in #2264. AROSTCP comes from AmiTCP/IP and 4.3BSD Net/2, with IPv6 from KAME. Every patch keeps its author; the code is under the licenses of the AROS tree.
