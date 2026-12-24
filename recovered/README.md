# mDNS and AROSTCP work done in other projects

Before this repository existed, both were worked on in **aros-midihub** (mDNS, from the port of Bonami to 2026-11) and **aros-matter** (both, 2026-10-28 to
2026-12-13). Here is that part of them, as it was: **history and reference, not work in hand**; what they call open or pending is of their date. The
[roadmaps](../README.md) are what counts. Many are in Portuguese. Consumers' own code stayed where it was.

| Looking for | |
|---|---|
| tests of mDNS that run today | `aros-matter/tests/mdns`, helpers in `aros-matter/tools`; fixtures in `aros-midihub/tests/review` |
| tests of the stack from outside: IPv4, IPv6, TCP, stack use | `aros-matter/tests/{ipv4,ipv6,tcp,dns,stack,tap}` |
| designs: IPv6, RACK, buffer sizes, conflict detection, TCP keys, `dnssd.library`, publication | `aros-matter/AI_context/research` |
| the bugs B1 to B101 with cause and outcome, and what was left | `aros-matter/AI_context/bugs.md`, `followup.md` |
| texts of the PRs, replies to reviews | `aros-matter/AI_context/research/pr-bodies`, `aros-midihub/docs/pr-drafts` |
| the first `mdnsd`, on Bonami | `aros-midihub/network/mdns` |
| raw output of runs, which only one machine had | `aros-matter-test-output.tar.xz`: 16,167 files, SHA-256 `95fa946c85a7...68a3b4`; home directory and mail replaced in it; 67 files above 700 KB left out |

`PROJECT@BRANCH` holds what a branch has otherwise than the main one; `PROJECT@deleted` what was removed from its history. [MANIFEST.tsv](MANIFEST.tsv) has
commit, path and blob of each file (`git hash-object` gives the blob), of those only listed, and of copies. The choice is in [select.txt](select.txt); made
by [collect.py](../tools/preserve/README.md), which also says when there is something new. Links inside these files may point to what was not taken.
