#!/bin/bash
cd ~/aros-mdns; T=tests/arostcp; S=$PWD/.work/stacks; export BIN=$PWD/.work/bin-i11; R=~/aros-hostedsmp-runs-claude
$T/run-suite.sh q9 $S/integ9 > .work/b10-suite.txt 2>&1; tail -3 .work/b10-suite.txt; grep "^FAIL" .work/b10-suite.txt
SMP_LAYER=$R/layers/smp-m4 SMP_BOOT=$R/artifacts-m4/AROSBootstrap RUNON=$R/artifacts-m4/guest-tools/RunOn NET_CPUS=1 TEST_CPUS=0,2,3 $T/run-suite.sh q9s $S/integ9 > .work/b10-suitesmp.txt 2>&1; tail -3 .work/b10-suitesmp.txt; grep -A1 "^FAIL" .work/b10-suitesmp.txt
