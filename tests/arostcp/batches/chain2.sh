cd ~/aros-mdns; W=$PWD/.work; R=~/aros-hostedsmp-runs-claude
while pgrep -f "chain.sh" >/dev/null; do sleep 3; done
export BIN=$W/bin-shard GUEST_NET=2
S="env SMP_LAYER=$R/layers/smp-m4 SMP_BOOT=$R/artifacts-m4/AROSBootstrap RUNON=$R/artifacts-m4/guest-tools/RunOn NET_CPUS=1 TEST_CPUS=0,2,3"
L=; for t in addrflags6 dnsanswer getifaddrs ifname iovec mcastgone nd6limits pktinfo protocols rio6; do L="$L cunit-net-$t"; done
L="$L poolA:0 cunit-net-sendmem poolB:0 cunit-net-socket cunit-net-tcpinfo poolC:0 cunit-net-timers poolD:20"
st() { [ $1 = ref ] && echo ref || echo $W/stacks/$1; }
for k in 1 2 3; do for s in ref integ; do tests/arostcp/run-guest.sh sh-$s-$k 480 $(st $s) $L & done; done; wait
for s in ref integ; do $S tests/arostcp/run-guest.sh shs-$s-1 480 $(st $s) $L & done; wait
echo CHAIN2 DONE
