#!/bin/bash
cd ~/aros-mdns; export GUEST_NET=1 BIN=$PWD/.work/bin-m68k-i7; S=$PWD/.work/stacks/m68k-i5; R=tests/arostcp/run-m68k.sh
while pgrep -f "m68k-left[.]sh" >/dev/null; do sleep 3; done
$R m5s-nd 700 $S cunit-net-ndstate6 >/dev/null 2>&1 &
$R m5s-ndm 800 $S cunit-net-module cunit-net-ndstate6 >/dev/null 2>&1 &
$R m5s-a 800 $S cunit-net-acd cunit-net-arpqueue cunit-net-cmsg cunit-net-dontwait >/dev/null 2>&1 &
BIN=$PWD/.work/bin-m68k-i7 $R m5s-pool 700 $S poolstat:"idle 300 both" >/dev/null 2>&1 &
$R m5s-pool2 700 $S poolstat:"idle 300 server" >/dev/null 2>&1 &
wait; for r in nd ndm a pool pool2; do echo "== m5s-$r"; cat .work/runs/m5s-$r/verdict.txt; done
