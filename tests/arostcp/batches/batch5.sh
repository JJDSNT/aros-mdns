#!/bin/bash
cd ~/aros-mdns; T=tests/arostcp; S=$PWD/.work/stacks; export BIN=$PWD/.work/bin-i3
R=~/aros-hostedsmp-runs-claude
smp() { SMP_LAYER=$R/layers/smp-m4 SMP_BOOT=$R/artifacts-m4/AROSBootstrap RUNON=$R/artifacts-m4/guest-tools/RunOn NET_CPUS=1 TEST_CPUS=0,2,3 "$@"; }
for r in 1 2 3 4 5; do for s in integ integ3; do $T/run-guest.sh tb-$s-$r 200 $S/$s tcpbench; smp $T/run-guest.sh tbs-$s-$r 200 $S/$s tcpbench; done; done > .work/b5-tb.txt 2>&1; echo bench done
$T/run-suite.sh q3 $S/integ3 > .work/b5-suite.txt 2>&1; tail -3 .work/b5-suite.txt
smp $T/run-suite.sh q3s $S/integ3 > .work/b5-suitesmp.txt 2>&1; tail -3 .work/b5-suitesmp.txt
$T/poolmatrix.sh pq3 close $S/integ $S/integ3 > .work/b5-close.txt 2>&1; echo close done
$T/poolmatrix.sh pq3 exhaust $S/integ $S/integ3 > .work/b5-ex.txt 2>&1; echo exhaust done
$T/poolmatrix.sh pq3 sequence $S/integ3 > .work/b5-seq.txt 2>&1; echo seq done
ROUNDS=2 smp $T/poolmatrix.sh pq3s sequence $S/integ3 > .work/b5-seqs.txt 2>&1; echo seqs done
