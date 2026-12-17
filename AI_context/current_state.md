# Current state

Repository initialized on 2026-12-15. Consolidation C0–C4 is pending. No historical sources, tests or evidence have been imported or independently qualified in this repository yet.

Next action: execute C0 in docs/consolidation-plan.md using registered persistent workspaces and exact upstream/local provenance. Recover the prior roadmap before proposing changes. Report unavailable sources and unresolved ownership or licensing questions.

Owner-directed next action: perform the bounded initial pass in docs/initial-consolidation-pass.md, MIDIHub first and Matter second, then return to Matter Express. The source leads are from a remote main-tree survey; actual migration and merge-state reconciliation remain pending.

Owner decision 2026-12-16: after recovering the necessary material, the first technical mDNS milestone is an executable local-link RFC 6762/6763 audit against pinned upstream and pending PR baselines. Reuse and extend tests, record evidence and derive the definitive roadmap; do not fix production code during the audit. Historical M01–M13 remain candidates (M03 known partial), M14 is a separate upstream follow-up, M15–M20 are deferred capabilities to inventory and assess, not excluded from overall scope or authorized for implementation. The canonical repository must answer remaining implementation work directly. See docs/consolidation-plan.md and docs/mdns/roadmap.md. This does not block the bounded initial migration or Matter Express. Audit execution and evidence migration remain pending.

Owner clarification (2026-12-16): local networking is the priority, not the boundary of the capability inventory. The audit must explicitly distinguish implemented, partially implemented, absent and unverified distributed/unicast discovery capabilities. Keep technical coverage status separate from delivery priority (deferred/no commitment). Document applicable standards and evidence; do not infer absence solely from deferral. No implementation of deferred capabilities is authorized.

2026-12-17: recovered the Matter Express socket/interface compatibility findings from aros-matter `matter-express` at `30995bee9366188aaf1924b823e45f4f89904bc8` into [the AROSTCP roadmap](../docs/arostcp/roadmap.md#matter-derived-socket-and-interface-compatibility-gaps-2026-12-17), AT-M01–AT-M05. Owner expressed interest in covering these gaps and subsequently prioritized them within AROSTCP (see decision below). Current upstream reproduction and historical reconciliation remain pending. Documentation only; no production changes or upstream PRs.


2026-12-17: owner requested a dedicated [AROSTCP SANA-II interface observability
roadmap](../docs/arostcp/sana2-observability.md), AT-S00–AT-S06. Static evidence
from upstream `ac8f8469ba0c2a46f152dbffe4469bc22430d8a3` and PR #2717 identifies
unused driver statistics and incomplete stack-owned interface counters;
#2258/#2067 supply the link/event-lifetime context. Implementation starts in
AROSTCP; driver-specific defects are separate work. Next when authorized:
AT-S00 pin baseline, reconcile pending PRs, map counter semantics and reproduce
with direct driver probe vs stack-visible baseline. No code changes, tests,
upstream PRs or changes in other workstream priorities.

Owner decision 2026-12-17: AT-M01–AT-M05 are now the prioritized AROSTCP compatibility roadmap, ahead of discretionary AT-S observability work, without changing mDNS or Matter Express priorities or blocking active deliveries. [Roadmap decision and reference hierarchy](../docs/arostcp/roadmap.md#architecture-and-reference-hierarchy): use 4.3BSD Net/2 → AmiTCP → AROSTCP, KAME-derived IPv6 and later BSD references (FreeBSD first where suitable), preserving AROS task-local socket bases, Exec/WaitSelect, native ABI and SANA-II. Distinguish RFC requirements, BSD extensions, POSIX API semantics and legitimate native differences. Next checkpoint: pin upstream/SDK and independently reproduce the five reported gaps; reconcile existing work; review a single interface inventory design (AT-M01 → AT-M02 with AT-M03 coordinated), AT-M04 independent/high priority, AT-M05 planned, non-conditional, after canonical interface inventory; retain native ioctl and add BSD routing sysctl interface dump compatibility without duplicate enumeration. Its implementation is not a prerequisite for getifaddrs and does not depend on new consumer demand. Broader routing MIB scope requires separate approval. Additive ABI, explicit LE/BE qualification and performance/memory regression evidence required; no code change, qualification test or upstream submission performed in this documentation update. Roadmap revision: `f6de5f7da7b77b1c6c72c9b908329973d7b8da42`.
