cd ~/aros-mdns; W=$PWD/.work; export BIN=$W/bin-q
tests/arostcp/poolmatrix.sh pm sequence ref $W/stacks/sum06 $W/stacks/integ
echo SEQ-UP DONE
R=~/aros-hostedsmp-runs-claude; export SMP_LAYER=$R/layers/smp-m4 SMP_BOOT=$R/artifacts-m4/AROSBootstrap RUNON=$R/artifacts-m4/guest-tools/RunOn NET_CPUS=1 TEST_CPUS=0,2,3
ROUNDS=2 tests/arostcp/poolmatrix.sh pms sequence ref $W/stacks/integ
echo SEQ-SMP DONE
