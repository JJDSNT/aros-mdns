#!/bin/bash
cd ~/aros-mdns; S=$PWD/.work/stacks; T=tests/arostcp
BIN=$PWD/.work/bin-i10 $T/run-guest.sh m36-x86 240 $S/integ9 cunit-net-rtobackoff cunit-net-tcpinfo cunit-net-timers >/dev/null 2>&1 &
export BIN=$PWD/.work/bin-m68k-i5
$T/run-m68k.sh m36-68 420 $S/m68k-i5 cunit-net-rtobackoff poolstat:"idle 300 server" >/dev/null 2>&1 &
for k in a b c; do $T/run-m68k.sh m36-mem-$k 1100 $S/m68k-i5 cunit-net-sendmem >/dev/null 2>&1 & done
wait
for r in m36-x86 m36-68 m36-mem-a m36-mem-b m36-mem-c; do echo "== $r"; cat .work/runs/$r/verdict.txt; tr -d '\r' < <(cat .work/runs/$r/upper/out/cunit*.txt) | grep "160 conn\|way open\|timeout .*silence\|connection .*arrived" | cut -c1-150; done
