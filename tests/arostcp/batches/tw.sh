cd ~/aros-mdns; W=$PWD/.work; export BIN=$W/bin-tw
for m in client server both; do for s in ref sum06 integ; do st=$W/stacks/$s; [ $s = ref ] && st=ref
tests/arostcp/run-guest.sh tw-$m-$s 115 $st poolstat:"idle 300 $m" & done; done; wait; echo TW DONE
