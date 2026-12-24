# Raw output of the runs of 2026-12-23

`2026-12-23-runs.tar.xz`, 31647 files, 91 MB unpacked, SHA-256 `032e5e1c81d62b159bb4fff29e587165415a52ed2390f24e5a9a38c73c68a75f`.
**Everything, invalid, unfinished and failed runs included, as it came**: a run counts only as its `verdict.txt` says, and some of the
earliest have none. What the evidence is stands in the directories beside this one.

- `runs/NAME/`: manifest, verdict, serial log, checksums, script and what the programs wrote. The names are those of the evidence.
- `batches/`: the scripts and summaries of whole batches (also in `tests/arostcp/batches/`, as they were run; not maintained, with paths of that day).
- `scripts/ID/`: the tools under the ID a manifest gives as `scripts=`.
- `stacks/`, `bin*/`: what each stack and set of tests was built from. The binaries are not kept.

The home directory's path is replaced by `~`; nothing else is changed. What the programs without a source of their name are: [trials](../../../../tests/arostcp/trials/README.md).
