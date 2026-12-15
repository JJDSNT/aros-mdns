# AROS mDNS

Native multicast DNS (mDNS) and DNS Service Discovery (DNS-SD) infrastructure for AROS.

This repository consolidates the existing AROS mDNS/DNS-SD engineering work, its history, qualification evidence and future evolution. It is not a new competing implementation of `dnssd.library` or `mdnsd`. AROS upstream remains the intended home of native system integration.

The initial task is to recover and organize existing work before implementing new features. See [agent instructions](AGENTS.md) and the [consolidation plan](docs/consolidation-plan.md).

Consumers include AROS Matter, MIDIHub, MCP, Agents and AROSTCP. Generic discovery belongs here; application-specific discovery policy belongs with each consumer.

Status: repository bootstrap; historical implementation and qualification records have not yet been imported.
