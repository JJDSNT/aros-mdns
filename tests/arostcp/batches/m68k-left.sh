#!/bin/bash
# what m5n did not get to, and what was corrected in the tests, with a network board
cd ~/aros-mdns; export GUEST_NET=1 BIN=$PWD/.work/bin-m68k-i7; S=$PWD/.work/stacks/m68k-i5; R=tests/arostcp/run-m68k.sh
while pgrep -f "AppRun --log" >/dev/null; do sleep 3; done
for r in 0 2; do grep 'Echo "start' .work/runs/m5n-$r/inputs/S/run | sed 's/.*SYS:out\/\(.*\).start.*/\1/' | while read p; do [ -f .work/runs/m5n-$r/upper/out/$p.rc ] || echo $p; done; done | grep -v "getifaddrs$\|route6$" > .work/m5n-left.txt
mapfile -t L < .work/m5n-left.txt; n=4
for ((i=0;i<n;i++)); do s=(); for ((j=i;j<${#L[@]};j+=n)); do s+=("${L[j]}"); done; $R m5r-$i 900 $S "${s[@]}" >/dev/null 2>&1 & done
$R m5r-t 1100 $S cunit-net-tcpinfo >/dev/null 2>&1 &
$R m5r-g 1000 $S cunit-net-getifaddrs cunit-net-route6 route6b=cunit-net-route6 route6c=cunit-net-route6 >/dev/null 2>&1 &
wait; for r in 0 1 2 3 t g; do echo "== m5r-$r"; cat .work/runs/m5r-$r/verdict.txt; done
