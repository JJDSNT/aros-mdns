#!/bin/bash
# validcheck.sh NAME TREE BIN - the infrastructure tested in guests, with controls
# that have to pass and controls that must not. BIN is of build-tests.sh. The
# logic alone: test_valid.py, test_summary.py. About a minute. With SMP="SMP_LAYER=...
# SMP_BOOT=... RUNON=... NET_CPUS=1 TEST_CPUS=0,2,3" two of them on SMP as well.
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd); W=$(cd -P "$here/../../.work" && pwd)
n=$1; export BIN=$W/validcheck-$n; mkdir "$BIN"
"$here/test_summary.py"; "$here/test_valid.py"
"$here/build-probe.sh" "$2" "$BIN/validcheck" validcheck.c
cp "$3/cunit-net-dnsid" "$BIN/"
g() { local c=$1; shift; "$here/run-guest.sh" "$n-$c" 40 ref "$@" > "$W/$n-$c.log" 2>&1 || true; }
g good  validcheck:good cunit-net-dnsid &
ALSO=cunit-net-dnsid g child validcheck:child &
g error validcheck:error &
g silent validcheck:silent &
g need  validcheck:need &
g short validcheck:short &
g phase validcheck:phase &
g hang  validcheck:hang &
ALSO=cunit-net-dnsid g nochild validcheck:good &
g overwrite validcheck:overwrite validcheck-other=validcheck:good &
if [ -n "${SMP:-}" ]; then
	( export $SMP; g smpgood validcheck:good cunit-net-dnsid ) &
	( export $SMP; g smpshort validcheck:short ) &
fi
# an input changed under a run whose programs all pass
g changed validcheck:slow cunit-net-dnsid &
( for i in $(seq 300); do [ -f "$W/runs/$n-changed/sums-before.txt" ] && break; sleep .1; done; sleep 4
  echo "# changed" >> "$W/runs/$n-changed/inputs/System/Network/AROSTCP/db/general.config" ) &
wait
g missing nosuchprogram cunit-net-dnsid
bad=0
while read -r c want why; do
	[ -n "$c" ] || continue
	v=$W/runs/$n-$c/verdict.txt; got=$(tail -1 "$v" 2>/dev/null)
	if [ "$got" = "RUN $want" ] && grep -qF -- "$why" "$v"; then echo "as expected  $c: $want ($why)"
	else echo "NOT DETECTED $c: '$got', wanted $want ($why)"; bad=1; fi
done <<X
good PASS load 10
${SMP:+smpgood PASS cunit-net-dnsid: 3 tests
smpshort INVALID 7 of 10}
child PASS cunit-net-dnsid:
error FAIL returned 5
silent INVALID declared no work
need INVALID needs eth9
short INVALID 7 of 10
phase INVALID phase after did not end
hang UNFINISHED did not return
nochild INVALID was to be started by a probe
overwrite INVALID wrote over what is tested
changed INVALID inputs changed
missing INVALID nosuchprogram
X
# and none of it is counted as the stack's: the one with a CUnit program that passed
"$here/summary.sh" "$n" > "$W/$n.txt" || true
grep -E '^(INVALID +cunit|PROGRAMS)' "$W/$n.txt"
# a run is not touched by an edit of the scripts: it ran from the copy
grep -h '^scripts=' "$W/runs/$n-good/manifest.txt"
[ ! -w "$here/run-guest.sh" ] || { echo "the copy can be written"; bad=1; }
[ $bad = 0 ] && echo "validcheck: as expected"
exit $bad
