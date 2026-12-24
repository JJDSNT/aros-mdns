#!/bin/bash
cd ~/aros-mdns; export BIN=$PWD/.work/bin-m68k-i4; I=$PWD/.work/stacks/m68k-i4
for k in a b c; do tests/arostcp/run-m68k.sh w3-$k 600 $I cunit-net-sendwhy >/dev/null 2>&1 & done; wait
for r in w3-a w3-b w3-c; do echo "== $r"; cat .work/runs/$r/verdict.txt; tr -d '\r' < .work/runs/$r/upper/out/cunit-net-sendwhy.txt | grep "#\|conn\|drained\|Test:\|pool\|drop"; done
