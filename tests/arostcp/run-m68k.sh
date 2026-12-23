#!/bin/sh
# run-m68k.sh NAME TIMEOUT_S STACK TEST... - as run-guest.sh, on an emulated
# Amiga: the current amiga-m68k pair's image as an overlay, in Amiberry. TEST:
# programs of .work/bin-m68k (or BIN=DIR), PROGRAM or PROGRAM:ARGUMENT, built
# with TARGET=m68k. STACK: "ref", or a directory of build-stack.sh's form.
# No network board: only the loopback is there. The same manifest, checks and
# judge (valid.py), and the same exit status.
# Optional: CPU=68030, FAST=64 (MB of Zorro III memory), GENERAL="LINES";
# NO_STACK=1; EMU=DIR of the unpacked Amiberry AppImage.
# An emulator is not an Amiga: what it shows of byte order, of 32 bits and of
# the logic holds; times do not.
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd); W=$(cd -P "$here/../../.work" && pwd)
bin=${BIN:-$W/bin-m68k}; name=$1; t=$2; stack=$3; shift 3
pair=$(realpath -e "$HOME/aros-sdk/amiga-m68k/current"); image=$pair/guest; emu=${EMU:-$HOME/emu/amiberry-dl/squashfs-root}
run=$W/runs/$name; N=System/Network/AROSTCP
[ ! -e "$run" ] || { echo "$run exists" >&2; exit 2; }
bad=
for p in "$@"; do p=${p%%:*}; [ -f "$bin/$p" ] || bad="$bad $bin/$p"; done
[ "$stack" = ref ] || [ -f "$stack/$N/C/AROSTCP" ] || bad="$bad $stack(AROSTCP)"
[ -x "$emu/AppRun" ] || bad="$bad $emu/AppRun"
for p in unshare Xvfb python3 sha256sum; do command -v $p >/dev/null || bad="$bad $p"; done
[ -z "$bad" ] || {
	mkdir -p "$run"; printf 'INVALID    guest: not started, missing:%s\nRUN INVALID\n' "$bad" > "$run/verdict.txt"
	echo "$name"; cat "$run/verdict.txt"; exit 3
}
"$HOME/aros-sdk/tools/disk-check.sh" "$W" 2>/dev/null || { echo "disk-check failed" >&2; exit 1; }
id=$(cat /proc/sys/kernel/random/uuid)
mkdir -p "$run/inputs/C" "$run/inputs/S" "$run/inputs/out" "$run/inputs/$N/db" "$run/upper" "$run/ovl-work" "$run/merged" "$run/home"
mkdir -m 700 "$run/xdg"
[ "$stack" = ref ] || (cd "$stack" && find "$N" -type f ! -path '*/db/*' -exec cp --parents {} "$run/inputs/" \;)
{ cat "$image/$N/db/general.config"; printf '%s\n' "${GENERAL:-}"; } > "$run/inputs/$N/db/general.config"
{
	printf 'FailAt 21\nStack 262144\n'
	[ -n "${NO_STACK:-}" ] || printf 'Execute SYS:%s/S/startnet\nWait %s\n' "$N" "${SETTLE:-5}"
	printf 'CD SYS:out\n'
	for p in "$@"; do
		a=; case $p in *:*) a=" ${p#*:}"; p=${p%%:*};; esac
		cp "$bin/$p" "$run/inputs/C/$p"
		echo "Echo \"start $id\" >SYS:out/$p.start"
		echo "C:$p >SYS:out/$p.txt$a"
		echo "Echo \"rc \$RC $id\" >SYS:out/$p.rc"
	done
	printf 'Echo "done %s" >SYS:out/done.log\n' "$id"
} > "$run/inputs/S/run"
printf 'Run >NIL: Execute S:run\n' > "$run/inputs/S/User-Startup"
{ echo "run_id=$id"; echo "pair=$pair"; echo "stack=$stack"; echo "emulator=$emu cpu=${CPU:-68030} fast=${FAST:-64} fpu=0"
  echo "scripts=$QUAL_SCRIPTS"; echo "also="; echo "date=$(date -u +%FT%TZ)"; echo "host=$(uname -r) cpus=$(nproc) load=$(cut -d' ' -f1-3 /proc/loadavg)"
  if [ "$stack" = ref ]; then echo "stack_origin=the pair"; else sed 's/^/stack_/' "$stack/origin.txt" 2>/dev/null || echo "stack_origin=UNKNOWN"; fi
  sed 's/^/tests_/' "$bin/origin.txt" 2>/dev/null || echo "tests_origin=UNKNOWN"
  (cd "$run/inputs" && find . -type f -exec sha256sum {} + | sort -k2); } > "$run/manifest.txt"
