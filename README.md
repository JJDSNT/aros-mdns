# AROS mDNS

Native multicast DNS (mDNS) and DNS Service Discovery (DNS-SD) infrastructure for AROS.

This repository consolidates the existing AROS mDNS/DNS-SD engineering work, its history, qualification evidence and future evolution. It is not a new competing implementation of `dnssd.library` or `mdnsd`. AROS upstream remains the intended home of native system integration.

## Project origins

The project originated as a port of [Bonami](https://github.com/amigazen/Bonami), the mDNS/DNS-SD implementation for Amiga developed by [amigazen](https://github.com/amigazen). That work evolved toward the native `dnssd.library` and `mdnsd` infrastructure and the migration of consumers away from Bonami. This repository preserves that lineage and consolidates its subsequent development. The exact historical revisions, attribution, licensing and migration milestones will be recovered during consolidation.

## Consolidation

The initial task is to recover and organize existing work before implementing new features. See [agent instructions](AGENTS.md) and the [consolidation plan](docs/consolidation-plan.md).

Consumers include AROS Matter, MIDIHub, MCP, Agents and AROSTCP. Generic discovery belongs here; application-specific discovery policy belongs with each consumer.

Status: repository bootstrap; historical implementation and qualification records have not yet been imported.

## AROSTCP evolution

By owner decision, this repository also serves as the central engineering workspace for AROSTCP evolution, including improvements unrelated to mDNS/DNS-SD. This is an organizational choice to avoid a separate AROSTCP repository, not a technical dependency or expansion of the mDNS protocol scope. Maintain distinct mDNS/DNS-SD and AROSTCP workstreams. AROS upstream remains the canonical integrated stack.

## Repository organization

Two independent engineering workstreams share this repository for organizational convenience:

| Workstream | Scope | Dedicated roadmap |
|---|---|---|
| mDNS/DNS-SD | dnssd.library, mdnsd, discovery, resolution and protocol compliance | [mDNS roadmap](docs/mdns/roadmap.md) |
| AROSTCP | General TCP/IP stack evolution, fixes, performance, standards and interoperability, whether related to discovery or not | [AROSTCP roadmap](docs/arostcp/roadmap.md) |

Keep research, patches, tests and evidence identifiable by workstream. Cross-link shared dependencies instead of duplicating records. Migration is incremental across all relevant AROS repositories (including Matter and MIDIHub), whenever ongoing work encounters mDNS/DNS-SD or AROSTCP material. It is not restricted to Matter Express and is not a prerequisite or separate blocking milestone for any consumer project.

For the initial bounded recovery pass (MIDIHub first, then Matter), see [source inventory and initial consolidation](docs/initial-consolidation-pass.md).
