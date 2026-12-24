#!/bin/bash
cd ~/aros-mdns; export BIN=$PWD/.work/bin-m68k-t11; I=$PWD/.work/stacks/m68k-i3
tests/arostcp/run-m68k.sh w1-a 270 $I sendwhy >/dev/null 2>&1 &
tests/arostcp/run-m68k.sh w1-b 270 $I sendwhy >/dev/null 2>&1 &
tests/arostcp/run-m68k.sh w1-ref 270 ref sendwhy >/dev/null 2>&1 &
tests/arostcp/run-m68k.sh w1-tcpinfo 420 $I cunit-net-tcpinfo >/dev/null 2>&1 & wait
for r in w1-a w1-b w1-ref; do echo "== $r"; tr -d '\r' < .work/runs/$r/upper/out/sendwhy.txt | grep -v '^$'; done
cat .work/runs/w1-tcpinfo/verdict.txt; tr -d '\r' < .work/runs/w1-tcpinfo/upper/out/cunit-net-tcpinfo.txt | grep -a "abc_l 2\|^    1\."
