# Agent instructions

Follow the shared AROS SDK policies and workflow in https://github.com/JJDSNT/aros-sdk (POLICY.md, WORKFLOW.md), including workspace registration, persistent evidence and checkpointing.

The owner requests consolidation of all previous AROS mDNS/DNS-SD work. Start with docs/consolidation-plan.md. Recover existing sources, history, research, tests and roadmaps before proposing new implementation. Inspect local registered workspaces, upstream and fork branches, PRs and consumer repositories. Do not assume remembered status is current.

Preserve provenance, licenses and existing upstream ownership. Do not create a competing daemon or library. Do not move/delete consumer code or publish upstream PRs without separate owner authorization. Do not change priorities of other projects.

Maintain AI_context/current_state.md with exact revisions, evidence, unresolved questions and next steps. Commit recoverable checkpoints. Distinguish verified, historical, proposed and blocked work. Never mark unexecuted tests as passed.

## Ownership of AROSTCP evolution

Centralize AROSTCP research, requirements, roadmaps, patches, upstream PR tracking and qualification evidence here, regardless of whether the work originated in mDNS, Matter, MIDIHub or elsewhere. Keep the AROSTCP workstream distinct from mDNS/DNS-SD. Recover and reconcile existing records without assuming a discovery dependency. Preserve history and do not edit other repositories or submit upstream changes without separate authorization. This ownership decision does not authorize new implementation or change existing priorities.

## Workstream separation and incremental migration

Classify recovered material as mDNS/DNS-SD, AROSTCP or consumer-specific. Maintain separate roadmaps under docs/mdns/ and docs/arostcp/ and corresponding clearly identified evidence and patch areas as material is recovered. Cross-link shared dependencies. During ongoing work in any relevant repository, including Matter, MIDIHub and others, migrate relevant mDNS/DNS-SD and AROSTCP material incrementally when encountered. Do not require completion of C0–C4 before any consumer project milestone. Preserve source provenance, pending patches and working consumer dependencies. Consumer-specific material remains in its consumer repository.

Before returning to Matter Express, follow docs/initial-consolidation-pass.md for a quick owner-directed recovery pass. Checkpoint readily recoverable material and defer exhaustive reconciliation; continue incremental migration across all projects thereafter.
