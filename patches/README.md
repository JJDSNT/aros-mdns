# The corrections as patches, and the way back to the branches

This repository is the permanent record. The AROS fork is a tool, for integration, qualification and submissions, and may be deleted:
**all of our work on AROSTCP and mDNS that the upstream does not have is here**, and only the upstream's repository is needed beside it.
What the upstream has is not copied: the PRs and commits are in the contributions pages, [AROSTCP](../docs/arostcp/contributions.md) and
[mDNS](../docs/mdns/contributions.md), which also say where each patch here stands.

## Rebuild

```sh
git clone --bare https://github.com/aros-development-team/AROS.git aros.git        # about 300 MB
T=tools/preserve C=patches/preserve.toml
$T/rebuild.py $C aros.git                                       # every branch, under a minute: rebuilt/... in aros.git
$T/rebuild.py $C aros.git claude/arostcp-integration-5          # or one; --group arostcp, a part; --leftovers, the bundles too
git -C aros.git worktree add ../aros-tree rebuilt/claude/arostcp-integration-5
```

`rebuild.py` makes each commit from its patch and compares tree and commit ID with those recorded. **The same ID is the same code, message,
author and history**, so what the evidence says of a commit holds for the rebuilt one. It ends with 0 only if all are the same.
Without the tool, `git am`, which gives the same code under other commit IDs:

```sh
REPO=...                       # this repository; from an AROS working tree
git switch --detach aae1127b75
awk -v p=$REPO/patches/ '!/^#/{print p $0}' $REPO/patches/arostcp/series/current/claude_arostcp-integration-5.txt | xargs git am -k --keep-cr
git rev-parse HEAD^{tree}      # the tree in branches.tsv
```

**Shown 2026-12-24** on a fresh clone of the upstream (`8ccf1f6826`) that never had our commits: [output](verification-2026-12-24.txt).

## What is here

