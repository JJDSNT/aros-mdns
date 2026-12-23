#!/bin/bash
# run-ab.sh NAME STACK BOOTS TEST - TEST in BOOTS guests of the control (ref)
# and as many of STACK, one of each in turn under the same load, for what
# fails now and then. JOBS guests at a time (default 4); the environment is
# run-guest.sh's. Then, for each stack, how many of the program's runs
# failed, by test. Few boots do not show that two stacks are alike.
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
here=$(cd "$(dirname "$0")" && pwd); W=$here/../../.work
name=$1; stack=$2; n=$3; t=$4; export GUEST_NET=${GUEST_NET:-2}
for ((i = 1; i <= n; i++)); do echo "ref $i ref"; echo "new $i $stack"; done |
	xargs -P"${JOBS:-4}" -L1 bash -c '"$0" "$1-$3-$4" 300 "$5" "$2"' "$here/run-guest.sh" "$name" "$t" 
for k in ref new; do
	echo "$k: $(cat "$W"/runs/"$name-$k"-*/upper/out/"$t.txt" | tr -d '\r' | awk '/^ +Tests +:/ { n++; if ($4) f++ } END { print f + 0 " of " n " runs with a failure" }')"
	grep -hE '^ +[0-9]+\. ' "$W"/runs/"$name-$k"-*/upper/out/"$t.txt" | tr -d '\r' | sort | uniq -c
done
