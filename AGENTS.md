# Agent instructions

Follow the shared AROS SDK policies and workflow in https://github.com/JJDSNT/aros-sdk (POLICY.md, WORKFLOW.md), including workspace registration, persistent evidence and checkpointing.

The owner requests consolidation of all previous AROS mDNS/DNS-SD work. Start with docs/consolidation-plan.md. Recover existing sources, history, research, tests and roadmaps before proposing new implementation. Inspect local registered workspaces, upstream and fork branches, PRs and consumer repositories. Do not assume remembered status is current.

Preserve provenance, licenses and existing upstream ownership. Do not create a competing daemon or library. Do not move/delete consumer code or publish upstream PRs without separate owner authorization. Do not change priorities of other projects.

Maintain AI_context/current_state.md with exact revisions, evidence, unresolved questions and next steps. Commit recoverable checkpoints. Distinguish verified, historical, proposed and blocked work. Never mark unexecuted tests as passed.

## Ownership of AROSTCP evolution

Centralize discovery-related AROSTCP requirements, research, implementation planning, patches and qualification evidence in aros-mdns, including work previously tracked in Matter or MIDIHub. Recover and reconcile existing roadmap entries before proposing consumer cross-references; preserve history and do not edit other repositories without separate authorization. Track upstream submissions and acceptance here; upstream remains the canonical integrated stack. Unrelated AROSTCP work is not implicitly transferred.
