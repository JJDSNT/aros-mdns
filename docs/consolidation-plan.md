# Consolidation plan

> **Mostly done, 2026-12-24.** Sources, history and tests were recovered: [recovered](../recovered/README.md), [contributions](mdns/contributions.md). Left of this plan: the RFC audit and its `rfc-coverage.md`, not started.

## Objective
Establish a canonical engineering workspace for native AROS mDNS and DNS-SD, preserving existing implementation and qualification history and recovering the complete implementation roadmap. This is a consolidation task, not a rewrite or authorization to start unrelated development.

## C0 — Inventory and provenance
Inspect AROS upstream and JJDSNT/AROS, registered local SDK workspaces, historical branches and PRs, aros-matter, aros-midihub, aros-mcp and aros-agents (verify actual repository names). Locate dnssd.library, mdnsd, resolver.atcp integration, headers, build definitions, tests, fixtures and documentation. Recover commit/PR links, merge status, licenses and exact paths. Historical leads include PRs #2218, #2264, #2304 and #2330; verify relevance rather than treating them as authoritative. Record missing or inaccessible material.

## C1 — Preserve existing work
Import or reference existing implementation, tests, fixtures, research, design decisions and evidence with exact revision provenance. Prefer upstream references for already integrated code; preserve unpublished work in recoverable branches or appropriate tracked files. If a standalone source mirror is useful, document synchronization and licensing before introducing it. Avoid divergent permanent copies. Recover prior dual-stack, probing/re-probing, overflow, cancellation and interoperability work, and the historical Bonami migration. Distinguish test results by revision, target and environment.

## C2 — Architecture and boundaries
Document dnssd.library, mdnsd, AROSTCP/resolver.atcp (.local), multicast transport and client APIs. Map generic discovery versus application-specific policy for Matter, MIDIHub, MCP and Agents. Record dependencies on IPv4/IPv6, interface lifecycle, multicast membership, socket behavior and any AROSTCP gaps. Do not duplicate application-specific commissioning or session logic.

## C3 — Recover complete roadmap
Locate the recent mDNS/DNS-SD gap analysis and implementation roadmap, especially in aros-matter and aros-midihub. Preserve original findings and provenance; reconcile with current code and upstream PRs. Review RFC 6762 and RFC 6763 and applicable updates/related standards. Build a traceability matrix from normative requirements to implementation, tests, evidence and gaps. Include probing/conflict resolution, announcements/goodbyes, cache semantics, known-answer suppression, DNS-SD records and browsing/resolution, IPv4/IPv6, multi-interface behavior, malformed packets, resource bounds and cancellation as audit topics, not presumed defects. Identify stack dependencies separately. Keep full implementation as the goal; do not reduce scope to Matter Express.

## C4 — Qualification and handoff
Recover and, where feasible, reproduce existing tests on qualified SDK pairs. Record exact commands, revisions, logs, results and limitations. Distinguish hosted x86_64, m68k and physical network interoperability; do not claim qualification without evidence. Produce a prioritized, dependency-aware roadmap with acceptance criteria and a clear next checkpoint for owner review. Do not initiate new implementation milestones or upstream submissions as part of consolidation without separate approval.

## Expected deliverables
- Source and PR inventory with provenance and licensing.
- Architecture and consumer integration map.
- Historical research and qualification evidence.
- RFC traceability/gap matrix and consolidated implementation roadmap.
- Current-state tracker with remaining blockers and next steps.
- Separate consolidated AROSTCP roadmap, including non-discovery work.

Use existing project conventions where possible. Preserve original artifacts until verified; never delete source material merely because it has been consolidated here.

## AROSTCP roadmap ownership

Recover and consolidate existing AROSTCP evolution records, including work tracked in Matter, MIDIHub and other relevant workspaces, whether or not related to discovery. Maintain a dedicated AROSTCP roadmap separate from the mDNS/DNS-SD roadmap, with provenance, RFC rationale where applicable, dependencies, status, upstream PRs and acceptance evidence. Distinguish generic stack improvements, discovery dependencies and application-specific requirements. Inventory existing work before deciding how to reference or preserve it. Propose consumer cross-references for owner review; do not delete historical records or modify other repositories without separate approval. Consolidation does not authorize new implementation milestones.

## Execution order clarification

C0–C4 describe consolidation activities, not prerequisites for any consumer project. Recover and classify material opportunistically during ongoing work in all relevant repositories, including Matter and MIDIHub, preserving pending implementation work as well as documentation. Maintain separate workstream roadmaps in docs/mdns/roadmap.md and docs/arostcp/roadmap.md. Do not block any project milestone on completion of the historical inventory.

## Owner decision (2026-12-16): executable local-protocol audit

The first technical milestone of mDNS consolidation, after recovering the necessary source, tests and evidence, is an executable audit of local-link mDNS/DNS-SD, not new feature implementation. Pin upstream and pending PR baselines separately (including #2732); reconcile historical fixes before testing. The initial executable audit and implementation priority are local IPv4, IPv6 and dual-stack discovery, publication and resolution under RFC 6762/6763 and applicable updates/errata. The overall capability inventory is not restricted to local links. Wide-Area DNS-SD, DSO/DNS Push, Discovery Proxy and SRP (historical M15–M20) must remain visible in a separate deferred capability inventory, with verified implementation status and evidence or explicit unknowns. Do not treat deferred capabilities as not applicable or as authorized implementation work.

Create docs/mdns/rfc-coverage.md mapping each applicable normative requirement to exact source revision/path, test, expected/observed behavior, evidence and status: conformant, partial, nonconformant, not implemented, not qualified, or not applicable. Reuse recovered tests; add focused reproducible tests for uncovered requirements, including malformed inputs, resource bounds, independent links, and Avahi/Bonjour interoperability where available. Record commands, SDK/image revisions, logs and limitations. Do not infer conformance from static inspection or absence of a test. Keep diagnostic tests separate from production fixes; no implementation or upstream submissions authorized by this audit. Hosted x86_64 is the initial qualification target; other targets and unavailable peers must be explicitly marked unqualified.

Rebuild the prioritized roadmap from the resulting evidence, preserving original milestone IDs and provenance, distinguishing protocol obligations from optional API enhancements. M03 is a known partial implementation; M14 is an independent prepared upstream follow-up to #2732, not a new development task. Verify current PR status. Do not assume the other historical candidates are confirmed defects. Acceptance: the canonical repository alone must answer what remains to implement, why, priority, dependencies, status, PR and acceptance evidence, without reconstructing history in consumer repositories. This audit is the first technical step of the mDNS workstream, not a new gate blocking the previously authorized bounded migration or Matter Express.

Owner clarification (2026-12-16): local networking is the priority, not the boundary of the capability inventory. The audit must explicitly distinguish implemented, partially implemented, absent and unverified distributed/unicast discovery capabilities. Keep technical coverage status separate from delivery priority (deferred/no commitment). Document applicable standards and evidence; do not infer absence solely from deferral. No implementation of deferred capabilities is authorized.
