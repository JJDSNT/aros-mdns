#!/bin/sh
# run-guest.sh NAME TIMEOUT_S STACK TEST... - boot the current hosted x86_64
# pair as an overlay and run socket tests (programs of .work/bin, PROGRAM or
# PROGRAM:ARGUMENT) in it.
# STACK: "ref" for the pair's own AROSTCP, or a build's AROS directory whose
# System/Network/AROSTCP and Libs/bsdsocket-side files replace it.
# A TEST may be ALIAS=PROGRAM[:ARGUMENT]: the same program more than once.
# A private user and mount namespace; no TAP. From run-aros.sh of
# aros-websockets. Leaves .work/runs/NAME/{upper/out,serial.log,manifest.txt}.
# Exit status: 0 the load was carried out (tests may have failed: verdict.txt
# and summary.sh say), 1 UNFINISHED, 3 INVALID: no result (valid.py), 2 usage.
# Optional: ALSO="PROGRAM..."  what a test starts itself, copied and checked;
#           GUEST_NET=1  its own network namespace too, with a tap aros0
#           (eth0 192.168.166.2); GUEST_NET=2  and aros1 (eth1 192.168.167.2).
#           With 2 the device has two openers and sana_down() sends no
#           S2_OFFLINE: down/up defects show with 1 only;
#           GENERAL="LINES" appended to the stack's general.config;
#           INTERFACES="LINES" appended to its interfaces (with GUEST_NET);
#           HOST="COMMAND"  runs on the host's end of the taps while the guest
#           does (with GUEST_NET), COMMAND of this directory; host.log;
#           NO_STACK=1  the stack is not started;
#           SMP_LAYER=DIR SMP_BOOT=FILE  a hosted SMP guest (a layer over the
#           pair and its AROSBootstrap, of aros-hostedSMP, read only);
#           RUNON=FILE NET_CPUS=LIST TEST_CPUS=LIST  its RunOn command: the
#           stack and the tests on those CPUs (else all are on CPU 0).
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH= cd -P -- "$(dirname -- "$0")/../.." && pwd)
W=$repo/.work; bin=${BIN:-$W/bin}; name=$1; t=$2; stack=$3; shift 3
pair=$(realpath -e "$HOME/aros-sdk/hosted-x86_64/current"); image=$pair/guest; image0=$image
run=$W/runs/$name
[ ! -e "$run" ] || { echo "$run exists" >&2; exit 2; }
# before anything runs: is all there? A program missing now would only be a
# line in the guest's log later
bad=
for p in "$@" ${ALSO:-}; do p=${p#*=}; p=${p%%:*}; [ -x "$bin/$p" ] || bad="$bad $bin/$p"; done
[ "$stack" = ref ] || [ -f "$stack/System/Network/AROSTCP/C/AROSTCP" ] || bad="$bad $stack(AROSTCP)"
[ -z "${SMP_LAYER:-}" ] || [ -d "$SMP_LAYER" ] || bad="$bad $SMP_LAYER"
[ -z "${HOST:-}" ] || [ -x "$here/${HOST%% *}" ] || bad="$bad $here/${HOST%% *}"
for p in ${SMP_BOOT:-} ${RUNON:-}; do [ -f "$p" ] || bad="$bad $p"; done
for p in unshare xvfb-run python3 sha256sum; do command -v $p >/dev/null || bad="$bad $p"; done
[ -z "$bad" ] || {
	mkdir -p "$run"; printf 'INVALID    guest: not started, missing:%s\nRUN INVALID\n' "$bad" > "$run/verdict.txt"
	echo "$name"; cat "$run/verdict.txt"; exit 3
}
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
		f=${p#*=}; p=${p%%=*}
		cp "$bin/$f" "$run/inputs/C/$p"
		echo "Echo \"start $id\" >SYS:out/$p.start"
		if [ -n "${TEST_CPUS:-}" ]; then echo "C:RunOn >SYS:out/$p.txt CPUS=$TEST_CPUS C:$p$a"
		else echo "C:$p >SYS:out/$p.txt$a"; fi
		echo "Echo \"rc \$RC $id\" >SYS:out/$p.rc"
	done
	# programs that a test starts itself
	for p in ${ALSO:-}; do cp "$bin/$p" "$run/inputs/C/"; done
	printf 'Echo "done %s" >SYS:out/done.log\nShutdown\n' "$id"
} > "$run/inputs/S/run"
printf 'Run >NIL: Execute S:run\n' > "$run/inputs/S/User-Startup"
[ -z "${RUNON:-}" ] || cp "$RUNON" "$run/inputs/C/RunOn"
if [ -n "${SMP_LAYER:-}" ]; then
	mkdir -p "$run/inputs/boot/linux"
	cp "$SMP_BOOT" "$run/inputs/boot/linux/AROSBootstrap"
	image=$SMP_LAYER:$image
fi
{ echo "run_id=$id"; echo "pair=$pair"; echo "stack=$stack"; echo "guest_net=${GUEST_NET:-0}"; echo "smp=${SMP_LAYER:-no} net_cpus=${NET_CPUS:-} test_cpus=${TEST_CPUS:-}"
  echo "scripts=$QUAL_SCRIPTS"; echo "also=${ALSO:-}"; echo "host_command=${HOST:-}"; echo "date=$(date -u +%FT%TZ)"; echo "host=$(uname -r) cpus=$(nproc) load=$(cut -d' ' -f1-3 /proc/loadavg)"
  # of which commits: what build-stack.sh and build-tests.sh left with them
  if [ "$stack" = ref ]; then echo "stack_origin=the pair"; else sed 's/^/stack_/' "$stack/origin.txt" 2>/dev/null || echo "stack_origin=UNKNOWN"; fi
  sed 's/^/tests_/' "$bin/origin.txt" 2>/dev/null || echo "tests_origin=UNKNOWN"
  (cd "$run/inputs" && find . -type f -exec sha256sum {} + | sort -k2); } > "$run/manifest.txt"
# what the guest reads and is not a copy of ours; both lists are checked after
sums() {
	(cd "$run/inputs" && find . -type f -exec sha256sum {} + | sort -k2)
	(cd "$image0" && find boot/linux/AROSBootstrap "$N" Libs -type f -exec sha256sum {} + | sort -k2)
	[ -z "${SMP_LAYER:-}" ] || (cd "$SMP_LAYER" && find . -type f -size -20M -exec sha256sum {} + | sort -k2)
}
sums > "$run/sums-before.txt"
net=; [ "${GUEST_NET:-0}" != 0 ] && net=--net
unshare --user --map-current-user --keep-caps --mount $net sh -eu -c '
	if [ -n "$4" ]; then
		ip link set lo up; ip tuntap add dev aros0 mode tap
		ip addr add 192.168.166.1/24 dev aros0; ip link set aros0 up
		ip tuntap add dev aros1 mode tap
		ip addr add 192.168.167.1/24 dev aros1; ip link set aros1 up
	fi
	if [ -n "$5" ]; then ( cd "$6" && exec timeout "$3" ./$5 ) > "$1/host.log" 2>&1 & fi
	mount -t overlay overlay -o "lowerdir=$1/inputs:$2,upperdir=$1/upper,workdir=$1/ovl-work" "$1/merged"
	cd "$1/merged"; rc=0
	timeout -k 5 "$3" xvfb-run -a boot/linux/AROSBootstrap > "$1/serial.log" 2>&1 || rc=$?
	cd /; umount "$1/merged" 2>/dev/null || umount -l "$1/merged"
	echo "bootstrap_rc=$rc" >> "$1/manifest.txt"
' sh "$run" "$image" "$t" "$net" "${HOST:-}" "$here"
rm -rf "$run/ovl-work" "$run/merged"
sums > "$run/sums-after.txt"
# files of the system that the guest changed or made (its results aside). The
# overlay has a copy of all that it opened for writing: contents are compared
(cd "$run/upper" && find . -type f ! -path './out/*' | sort) | while read -r f; do
	for d in "$run/inputs" ${SMP_LAYER:+"$SMP_LAYER"} "$image0" ""; do [ -z "$d" ] || [ -f "$d/$f" ] && break; done
	[ -n "$d" ] && cmp -s "$d/$f" "$run/upper/$f" || echo "$f"
done > "$run/guest-wrote.txt"
exec "$(dirname "$0")/valid.py" "$run"
