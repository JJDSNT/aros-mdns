cd ~/aros-mdns; W=$PWD/.work; P=C:cunit-net
while pgrep -f "run-guest.sh (sq|pi)-" >/dev/null; do sleep 3; done
st() { [ $1 = ref ] && echo ref || echo $W/stacks/$1; }
export BIN=$W/bin-pool
for s in ref sum06 integ; do
 tests/arostcp/run-guest.sh pp-$s 480 $(st $s) poolA:0 poolB:"during $P-sendmem" poolC:"during $P-tcpinfo" cunit-net-timers poolD:"130 10" &
 tests/arostcp/run-guest.sh pq-$s 330 $(st $s) poolB:"during $P-sendmem" poolD:"100 5" &
done; wait
B=~/aros-build-sdk-d02e9b6-claude; R=~/AROS-sdk-d02e9b6-claude
tests/arostcp/build-stack.sh $R $B $W/stacks/idx-free index-next-free.patch
tests/arostcp/build-stack.sh $R $B $W/stacks/idx-serial index-serial.patch
export BIN=$W/bin-idx GUEST_NET=2
tests/arostcp/run-guest.sh ix-free 100 $W/stacks/idx-free ifindex:reuse &
tests/arostcp/run-guest.sh ix-serial 100 $W/stacks/idx-serial ifindex:reuse &
for s in ref integ; do
 tests/arostcp/run-guest.sh nx-$s 150 $(st $s) fionread ifxE:tables ifxF:frag ifxG:rs &
done
tests/arostcp/run-guest.sh own-integ 100 $W/stacks/integ own-now own-grd ownget-now ownget-grd ownpair-now ownpair-grd &
wait; echo CHAIN DONE
