# Upstream PR plan, 2026-12-23

**PRs 1 and 2 are open since 2026-12-23, with the owner's authorization: [#2896](https://github.com/aros-development-team/AROS/pull/2896),
[#2897](https://github.com/aros-development-team/AROS/pull/2897).** PRs 3 to 5 wait for what they need, and for the owner. Source: the fork's
`claude/arostcp-send-iovec`, from `d02e9b6ff6`; the two PRs have branches of their own,
`review/cunit-net-skip` and `review/arostcp-iovec`, each one commit on upstream `aae1127b75`
([evidence](evidence/2026-12-23-upstream-prs/README.md)).
No Claude attribution in commits or PR texts.

AROS's `PULL_REQUESTS.md`: one logical change and one component per PR; none that depends on a PR
not yet merged; no drafts; version bump, documentation, and the targets tested and not tested.

| PR | Content | Commit | Needs merged first |
|---|---|---|---|
| 1, [#2896](https://github.com/aros-development-team/AROS/pull/2896) open | Tests: a skip says so (`ST_SKIP`, `cunit-net-skip`, 92 places) | `c93b89540f`, as `2cce68b2ca` | nothing |
| 2, [#2897](https://github.com/aros-development-team/AROS/pull/2897) open | AT-M04: caller's `iovec` left alone; bsdsocket.library 5.62 | `816a6bd7fa`, as `413969f00d` | nothing |
| 3 | Tests: wait for an address being probed | `d7f228efc3` | PR 1 (same lines; not its function) |
| 4 | AT-M09 and AT-M07, one PR, two commits | `e79cba0ceb`, `3a19293b0e` | PR 2 (same send path, qualified on top of it) |
| 5 | AT-M08 and AT-M10: interface down and up | `45f9defe00` | PR 1 (`ST_SKIP`) and PR 3 (`st_ready_wait()`), used by its test |
| A, B, C | AT-M01, [three PRs](#at-m01-three-prs-proposed) | see there | nothing; **not submitted, not authorized** |

Order: 1 and 2 together, as neither needs the other; then 3 and 4, each when its own is merged;
then 5. Only PR 5 depends on the test infrastructure among the functional ones, and only its
test does.

- **PR 4 is not split.** The count alone (AT-M07) made stalls more frequent before AT-M09.
- **Before each:** rebase on the current upstream, repeat the suite and the control, bump the
  `bsdsocket.library` revision (upstream has 5.61; #2897 takes 5.62) in PRs 4, 5 and AT-M01's, squash nothing else in.
- **State in each:** run on hosted x86_64, one CPU and SMP; compiled for m68k, not run; no 32-bit
  little-endian and no big-endian run; only `tap.device` for PR 5.

## AT-M05 and AT-M02: two PRs, proposed

**Not authorized**; the owner's word is needed for each. Both wait for AT-M01's PR C.

| Order | PR | Branch, commit | Test | Needs |
|---|---|---|---|---|
| D | AROSTCP answers the `NET_RT_IFLIST` sysctl (AT-M05) | `claude/at-m05-iflist`, `e08509ea48` | `cunit-net-rtiflist` | C |
| E | `getifaddrs()` in net.lib (AT-M02) | `claude/at-m02-getifaddrs`, `132ca22a64` | `cunit-net-getifaddrs` | D |

## AT-M18, AT-M14, AT-M20 and AT-M03: four PRs, proposed

**Not authorized**; the owner's word is needed for each.

| Order | PR | Branch, commit | Test | Needs |
|---|---|---|---|---|
| F | `MiamiSysCtl()` without a length (AT-M18) | `claude/at-m18-sysctl-length`, `b18c14b389` | `cunit-net-sysctl` | nothing; could go first |
| G | An interface is looked up and used under the API's lock (AT-M14) | `claude/at-m14-iflookup`, `27e354fd3b` | `cunit-net-ifgone` | C |
| H | `MiamiOnOffline()` did the opposite (AT-M20) | `claude/at-m20-onoffline`, `46d7c5a131` | `cunit-net-ifgone` | G, for its test |
| I | Names and indices (AT-M03), three commits | `claude/at-m03-ifname` | `cunit-net-ifname` | E |

- D and F meet: the second to be submitted takes `9af93c8ae8` with it.
- H changes what a program that had worked around the inversion sees. The PR text should say so.

- **F is the first candidate** for a submission of its own (owner, 2026-12-23): one line, a test, needs nothing.
- **H stays a correction of its own** (owner, 2026-12-23), not folded into G.

## AT-M06: one PR, proposed

**Not authorized.** J: `ioctl()` on a socket does what `IoctlSocket()` does, `claude/at-m06-ioctl`,
`6ba58f9a97`, `cunit-net-ioctl`. Needs nothing. Meets the others only in the tests' `mmakefile.src`.
E (AT-M02) should wait for the decision on AT-M25: a guard inside its `getifaddrs()`, the header as it is.

## Notes on D and E

- Both apply to the AT-M01 sum without conflict; with `claude/arostcp-send-iovec` they meet in the tests' `mmakefile.src`.
- E should say in its text that Rust's std has its own function and keeps it.

## AT-M01: three PRs, proposed

**On hold, by the owner, 2026-12-23**; not authorized. Each is one commit on upstream `aae1127b75`, builds and passes its own test alone, and fails the
other two's as upstream does ([matrix](evidence/2026-12-23-at-m01/matrix.txt)): independent in function, not only in building.

| Order | PR | Branch, commit | Test | Why this order |
|---|---|---|---|---|
| A | `SIOCGIFCONF` stays within the caller's buffer (AT-M13, AT-M16) | `claude/at-m01-2-ifconf`, `b090a1e7db` | `cunit-net-ifconf` | memory corruption: first, and alone |
| B | An IPv6 alias's prefix and destination are its own | `claude/at-m01-1-prefix6`, `df4c2bd350` | `cunit-net-ifalias6` | small; `ifconfig` and `ip` show wrong prefixes |
| C | The stack's list of interfaces and addresses is complete | `claude/at-m01-3-inventory`, `46c3d1e536` | `cunit-net-ifnames` | the largest; base of AT-M02 and AT-M05 |

- They can be open at the same time. All three add a line to the tests' `mmakefile.src`; those that
  come after a merge are rebased for it. In the sum, A and C met there and nowhere else.
- **Before each:** rebase, the suite and the control again, no Claude attribution.
- **Version, open question.** A new revision in each would make them conflict in `version.h`, with each
  other and with #2897 (5.62). Recommended: leave it alone and say so in the PR; upstream took five
  AROSTCP fixes after 5.61 that way (#2742, #2743, #2744, #2806, #2809). The owner has not decided.
- **The race test stays here.** It needs a patch in the stack; the PR text gives its result.
- **State in each:** run on hosted x86_64, one CPU and SMP; compiled for m68k, not run; nothing big-endian.

**Before any of these goes upstream:** `~/aros-sdk/tools/precodacy.sh` on each branch. Run on AT-M22 on 2026-12-23 it names a parameter that can be
`const` and `strlen`, `strncpy`, `strcpy` in the new test. The branches of AT-M21 to AT-M29, AT-M32 to AT-M35 and AT-P01 were run
through it the same day: only style (`const`, scope, bounded copies), nearly all in tests, to be settled when a branch is
prepared. Two warnings about null pointers in the stack were read and are none: `rtinfo_update()` (AT-M27) returns when
`MALLOC()` gave nothing, and `getifaddrs()` (AT-M25) adds to a null list only with no interface, and does not use it.
