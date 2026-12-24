# Keeping work that is not upstream

For a project whose code lives in a tree it does not own: branches of a fork, which can be lost. These tools keep the branches as patches in the
project's own repository, give them back **with the same commit IDs** from a clone of the upstream alone, and say what is not kept yet.

They know no project. What they have to know is in a `preserve.toml` of the project ([ours](../../patches/preserve.toml)), and patches, lists and bundles
are written beside it. Python 3.11 and git, nothing else. **Meant to move to aros-sdk**, for all AROS projects: this directory as it is; a project keeps its
`preserve.toml`, `refs.txt`, `not-integrated.txt`, `superseded.txt` and all that is written. Not done yet.

| `CONF` is the `preserve.toml`, `CLONE` a clone of the tree | |
|---|---|
| `export.py CONF CLONE` | the branches `refs.txt` names, as patches |
| `rebuild.py CONF CLONE [--leftovers] [BRANCH...]` | the way back; every tree and ID compared |
| `leftovers.py CONF CLONE [--write]` | commits, stashes, files and changes that only the clone has |
| `composition.py CONF CLONE [SUM]` | finished corrections that the integrated stack lacks, and nothing says why |
| `collect.py CONF CLONE [--write]` | work on the project's subject in the repositories beside it, by `select.txt` |
| `closing.py CONF CLONE [--rebuild CLEAN]` | **all of the above in one answer: may the session end?** |
| `selftest.sh` | each, on a project made up on the spot, with what has to be refused. After every change here |

- They read clones and write only beside `CONF`; `rebuild.py` adds `rebuilt/*` and `refs/leftovers/*` to the clone it is given.
- Lines are compared to point at what has to be looked at. Whether an old version is still of use is decided by reading; the reason goes into `superseded.txt`.
- Not handled: a merge in a branch of `refs.txt` (refused; a bundle takes it) and signed commits (refused).
