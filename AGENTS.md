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

## Endianness independence (required)

Follow the [shared endianness policy](https://github.com/JJDSNT/aros-sdk/blob/main/POLICY.md#7-endianness-independence). Design portable code for both little-endian and big-endian targets; never implicitly depend on host byte order. Use explicit format/protocol conversions at binary boundaries, preserving existing native ABI semantics. Do not infer big-endian runtime qualification from cross-compilation or host tests.

Retrospective audit: schedule an explicit open work item in the existing tracker or backlog at the next relevant development cycle. Apply the requirement immediately to new or modified code.

Audit focus: DNS wire codec and RDATA, DNS-SD records and the AROSTCP network byte-order paths; record findings separately in docs/mdns/roadmap.md and docs/arostcp/roadmap.md, retaining upstream ownership. Record exact revisions, configurations, findings, corrective actions, byte-vector/interoperability tests and actual LE/BE qualification or blockers. Preserve approved priorities and Express scope.

## Qualification of AROSTCP (required)

An experiment is evidence only if its conditions were met. The tools of `tests/arostcp/` enforce this
([how](tests/arostcp/README.md#conditions-of-a-run)); use them, and extend them rather than write others:

- Scripts and executables do not change during a run: every script runs from a read-only copy named by its
  contents, and the checksums of what the guest reads are compared before and after.
- The manifest identifies the commits, patches, binaries and configuration used, for the stack and the tests.
- What a run needs is checked before it starts: executables, stack, SMP layer, host tools; and by the probe
  itself, what it needs of the running stack.
- A probe declares its load before and what it carried out after (`work.h`). Output that looks right proves nothing.
- The states are PASS (valid, succeeded), PARTIAL (the same, with something skipped), FAIL (valid, found a
  fault), SKIP (not tested, with a reason), UNFINISHED (began, did not end) and INVALID (conditions not met).
  An INVALID run counts neither for nor against AROSTCP, even with CUnit results that look good. Correct its
  conditions and repeat it; nothing may be concluded from it.
- One judge for each question: `summary.sh` for a CUnit program, `valid.py` for a run's conditions and probes.
- Before a failure is called a regression or pre-existing, the same load runs on the reference under equivalent
  conditions. Negative results are recorded with the same care as positive ones.
- After a change to these tools, `validcheck.sh` and `skipcheck.sh` have to pass, negative controls included.
- Evidence keeps what is needed to repeat it: manifest, verdict, raw output, the scripts' ID and commit.

## Permanent record (required)

This repository is the permanent record of the work; the AROS fork is disposable. Before a session ends, every correction, test and commit
that evidence names is in `patches/` (`refs.txt`, `export.py`), with its base, order and dependencies, and `rebuild.py` has given the same
commit IDs on a clone that has only the upstream. The probes, the tools and the raw output of the runs are here too. A reference to
a commit that only the fork has is not enough. See [patches](patches/README.md).
