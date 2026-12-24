#!/bin/bash
cd ~/aros-mdns; I=$PWD/.work/stacks/m68k-i3
for k in 1 2; do for s in ref $I; do BIN=$PWD/.work/bin-m68k-t11 tests/arostcp/run-m68k.sh t11b-$k-$(basename $s) 480 $s cunit-net-udpio cunit-net-tcpinfo >/dev/null 2>&1 & done; done; wait
for d in .work/runs/t11b-*; do echo "== $d"; cat $d/verdict.txt; tr -d '\r' < $d/upper/out/cunit-net-tcpinfo.txt | grep -a "^    1\.\|abc_l 2\|4 MB\|pure ACK"; done
