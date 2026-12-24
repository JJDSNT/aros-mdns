#!/bin/bash
cd ~/aros-mdns; T=tests/arostcp; S=$PWD/.work/stacks; export BIN=$PWD/.work/bin-i7; R=~/aros-hostedsmp-runs-claude
$T/run-suite.sh q7 $S/integ7 > .work/b8-suite.txt 2>&1; tail -3 .work/b8-suite.txt; grep "^FAIL" .work/b8-suite.txt
SMP_LAYER=$R/layers/smp-m4 SMP_BOOT=$R/artifacts-m4/AROSBootstrap RUNON=$R/artifacts-m4/guest-tools/RunOn NET_CPUS=1 TEST_CPUS=0,2,3 $T/run-suite.sh q7s $S/integ7 > .work/b8-suitesmp.txt 2>&1; tail -3 .work/b8-suitesmp.txt; grep -A1 "^FAIL" .work/b8-suitesmp.txt
