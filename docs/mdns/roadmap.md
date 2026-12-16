# mDNS/DNS-SD roadmap

Scope: native dnssd.library, mdnsd, discovery and resolution, protocol compliance and integration contracts.

Status: awaiting incremental recovery of the existing roadmap, implementation, PRs and qualification evidence. This placeholder does not replace historical milestones. Record AROSTCP dependencies by cross-reference to [the stack roadmap](../arostcp/roadmap.md).

## Audit-first roadmap recovery (2026-12-16)

The historical [Matter roadmap](https://github.com/JJDSNT/aros-matter/blob/main/docs/mdns-dnssd-roadmap.md) is an input, not an accepted defect list. M01–M13 are local-scope candidates; M03 (known-answer suppression and continuation) is known partial; M14 (FindA migration and localization) is a separate prepared upstream follow-up, subject to #2732 status. M15–M20 are deferred, not excluded from the overall capability inventory. Record what is implemented, partial, absent or unverified, with provenance; no implementation commitment is implied. M07 already has multi-address enumeration code and requires qualification rather than presumed reimplementation. M08 already has conflict handling. M11/M12 are API candidates, not automatically RFC violations.

First technical milestone: execute the normative and runtime audit described in [the consolidation plan](../consolidation-plan.md). Build rfc-coverage.md and derive the definitive implementation queue from reproducible findings. Preserve IDs, provenance, priority, dependencies, PR status and acceptance evidence. Until then, any proposed ordering is provisional; no new implementation is authorized.

Owner clarification (2026-12-16): local networking is the priority, not the boundary of the capability inventory. The audit must explicitly distinguish implemented, partially implemented, absent and unverified distributed/unicast discovery capabilities. Keep technical coverage status separate from delivery priority (deferred/no commitment). Document applicable standards and evidence; do not infer absence solely from deferral. No implementation of deferred capabilities is authorized.
