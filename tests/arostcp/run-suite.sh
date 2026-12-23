#!/bin/bash
# run-suite.sh NAME STACK [SHARDS] [TIMEOUT_S] - every built cunit-net test,
# split over parallel guests, each with two private taps. Tests that stop or
# reconfigure the stack or step the clock are together in the last one.
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(cd "$(dirname "$0")" && pwd); W=$here/../../.work
name=$1; stack=$2; n=${3:-5}; t=${4:-500}
special='cunit-net-(mod.*|adminmod|demand|netconfig|clockstep|packetmod|resolvermod|config|addrsig|ifgone|ndstate6)'
all=$(cd "${BIN:-$W/bin}" && ls cunit-net-* | grep -v '\.log$')
rest=($(echo "$all" | grep -vxE "$special"))
for ((i = 0; i < n; i++)); do
	s=(); for ((j = i; j < ${#rest[@]}; j += n)); do s+=("${rest[j]}"); done
	GUEST_NET=2 "$here/run-guest.sh" "$name-$i" "$t" "$stack" "${s[@]}" &
done
GUEST_NET=2 "$here/run-guest.sh" "$name-x" "$t" "$stack" $(echo "$all" | grep -xE "$special") &
# what takes an interface down, with one interface: its device goes offline
GUEST_NET=1 "$here/run-guest.sh" "$name-one" "$t" "$stack" $(for p in ifupdown addr6 cmsg arpqueue; do echo "$all" | grep -x "cunit-net-$p"; done) &
wait
[ "$stack" = ref ] || export SKIPS=${SKIPS-$here/skips.txt}
"$here/summary.sh" "$name" $([ "$stack" = ref ] && echo "$here/control.txt")
