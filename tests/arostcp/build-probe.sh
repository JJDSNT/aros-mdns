#!/bin/sh
# build-probe.sh TREE OUT SOURCE.c... [-- LIBRARY...] - a probe of this directory,
# with the current pair, the tree's socktest.h and CUnit, NETLIB as in
# build-tests.sh; OUT.origin.txt says of what. TARGET=m68k: with the amiga-m68k
# pair, for run-m68k.sh; without libnet.a unless NETLIB is given.
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd); W=$(cd -P "$here/../../.work" && pwd)
tree=$1; out=$2; shift 2
T=$tree/developer/debug/test/net/socket; C=$W/src/cunit-3.5.5/CUnit; 
case ${TARGET:-x86_64} in
x86_64) pair=hosted-x86_64; pre=x86_64-aros-; cunit=$W/cunit; N=${NETLIB:-$W/at-m03};;
m68k) pair=amiga-m68k; pre=m68k-aros-; cunit=$W/cunit-m68k; N=${NETLIB:-};;
*) echo "TARGET: x86_64 or m68k" >&2; exit 2;;
esac
pair=$(realpath -e "$HOME/aros-sdk/$pair/current")
src=; while [ $# -gt 0 ] && [ "$1" != -- ]; do src="$src $here/$1"; shift; done; [ $# = 0 ] || shift
mkdir -p "$(dirname "$out")"
"$pair/bin/${pre}gcc" -O2 -w -D_GNU_SOURCE=1 -D__BSD_VISIBLE=1 ${N:+-I"$N/include"} -I"$here" -I"$T" -I"$C" -I"$C/CUnit/Headers" \
	-I"$C/Headers" -I"$cunit" -o "$out.new" $src "$cunit/libcunit.a" ${N:+"$N/lib/libnet.a"} "$@" -lposixc
mv "$out.new" "$out"
{ echo "pair=$pair"; echo "scripts=$QUAL_SCRIPTS"; echo "tree_commit=$(git -C "$tree" rev-parse HEAD)"; sha256sum $src ${N:+"$N/lib/libnet.a"} "$out"; } > "$out.origin.txt"
