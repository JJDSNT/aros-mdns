#!/bin/bash
# poolmatrix.sh NAME PART STACK... - AT-P01, AT-P02: the mbuf pool under the same
# load on each STACK (ref or an OUT of build-stack.sh), every guest of a part at
# the same time. BIN has poolstat and the cunit-net tests. PART:
#   close     300 connections closed by the client, the server, or both at once
#   exhaust   cunit-net-sendmem, which takes the whole pool; during, and 70 s on
#   sequence  the suite's order in which tcpinfo and timers failed: snapshots
#             before and after each of the programs that matter (ROUNDS, 3)
#   split     tcpinfo watched, right after sendmem and without it, with two
#             interfaces (whose reads hold buffers) and with none
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd)
name=$1; part=$2; shift 2
g() { "$here/run-guest.sh" "$@" || true; }
for s in "$@"; do
	k=$(basename "$s")
	case $part in
	close) for m in client server both; do g "$name-$m-$k" 115 "$s" poolstat:"idle 300 $m" & done;;
	exhaust) ALSO=cunit-net-sendmem g "$name-exhaust-$k" 160 "$s" during=poolstat:"during C:cunit-net-sendmem" after=poolstat:"70 10" &;;
	split)
		for net in 0 2; do
			ALSO=cunit-net-tcpinfo GUEST_NET=$net g "$name-alone$net-$k" 420 "$s" tcp=poolstat:"during C:cunit-net-tcpinfo" &
			ALSO=cunit-net-tcpinfo GUEST_NET=$net g "$name-after$net-$k" 420 "$s" cunit-net-sendmem tcp=poolstat:"during C:cunit-net-tcpinfo" &
		done;;
	sequence)
		for r in $(seq "${ROUNDS:-3}"); do
			GUEST_NET=2 g "$name-seq$r-$k" 560 "$s" $(printf 'cunit-net-%s ' addrflags6 dnsanswer getifaddrs ifname iovec mcastgone nd6limits pktinfo protocols rio6) \
				p1=poolstat:0 cunit-net-sendmem p2=poolstat:0 cunit-net-socket p3=poolstat:0 \
				cunit-net-tcpinfo p4=poolstat:0 cunit-net-timers p5=poolstat:0 &
		done;;
	esac
done
wait
