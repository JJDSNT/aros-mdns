#!/bin/sh
# run-guest.sh NAME TIMEOUT_S STACK TEST... - boot the current hosted x86_64
# pair as an overlay and run socket tests (programs of .work/bin, PROGRAM or
# PROGRAM:ARGUMENT) in it.
# STACK: "ref" for the pair's own AROSTCP, or a build's AROS directory whose
# System/Network/AROSTCP and Libs/bsdsocket-side files replace it.
# A private user and mount namespace; no TAP. From run-aros.sh of
# aros-websockets. Leaves .work/runs/NAME/{upper/out,serial.log,manifest.txt}.
# Optional: GUEST_NET=1  its own network namespace too, with a tap aros0
#           (eth0 192.168.166.2); GUEST_NET=2  and aros1 (eth1 192.168.167.2).
#           With 2 the device has two openers and sana_down() sends no
#           S2_OFFLINE: down/up defects show with 1 only;
#           GENERAL="LINES" appended to the stack's general.config;
#           INTERFACES="LINES" appended to its interfaces (with GUEST_NET);
#           NO_STACK=1  the stack is not started;
#           SMP_LAYER=DIR SMP_BOOT=FILE  a hosted SMP guest (a layer over the
#           pair and its AROSBootstrap, of aros-hostedSMP, read only);
#           RUNON=FILE NET_CPUS=LIST TEST_CPUS=LIST  its RunOn command: the
#           stack and the tests on those CPUs (else all are on CPU 0).
set -eu
repo=$(CDPATH= cd -P -- "$(dirname -- "$0")/../.." && pwd)
W=$repo/.work; bin=${BIN:-$W/bin}; name=$1; t=$2; stack=$3; shift 3
pair=$(realpath -e "$HOME/aros-sdk/hosted-x86_64/current"); image=$pair/guest
run=$W/runs/$name
[ ! -e "$run" ] || { echo "$run exists" >&2; exit 2; }
# (du cannot read the work directories of guests running beside this one)
"$HOME/aros-sdk/tools/disk-check.sh" "$W" 2>/dev/null || { echo "disk-check failed" >&2; exit 1; }
# in every result file: what is not of this very run is not taken for its result
id=$(cat /proc/sys/kernel/random/uuid)
mkdir -p "$run/inputs/C" "$run/inputs/S" "$run/inputs/out" "$run/upper" "$run/ovl-work" "$run/merged"
N=System/Network/AROSTCP
mkdir -p "$run/inputs/$N/db"
if [ "$stack" != ref ]; then
	(cd "$stack" && find "$N" -type f ! -path '*/db/*' -exec cp --parents {} "$run/inputs/" \;)
fi
{ cat "$image/$N/db/general.config"; printf '%s\n' "${GENERAL:-}"; } > "$run/inputs/$N/db/general.config"
if [ "${GUEST_NET:-0}" != 0 ]; then
	{ cat "$image/$N/db/interfaces"
	  echo 'eth0 DEV=DEVS:Networks/tap.device UNIT=0 IP=192.168.166.2 NETMASK=255.255.255.0 UP'
	  [ "$GUEST_NET" != 2 ] || echo 'eth1 DEV=DEVS:Networks/tap.device UNIT=1 IP=192.168.167.2 NETMASK=255.255.255.0 UP'
	  printf '%s' "${INTERFACES:+$INTERFACES
}"
	} > "$run/inputs/$N/db/interfaces"
fi
{
	printf 'FailAt 21\nStack 262144\n'
	if [ -z "${NO_STACK:-}" ]; then
		[ -z "${NET_CPUS:-}" ] || printf 'C:RunOn CPUS=%s ' "$NET_CPUS"
		printf 'Execute SYS:%s/S/startnet\nWait %s\n' "$N" "${SETTLE:-3}"
	fi
	printf 'CD SYS:out\n'
	for p in "$@"; do
		a=; case $p in *:*) a=" ${p#*:}"; p=${p%%:*};; esac
		cp "$bin/$p" "$run/inputs/C/"
		if [ -n "${TEST_CPUS:-}" ]; then echo "C:RunOn >SYS:out/$p.txt CPUS=$TEST_CPUS C:$p$a"
		else echo "C:$p >SYS:out/$p.txt$a"; fi
		echo "Echo \"rc \$RC $id\" >SYS:out/$p.rc"
	done
	printf 'Echo "done %s" >SYS:out/done.log\nShutdown\n' "$id"
} > "$run/inputs/S/run"
printf 'Run >NIL: Execute S:run\n' > "$run/inputs/S/User-Startup"
[ -z "${RUNON:-}" ] || cp "$RUNON" "$run/inputs/C/RunOn"
if [ -n "${SMP_LAYER:-}" ]; then
	mkdir -p "$run/inputs/boot/linux"
	cp "$SMP_BOOT" "$run/inputs/boot/linux/AROSBootstrap"
	image=$SMP_LAYER:$image
fi
{ echo "run_id=$id"; echo "pair=$pair"; echo "stack=$stack"; echo "guest_net=${GUEST_NET:-0}"; echo "smp=${SMP_LAYER:-no} net_cpus=${NET_CPUS:-} test_cpus=${TEST_CPUS:-}"; (cd "$run/inputs" && find . -type f -exec sha256sum {} + | sort -k2); } > "$run/manifest.txt"
net=; [ "${GUEST_NET:-0}" != 0 ] && net=--net
unshare --user --map-current-user --keep-caps --mount $net sh -eu -c '
	if [ -n "$4" ]; then
		ip link set lo up; ip tuntap add dev aros0 mode tap
		ip addr add 192.168.166.1/24 dev aros0; ip link set aros0 up
		ip tuntap add dev aros1 mode tap
		ip addr add 192.168.167.1/24 dev aros1; ip link set aros1 up
	fi
	mount -t overlay overlay -o "lowerdir=$1/inputs:$2,upperdir=$1/upper,workdir=$1/ovl-work" "$1/merged"
	cd "$1/merged"; rc=0
	timeout -k 5 "$3" xvfb-run -a boot/linux/AROSBootstrap > "$1/serial.log" 2>&1 || rc=$?
	cd /; umount "$1/merged" 2>/dev/null || umount -l "$1/merged"
	echo "bootstrap_rc=$rc" >> "$1/manifest.txt"
' sh "$run" "$image" "$t" "$net"
rm -rf "$run/ovl-work" "$run/merged"
[ -f "$run/upper/out/done.log" ] && echo "$name complete" || { echo "$name did NOT complete" >&2; exit 1; }
