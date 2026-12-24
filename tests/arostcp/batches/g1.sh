#!/bin/bash
# g1.sh "STACK..." PROGRAM[:ARG]...: each stack on one CPU and on SMP, in parallel; prints what each said
cd ~/aros-mdns; W=$PWD/.work; r=$$; R=~/aros-hostedsmp-runs-claude; ss=$1; shift
S="env SMP_LAYER=$R/layers/smp-m4 SMP_BOOT=$R/artifacts-m4/AROSBootstrap RUNON=$R/artifacts-m4/guest-tools/RunOn NET_CPUS=1 TEST_CPUS=${CPUS:-0,2,3}"
for s in $ss; do st=$W/stacks/$s; [ $s != ref ] || st=ref; tests/arostcp/run-guest.sh u-$s-$r ${T:-100} $st "$@" >/dev/null 2>&1 & $S tests/arostcp/run-guest.sh s-$s-$r ${T:-100} $st "$@" >/dev/null 2>&1 & done; wait
for s in $ss; do for k in u s; do d=$W/runs/$k-$s-$r; echo "=== $d"; for t in "$@"; do t=${t%%:*}; f=$d/upper/out/$t.txt; if [ $t = ${1%%:*} ]; then sed -n '/Suite:/,/Tests  /p' $f | cut -c1-180; else echo "$t $(grep -a -m1 'Tests  ' $f)"; fi; done; grep -a -m2 "Trap\|bus fault" $d/serial.log; done; done
