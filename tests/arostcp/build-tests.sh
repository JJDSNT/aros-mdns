#!/bin/sh
# build-tests.sh AROS_TREE [TEST...] - CUnit and the tree's socket tests
# (default: all), with the current hosted x86_64 pair, into .work/bin
# (or BIN=DIR, which run-guest.sh and run-suite.sh take as well). A test of
# getifaddrs() needs a build's libnet.a and header, which the pair has not:
# NETLIB=DIR with lib/libnet.a and include/ifaddrs.h. TARGET=m68k: with the
# amiga-m68k pair, for run-m68k.sh, into .work/bin-m68k; tests of
# getifaddrs() are left out unless NETLIB is given, and said so.
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
repo=$(CDPATH= cd -P -- "$(dirname -- "$0")/../.." && pwd)
tree=$1; shift
W=$repo/.work
case ${TARGET:-x86_64} in
x86_64) pair=$HOME/aros-sdk/hosted-x86_64/current; pre=x86_64-aros-; lib=$W/cunit; bin=${BIN:-$W/bin};;
m68k) pair=$HOME/aros-sdk/amiga-m68k/current; pre=m68k-aros-; lib=$W/cunit-m68k; bin=${BIN:-$W/bin-m68k}; : "${NETLIB:=none}";;
*) echo "TARGET: x86_64 or m68k" >&2; exit 2;;
esac
export LIB=$lib
export CC="$pair/bin/${pre}gcc"
AR="$pair/bin/${pre}ar"
src=$W/src/cunit-3.5.5
export INC="-I$src/CUnit"
mkdir -p "$bin" "$W/src" "$LIB"
if [ ! -f "$LIB/libcunit.a" ]; then
	[ -d "$src" ] || {
		tar xf "$HOME/aros-sdk/ports-sources/cunit-3.5.5.tar.bz2" -C "$W/src"
		(cd "$src" && patch -s -f -p1 < "$tree/compiler/cunit/cunit-3.5.5-aros.diff")
	}
	sed -e 's/@CUNIT_VERSION@/3.5.5/;s/@CUNIT_RELEASE@/cunity/;s/@CUNIT_VERSION_MAJOR@/3/;s/@CUNIT_VERSION_MINOR@/5/;s/@CUNIT_VERSION_PATCH@/5/' \
		"$src/CUnit/CUnit/CUnit.h.in" > "$src/CUnit/CUnit/CUnit.h"
	rm -f "$LIB"/*.o
	for f in Basic Automated Framework Console CI; do ls "$src/CUnit/Sources/$f"/*.c; done |
		xargs -P"$(nproc)" -I{} sh -c 'cd "$1" && $CC -O2 -w $INC -c "$2"' sh "$LIB" {}
	"$AR" rcs "$LIB/libcunit.a" "$LIB"/*.o
fi
{ echo "origin=$(git -C "$tree" rev-parse HEAD)"; echo "changes=$(git -C "$tree" status --porcelain | wc -l)"; echo "scripts=$QUAL_SCRIPTS"; echo "pair=$(realpath "$pair")"; } > "$bin/origin.txt"
$CC -O2 -Wall $INC -c -o "$bin/honest.o" "$repo/tests/arostcp/honest.c"
cd "$tree/developer/debug/test/net/socket"
[ $# -gt 0 ] || set -- $(ls cunit-net-*.c | sed 's/\.c$//')
if [ "${NETLIB:-}" = none ]; then
	k=; for x; do if grep -q "<ifaddrs.h>" "$x.c"; then echo "left out, needs NETLIB: $x"; else k="$k $x"; fi; done; set -- $k
fi
export HONEST="$bin/honest.o -Wl,--wrap=CU_assertImplementation,--wrap=CU_basic_run_tests"
export W bin; export NETLIB=${NETLIB:-$W/at-m02}
printf '%s\n' "$@" | xargs -P"$(nproc)" -I{} sh -c \
	'grep -q "<ifaddrs.h>" "$1.c" && net="-I$NETLIB/include $NETLIB/lib/libnet.a"; $CC -O2 -Wall -Wno-unused-function $INC -o "$bin/$1" "$1.c" $HONEST "$LIB/libcunit.a" -lposixc ${net:-} > "$bin/$1.log" 2>&1 || { echo "FAIL $1"; exit 1; }' sh {}
echo "built $# tests"