| | |
|---|---|
| `arostcp/`, `mdns/` | **active**: finished, not in the upstream, submitted or not. Group `current` |
| `history/arostcp/`, `history/mdns/` | `prototypes` that may be taken up again; `evidence`, commits that some evidence was built from; `leftovers.bundle`, what no branch had and is not contained in anything kept. **No pending contribution is only here** |
| `external/hosted-smp/` | the hosted SMP kernel the SMP runs used. Its home is **aros-hostedSMP** |
| `custody/` | [other projects' work](custody/README.md), kept for a while |

Each has `commits/` (one mail patch per commit, kept once), `commits.tsv`, `branches.tsv` (base, tip, tree) and `series/GROUP/BRANCH.txt` (its patches in order, from
this directory). Of the whole: `refs.txt`, what is taken; `not-integrated.txt`, finished corrections the sum lacks; `superseded.txt`, what was judged of no
more use, with the reason; `preserve.toml`, the project's settings for [the tools](../tools/preserve/README.md).

Left out on 2026-12-24: 443 ends of branches and drafts, among them the states of merged PRs before review. All but those in `superseded.txt` have fewer
than ten lines that are nowhere else. They are in this repository's commit `41e1c62` as far as they were branches.

## Revisions of the upstream that count

All are in `aros-development-team/AROS`'s `master`.

| Commit | What for |
|---|---|
| `aae1127b75` | base of all the corrections of 2026-12-23 but one branch |
| `d02e9b6ff6` | base of `claude/arostcp-send-iovec`; the hosted x86_64 pair, and the reference stack ("ref") in the evidence |
| `5728b2fb7e` | the amiga-m68k pair and its reference stack |
| `7a6f9850fa`, `23ca058260`, `fa93417c95`, `e0f2b1e9c5` | before #2155, #2155, #2194, #2208: the origin of AT-M36 |
| `4bdb4827f9` | base of the hosted SMP kernel |

## Order and dependencies

"Needs" is what has to be applied first; a branch of `arostcp/series/current/` has it in front already. Those that need nothing are independent in
function, but most add a line to the tests' `mmakefile.src`, where two of them meet: keep both lines.

| | Branch | Needs | In integration-5 |
|---|---|---|---|
| AT-M01 part 1, alias prefix | `at-m01-1-prefix6` | | **no** |
| AT-M01 part 2: AT-M13, AT-M16 | `at-m01-2-ifconf` | | **no** |
| AT-M01 part 3, inventory | `at-m01-3-inventory` | | yes, 1 |
| AT-M05 | `at-m05-iflist` | M01-3 | 2 |
| AT-M02 | `at-m02-getifaddrs` | M05 | 3 |
| AT-M03 | `at-m03-ifname` | M02 | 4 to 6 |
| AT-M14 | `at-m14-iflookup` | M01-3 | 7 |
| AT-M20 | `at-m20-onoffline` | M14, for its test | 8 |
| AT-M18 | `at-m18-sysctl-length` | | 9; with M05 also 10, `9af93c8ae8` |
| AT-M06 | `at-m06-ioctl` | | 11 |
| AT-T07, skips | `review/cunit-net-skip` (#2896) | | 12 |
| wait for an address | `arostcp-send-iovec`, 2nd | T07 | 13 |
| AT-M04 | `review/arostcp-iovec` (#2897) | | 14 |
| AT-M09, then AT-M07 | `arostcp-send-iovec`, 4th and 5th | M04 | 15, 16 |
| AT-M08 and AT-M10 | `arostcp-send-iovec`, 6th | T07 and the wait, for its test | 17 |
| AT-M25 | `at-m25-getifaddrs-guard` | M02 | 18 |
| AT-P01 | `at-p01-tcp-header` | | 19 |
| AT-M21 | `at-m21-ifindex` | M14 | 20 |
| AT-M28 | `at-m28-reassembly` | | 21 |
| AT-M29 | `at-m29-ndoptions` | | 22 |
| AT-M22 | `at-m22-ndstate` | | 23 |
| AT-M27 | `at-m27-perlink` | | 24 |
| AT-M23 | `at-m23-linkmtu` | M22 | 25 |
| AT-M24 | `at-m24-solicit` | M22 | 26 |
| AT-M32 | `at-m32-fragdup` | M28 | 27 |
| AT-M35 | `at-m35-reasshdr` | M32 | 28 |
| AT-M33 | `at-m33-linkparams` | M22 | 29 |
| AT-M34 | `at-m34-resolicit` | M24 | 30 |
| AT-T11 | `at-t11-tcpinfo-acks` | the sum | 31 to 33, 36 |
| AT-M36 | `at-m36-rtobackoff` | | 34 |
| AT-T12 | `at-t12-sockwait` | | 35 |
| AT-T13 | in the sum only | M02 for one half | 37 |

**Not in the integrated stack:** parts 1 and 2 of AT-M01, by oversight, and the TCP keys of #2462. `composition.py` finds such cases; `not-integrated.txt` has the reasons.
The two parts were qualified by themselves and as `arostcp-at-m01`, with part 3.
Part 2 does not apply on the sum as it is (`net/if.c`). See [AT-M13](../docs/arostcp/defects.md).

## Build and test the integrated stack

The branch gives the code. To build and run it, from the rebuilt tree `T` and an empty build directory `B`:

1. **The SDK pairs**, by the `aros-sdk` repository's rules: `hosted-x86_64/current` (upstream `d02e9b6ff6`, GCC 10.5) and `amiga-m68k/current`
   (`5728b2fb7e`, GCC 6.5) in `~/aros-sdk`. **No binary release of them is published yet**; without the originals they have to be built from those commits.
2. `cd B && T/configure --target=linux-x86_64 --with-aros-toolchain-install=$HOME/aros-sdk/hosted-x86_64/current/crosstools --with-portssources=$HOME/aros-sdk/ports-sources`;
   for m68k `--target=amiga-m68k --with-aros-toolchain=yes --disable-crosstools` and the other pair's `crosstools`.
3. `tests/arostcp/build-stack.sh T B .work/stacks/NAME`: AROSTCP and its modules, staged. For m68k it does not stage: make the same targets it
   lists, copy `B/bin/amiga-m68k/AROS/System/Network/AROSTCP/C` and `Libs` to the same path below `.work/stacks/NAME`, and write `origin.txt`.
4. `make -C B network-includes-copy network-linklibs-netlib-quick`; `libnet.a`, `ifaddrs.h`, `net/if.h` and `clib/miami_protos.h` of that build, in `lib/` and
   `include/` of a directory, are `NETLIB` (`.work/at-m25`, and `.work/net-m68k`).
5. `NETLIB=... tests/arostcp/build-tests.sh T` (`TARGET=m68k` for the other). CUnit is `cunit-3.5.5.tar.bz2`, SHA-256 `a0a49b37c731...ea9a10`,
   with the tree's own patch.
6. `run-suite.sh`, `run-guest.sh`, `run-m68k.sh`: [the tools](../tests/arostcp/README.md). How whole suites were started: `tests/arostcp/batches/`.

| Not in any repository of ours | |
|---|---|
| Amiberry 8.5.0, x86_64 AppImage, unpacked | SHA-256 `0677a18c570f837eabc1be28249f25f9ba97352598d6d50242ce9024d18dfb4f` |
| `a2065.device`, Commodore's, may not be kept here | SHA-256 `c6966e30fa7f46b4ab646ed60e6d901e228fd8817dd901ba7833a89c832969cd` |

## Keep it so

New branches into `refs.txt`, `export.py`, then `tools/preserve/closing.py`: [AGENTS.md](../AGENTS.md#permanent-record-required). **Commit IDs of the fork are not a
record**; one that evidence names has to be in a `commits.tsv`.
