#!/bin/bash
# every test from the tip of integration-5, both targets
cd ~/aros-mdns; T=~/AROS-sdk-d02e9b6-claude
(BIN=$PWD/.work/bin-i11 nice tests/arostcp/build-tests.sh $T 2>&1 | tail -3) & (TARGET=m68k BIN=$PWD/.work/bin-m68k-i6 nice tests/arostcp/build-tests.sh $T 2>&1 | tail -5) & wait
for p in poolstat pairopen rtolife; do NETLIB=$PWD/.work/at-m25 tests/arostcp/build-probe.sh $T $PWD/.work/bin-i11/$p $p.c; TARGET=m68k tests/arostcp/build-probe.sh $T $PWD/.work/bin-m68k-i6/$p $p.c; done
for b in i11 m68k-i6; do head -2 .work/bin-$b/origin.txt; /bin/ls .work/bin-$b | grep '^cunit-net-' | grep -vc '\.log$'; done
