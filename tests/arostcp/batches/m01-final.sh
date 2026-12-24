cd ~/aros-mdns/tests/arostcp; W=~/aros-mdns/.work
BIN=$W/bin-m01-wait ./run-suite.sh mf-sum $W/stacks/m01-sum 5 > $W/mf-sum.txt 2>&1
for k in 2-ifconf 1-prefix6 3-inventory; do BIN=$W/bin-m01-$k ./run-suite.sh mf-$k $W/stacks/m01-$k 5 > $W/mf-$k.txt 2>&1; done
