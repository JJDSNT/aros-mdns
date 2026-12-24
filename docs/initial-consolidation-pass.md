# Initial consolidation pass — source inventory

> **Done, 2026-12-24**, for aros-midihub and aros-matter: [recovered](../recovered/README.md). Kept as the plan it was.

Owner direction: before returning to Matter Express, perform a quick, bounded recovery pass, starting with MIDIHub and then Matter. Consolidate readily available mDNS/DNS-SD and AROSTCP material in their separate workstreams here. This is a head start, not a requirement to finish the entire historical audit. Continue incremental recovery across all repositories during later work.

## 1. MIDIHub — original implementation and history

Repository: https://github.com/JJDSNT/aros-midihub

Verified main-tree leads:
- network/mdns/aros/: Bonami-derived port, daemon, library, commodity, headers, tools and LICENSE.
- network/mdns/bonami: original Bonami reference; inspect .gitmodules and exact revision.
- upstream/m2-mdns/: upstream preparation.
- patches/net/series: records #1543 and #1558 as merged and no carried patches at its recorded base.
- docs/mdns-dnssd-roadmap.md, docs/mdns-arostcp.md, docs/mdns-backlog.md, docs/arostcp-stack-findings-2026-11-01.md, docs/mdns-rfc6762-responder-review.md.
- docs/upstream-source-policy.md, docs/upstream-prs.md, docs/upstream-work-in-progress.md, docs/pr-drafts/mdns-*.md and bonami-*.md.
- tests/review/ and tools/mdns* / tools/review-mdns*: fixtures, probes and hosted qualification.
- Historical policy notes retained full local mDNS port and unsubmitted M4 work as of 2026-10-22; verify current status, do not assume still pending.

## 2. Matter — later evolution and qualification

Repository: https://github.com/JJDSNT/aros-matter

Verified main-tree leads:
- docs/mdns-dnssd-roadmap.md, docs/upstream-coordination.md, docs/upstream-work-in-progress.md.
- AI_context/research/2026-10-31-arostcp-pr-groups-plan.md, 2026-11-01-network-roadmap-integration.md, 2026-11-10-g12-mdns-integration.md, 2026-11-10-multicast-ssm-design.md, 2026-11-12-dnssd-library-design.md, 2026-11-16-mdnsd-publication-architecture.md, 2026-11-20-b79-mdnsd-stack.md, 2026-11-21-dnssd-find-design.md, 2026-12-12-arostcp-genealogy.md, arostcp-ipv6-design.md.
- AI_context/research/pr-bodies/, research/logs/, evidence/2026-11-30-mdns-prs/, evidence/issue-0013/ and other relevant evidence.
- tests/mdns/, tests/stack/, tests/upstream/ (mirrors AROS test paths), tests/m0/peer_mdns6.py, tools/mdnsd-stack-m68k.sh, tools/review-mdns-responder.py, translations/DNSSD/.
- Inspect relevant registered AROS fork worktrees and branches for implementation changes not stored in the consumer repository. Historical coordination index is not proof of current merge status.

## 3. Reconcile and checkpoint

Use MIDIHub's upstream-source-policy and Matter's upstream-work-in-progress conventions. For each item record source repository/path/revision, workstream, upstream PR/commit, status (merged, open, unpublished, superseded, unknown), dependencies, license and evidence. Verify against actual upstream and local branches where available. Prefer upstream references for merged implementation; preserve pending source/patches and their history, and recover reusable tests and research. Do not blindly copy obsolete implementations or remove working consumer dependencies.

Populate docs/mdns/roadmap.md and docs/arostcp/roadmap.md with recovered milestones, retaining provenance and distinguishing verified from historical claims. Keep source, patches, tests and evidence clearly separated by workstream, following existing build and patch conventions where practical. Do not duplicate common artifacts. Record remaining work in AI_context/current_state.md and commit a recoverable checkpoint.

A quick remote tree survey of Passarela (aros-modelhub) found no comparable mDNS/AROSTCP source concentration on main; revisit it and other repositories when relevant material is encountered. The survey did not audit all branches, local worktrees or individual upstream merge states.

Stop the initial pass when readily recoverable material is consolidated and the remaining inventory is recorded; return to Matter Express without waiting for full C0–C4 completion. No new implementation, upstream submission or destructive consumer cleanup is implied by this pass.

## Knowledge and operational continuity — owner requirement

Migration transfers the complete relevant engineering knowledge and current operational state, not merely files. Recover relevant AI_context and equivalent records from each source: current_state, issues, follow-ups, checkpoints, agent instructions, decisions, research, RFC analyses, rejected hypotheses, failed experiments, known limitations, roadmaps and milestone acceptance, pending branches/commits/PRs, reproducible tests, benchmarks and qualification evidence. Preserve provenance, dates and exact revisions; reconcile conflicting historical states without silently discarding information. Separate mDNS and AROSTCP context, retain shared dependencies by reference, and preserve consumer-specific context in the consumer. Record a self-contained restart point for each workstream so a new agent can resume without reconstructing knowledge from old consumer repositories. Before any separately authorized source cleanup, verify destination completeness, recoverability, references and consumer build dependencies; keep unresolved items explicitly tracked. The bounded first pass may leave work pending but must not lose knowledge or imply that incomplete migration is complete.
