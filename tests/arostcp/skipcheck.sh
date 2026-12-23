#!/bin/sh
# skipcheck.sh NAME TREE - checks ST_SKIP()/ST_SKIP_PART() of TREE's socktest.h
# and summary.sh: passed, skipped, partly skipped, failed
# before and after a skip, stopped halfway.
# An existing run NAME is only read again.
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd); W=$here/../../.work
i=0
"$here/test_summary.py"
"$here/test_valid.py"
if [ ! -e "$W/runs/$1-0" ]; then
for c in pass skip part fail failonly late crash silent; do
	i=$((i + 1))
	"$HOME/aros-sdk/hosted-x86_64/current/bin/x86_64-aros-gcc" -O2 -Wall -Wno-unused-function -Wno-pointer-sign \
		-DCASE=$i -I"$2/developer/debug/test/net/socket" -I"$W/src/cunit-3.5.5/CUnit" \
		-o "$W/bin/skipcheck-$c" "$here/skipcheck.c" "$here/honest.c" -Wl,--wrap=CU_assertImplementation,--wrap=CU_basic_run_tests "$W/cunit/libcunit.a" -lposixc
done
"$here/run-guest.sh" "$1-0" 25 ref skipcheck-pass skipcheck-skip skipcheck-part skipcheck-fail skipcheck-failonly skipcheck-late skipcheck-silent skipcheck-crash || true
fi
rc=0; "$here/summary.sh" "$1" > "$W/$1.txt" || rc=$?
cat "$W/$1.txt"
[ "$rc" = 1 ] || { echo "FAILED: the summary's exit status is $rc, not 1"; exit 1; }
while read -r want; do
	want=$(printf %s "$want" | sed "s/guest @/guest $1/")
	grep -qxF -- "$want" "$W/$1.txt" || { echo "FAILED: no line: $want"; exit 1; }
done <<'X'
PASS       skipcheck-pass: 2 run, 2 passed, 0 failed; skipped 0 whole, 0 partly, 0 checks
SKIP       skipcheck-skip: 0 run, 0 passed, 0 failed; skipped 2 whole, 0 partly, 2 checks
PARTIAL    skipcheck-part: 3 run, 3 passed, 0 failed; skipped 1 whole, 2 partly, 4 checks
FAIL       skipcheck-fail: 4 run, 1 passed, 3 failed; skipped 1 whole, 3 partly, 4 checks
FAIL       skipcheck-failonly: 1 run, 0 passed, 1 failed; skipped 1 whole, 1 partly, 2 checks
FAIL       skipcheck-late: 2 run, 1 passed, 1 failed; skipped 0 whole, 1 partly, 1 checks - failed in each run: 0, 1
UNFINISHED skipcheck-crash: 1 run, 1 passed, 0 failed; skipped 0 whole, 0 partly, 0 checks; 1 stopped - no return code of this run; stopped in "hangs", tests after it unknown
PARTIAL    skipcheck-silent: 1 run, 1 passed, 0 failed; skipped 2 whole, 0 partly, 2 checks
PROGRAMS 8: 1 PASS, 2 PARTIAL, 1 SKIP, 3 FAIL, 1 UNFINISHED
QUALIFICATION: NOT PASSED: 3 programs FAIL, 1 programs UNFINISHED, guest @-0 UNFINISHED
X
echo "skipcheck: as expected"
