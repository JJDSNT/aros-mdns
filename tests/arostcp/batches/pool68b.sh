#!/bin/bash
# whole runs of the pool's probes on m68k: time enough for them to end
cd ~/aros-mdns; export BIN=$PWD/.work/bin-m68k-t11; I=$PWD/.work/stacks/m68k-i3
for s in ref $I; do k=$(basename $s)
 ALSO=cunit-net-sendmem tests/arostcp/run-m68k.sh p2-during-$k 1000 $s poolstat:"during C:cunit-net-sendmem" >/dev/null 2>&1 &
 tests/arostcp/run-m68k.sh p2-idle-$k 480 $s poolstat:"idle 300 client" >/dev/null 2>&1 &
done; wait
for d in .work/runs/p2-*; do echo "== $d"; cat $d/verdict.txt; done
