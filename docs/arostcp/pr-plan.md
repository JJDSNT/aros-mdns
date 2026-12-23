# Upstream PR plan, 2026-12-23

**Nothing is submitted. Each PR waits for the owner's authorization.** Source: the fork's
`claude/arostcp-send-iovec`, from `d02e9b6ff6`; it merges cleanly with upstream `aae1127b75` (2026-12-23), as does each commit alone.
No Claude attribution in commits or PR texts.

AROS's `PULL_REQUESTS.md`: one logical change and one component per PR; none that depends on a PR
not yet merged; no drafts; version bump, documentation, and the targets tested and not tested.

| PR | Content | Commit | Needs merged first |
|---|---|---|---|
| 1 | Tests: a skip says so (`ST_SKIP`, `cunit-net-skip`, 91 places) | `c93b89540f` | nothing |
| 2 | AT-M04: caller's `iovec` left alone | `816a6bd7fa` | nothing |
| 3 | Tests: wait for an address being probed | `d7f228efc3` | PR 1 (same lines; not its function) |
| 4 | AT-M09 and AT-M07, one PR, two commits | `e79cba0ceb`, `3a19293b0e` | PR 2 (same send path, qualified on top of it) |
| 5 | AT-M08 and AT-M10: interface down and up | `45f9defe00` | PR 1 (`ST_SKIP`) and PR 3 (`st_ready_wait()`), used by its test |

Order: 1 and 2 together, as neither needs the other; then 3 and 4, each when its own is merged;
then 5. Only PR 5 depends on the test infrastructure among the functional ones, and only its
test does.

- **PR 4 is not split.** The count alone (AT-M07) made stalls more frequent before AT-M09.
- **Before each:** rebase on the current upstream, repeat the suite and the control, bump the
  `bsdsocket.library` revision (upstream has 5.61) in PRs 2, 4 and 5, squash nothing else in.
- **State in each:** run on hosted x86_64, one CPU and SMP; compiled for m68k, not run; no 32-bit
  little-endian and no big-endian run; only `tap.device` for PR 5.
