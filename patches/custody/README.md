# Other projects' work, in custody

Found in the shared AROS clone on 2026-12-24, on no branch of the upstream. **Not this project's**, and not organized here: kept so that it is not lost before
its own repository has it. When that is done, it goes from here. Whether a project has some of it already was not checked.

| | What | Goes to |
|---|---|---|
| `midihub/` and `../history/custody/midihub/` | `netmidid` and network MIDI: branches as patches, 30 ends in `leftovers.bundle` | **aros-midihub** |
| `other-aros/leftovers.bundle`, `leftovers.tsv` | 203 ends: CAMD, AHI, USB MIDI, Bluetooth, among them the uncommitted changes in `~/AROS` | **aros-midihub** |
| the same | hosted SMP, floating point, kernel | **aros-hostedSMP** |
| the same | the rest (build, Intuition, graphics, runtime and others) | to be decided by subject, from the list |

The hosted SMP series that our evidence needs is a dependency, not custody: `../external/hosted-smp/`.

    git fetch patches/custody/other-aros/leftovers.bundle 'refs/leftovers/*:refs/leftovers/*'      # in a clone of the upstream
