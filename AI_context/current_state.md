# Current state, 2026-12-24

Earlier steps: [log](log-2026-12.md).

## AROSTCP

- **Integrated stack:** `claude/arostcp-integration-5`, `5a32868f9f`, 37 commits on upstream `aae1127b75`. Whole suite: hosted x86_64, one CPU 569 of 569, SMP 568 (`AUTOSIZE`, AT-T03);
  m68k, emulated with a network, 519 of 519. [Evidence](../docs/arostcp/evidence/2026-12-23-m36-m68k/README.md).
- **It lacks** AT-M01's parts 1 and 2 (**AT-M13, memory corruption, High**, AT-M16, the alias prefix) and the TCP keys of #2462. They are finished on branches of their own.
- **Upstream:** #2896 and #2897 wait for review. All else waits for the owner: [contributions](../docs/arostcp/contributions.md), [PR plan](../docs/arostcp/pr-plan.md).
- **Next by the roadmap:** a sum with what it lacks (3i), then the study of AT-P02 with AT-P03, in a session of its own, from the [brief](../docs/arostcp/pool-architecture-brief.md).
- **Not qualified:** a real Amiga, a second interface on m68k, byte vectors (Q3), a real Rust program (AT-M25), reloads under load on SMP.

## mDNS/DNS-SD

- `mdnsd` and `dnssd.library` are in the upstream; #2732 (`DNSSD_FindA()`) waits for review. Nothing is in development.
- **Next by the roadmap:** the audit against RFC 6762 and 6763, not started.

## The repository

- Reorganized on 2026-12-24; [patches](../patches/README.md) rebuilt with the same IDs from a clone of the upstream alone. The work done in aros-matter and aros-midihub is in [recovered](../recovered/README.md).
- **For reference, not a queue** (owner, 2026-12-24): the [audit of the roadmaps](../docs/proposals/roadmap-audit-2026-12-24.md) and the [legacy roadmap](../docs/arostcp/legacy-roadmap.md). The current roadmap directs the work. The AROSTCP roadmap was only presented anew on 2026-12-24 (owner): same scope, order and criteria; its details moved to the pages by subject.
- **For other repositories:** what is in [custody](../patches/custody/README.md).
- No binary release of the SDK pairs exists; without `~/aros-sdk` they have to be built from their upstream commits.

## Rules in force

No upstream PR without the owner's authorization, and no Claude attribution there. A run whose conditions were not met proves nothing. [AGENTS.md](../AGENTS.md).
