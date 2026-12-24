#!/bin/bash
# the programs whose guest was not valid (m5n-2 UNFINISHED, m5r-g INVALID), again
cd ~/aros-mdns; export GUEST_NET=1 BIN=$PWD/.work/bin-m68k-i7; S=$PWD/.work/stacks/m68k-i5; R=tests/arostcp/run-m68k.sh
while pgrep -f "m68k-left2[.]sh|batch10[.]sh" >/dev/null || ! [ -s .work/b10-suitesmp.txt ]; do sleep 3; done
mapfile -t L < <(/bin/ls .work/runs/m5n-2/upper/out/*.rc | xargs -n1 basename | sed 's/\.rc$//'; echo cunit-net-getifaddrs); n=5
for ((i=0;i<n;i++)); do s=(); for ((j=i;j<${#L[@]};j+=n)); do s+=("${L[j]}"); done; $R m5u-$i 1000 $S "${s[@]}" >/dev/null 2>&1 & done
wait; for r in 0 1 2 3 4; do echo "== m5u-$r"; cat .work/runs/m5u-$r/verdict.txt; done
