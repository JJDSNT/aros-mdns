#!/bin/bash
# run-after.sh NAME STACK FIRST [TEST...] - each test in a guest of its own,
# right after FIRST: what FIRST leaves behind, and what a test takes for
# granted. After cunit-net-mcastgone, which has the stack read its
# configuration again twice, addresses are being probed (ifstate.c shows
# the state); a test must wait for those it needs, with st_ready_wait() or
# st_ready_wait6(). Nothing waits here in its place: a stack that does not
# come back from a reload has to show. JOBS guests at a time (default 8).
# Without TEST: all but FIRST, and those that need no address or stop, load
# or reconfigure the stack themselves.
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(cd "$(dirname "$0")" && pwd); W=$here/../../.work
name=$1; stack=$2; first=$3; shift 3
no="$first|cunit-net-(skip|mod.*|adminmod|demand|netconfig|clockstep|packetmod|resolvermod|config|sendmem|ifupdown)"
[ $# -gt 0 ] || set -- $(cd "$W/bin" && ls cunit-net-* | grep -v '\.log$' | grep -vxE "$no")
export GUEST_NET=${GUEST_NET:-2}
printf '%s\n' "$@" | xargs -P"${JOBS:-8}" -I{} "$here/run-guest.sh" "$name-{}" 250 "$stack" "$first" {} 
"$here/summary.sh" "$name" $([ "$stack" = ref ] && echo "$here/control.txt")
