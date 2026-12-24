#!/bin/bash
cd ~/aros-mdns; export BIN=$PWD/.work/bin-m68k-t11; I=$PWD/.work/stacks/m68k-i3
for k in a b; do tests/arostcp/run-m68k.sh w2-$k 600 $I cunit-net-sendwhy >/dev/null 2>&1 & done; wait
for r in w2-a w2-b; do cat .work/runs/$r/verdict.txt; tr -d '\r' < .work/runs/$r/upper/out/cunit-net-sendwhy.txt | grep "#\|conn\|drained\|Test:"; done
