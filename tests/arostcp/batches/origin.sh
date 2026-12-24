#!/bin/bash
# the stacks around #2155, each built from its commit in Claude's own tree
T=~/AROS-sdk-d02e9b6-claude; B=~/aros-build-sdk-d02e9b6-claude; S=~/aros-mdns/.work/stacks; N=System/Network/AROSTCP
[ -z "$(git -C $T status --porcelain)" ] || exit 2
for a in before2155:7a6f9850fa pr2155:23ca058260 pr2194:fa93417c95 pr2208:e0f2b1e9c5; do
  n=${a%%:*}; c=${a#*:}; o=$S/h-$n; mkdir -p $o/$N; rm -rf $o; mkdir -p $o/$N; git -C $T restore --source=$c --staged --worktree workbench/network || exit 1
  rm -rf $B/bin/linux-x86_64/AROS/$N/C/AROSTCP $B/bin/linux-x86_64/gen/workbench/network/stacks/AROSTCP
  { nice make -C $B network-includes-copy && nice make -C $B workbench-network-stacks-arostcp-bsdsocket-quick; } > $o/build.log 2>&1; rc=$?
  for h in tcp_var.h tcp_timer.h; do for i in $(find $B/bin/linux-x86_64/AROS/Development/include $B/bin/linux-x86_64/gen/include -name $h 2>/dev/null); do cmp $i $T/workbench/network/common/include/netinet/$h || rc=stale-headers; done; done
  cp -r $B/bin/linux-x86_64/AROS/$N/C $o/$N/; { echo "origin=$(git -C $T rev-parse $c) (workbench/network; the rest of the tree as in $(git -C $T rev-parse --short HEAD))"; echo branch=; echo patches=; } > $o/origin.txt
  echo "$n $c rc=$rc $(ls -la $o/$N/C | tail -n +4 | tr '\n' ' ')"; [ $rc = 0 ] || grep -m5 "error:\|Error" $o/build.log
done
git -C $T restore --source=HEAD --staged --worktree workbench/network; git -C $T status --short | head -3