sums() {
	(cd "$run/inputs" && find . -type f -exec sha256sum {} + | sort -k2)
	(cd "$image" && find boot "$N" Libs -type f -exec sha256sum {} + | sort -k2)
}
sums > "$run/sums-before.txt"
unshare --user --map-current-user --keep-caps --mount --pid --fork --net --kill-child sh -eu -c '
	run=$1; image=$2; t=$3; emu=$4; cpu=$5; fast=$6
	mount -t overlay overlay -o "lowerdir=$run/inputs:$image,upperdir=$run/upper,workdir=$run/ovl-work" "$run/merged"
	ip link set lo up
	# its own network and process namespace: display, port and processes go with it
	Xvfb -displayfd 3 3> "$run/display" -screen 0 800x600x24 -nolisten unix -listen tcp -ac > "$run/xvfb.log" 2>&1 &
	i=0; while [ ! -s "$run/display" ] && [ $i -lt 100 ]; do sleep 0.1; i=$((i + 1)); done
	export DISPLAY=127.0.0.1:$(cat "$run/display") XDG_RUNTIME_DIR=$run/xdg SDL_VIDEODRIVER=x11 HOME=$run/home
	unset WAYLAND_DISPLAY
	"$emu/AppRun" --log -G -r "$image/boot/amiga/aros-rom.bin" -K "$image/boot/amiga/aros-ext.bin" --model A3000 \
		-s cpu_type=$cpu -s cpu_model=$cpu -s fpu_model=0 -s cpu_speed=max -s cpu_compatible=false -s chipmem_size=4 \
		-s z3mem_size=$fast -s sound_output=none -s serial_port=TCP://127.0.0.1:17400 \
		-s "filesystem2=rw,DH0:System:$run/merged,10" > "$run/amiberry.log" 2>&1 &
	python3 -I - "$run/serial.log" <<"P" &
import socket, sys, time
for _ in range(200):
    try:
        s = socket.create_connection(("127.0.0.1", 17400), 1); s.settimeout(None); break
    except OSError:
        time.sleep(.2)
else:
    sys.exit(1)
with open(sys.argv[1], "wb") as f:
    while (b := s.recv(4096)):
        f.write(b); f.flush()
P
	i=0; while [ ! -s "$run/upper/out/done.log" ] && [ $i -lt $((t * 2)) ]; do sleep 0.5; i=$((i + 1)); done
	sleep 1; echo "seconds=$((i / 2))" >> "$run/manifest.txt"
' sh "$run" "$image" "$t" "$emu" "${CPU:-68030}" "${FAST:-64}" || true
chmod -R u+rwx "$run/ovl-work" 2>/dev/null || true
rm -rf "$run/ovl-work" "$run/merged" "$run/home" "$run/xdg"
sums > "$run/sums-after.txt"
(cd "$run/upper" && find . -type f ! -path './out/*' | sort) | while read -r f; do
	for d in "$run/inputs" "$image" ""; do [ -z "$d" ] || [ -f "$d/$f" ] && break; done
	[ -n "$d" ] && cmp -s "$d/$f" "$run/upper/$f" || echo "$f"
done > "$run/guest-wrote.txt"
exec "$here/valid.py" "$run"
