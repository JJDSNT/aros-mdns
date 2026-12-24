#!/bin/bash
# each program's result on m68k, only of guests whose run is valid and ended
cd ~/aros-mdns/.work/runs
for r in m5n-1 m5n-x m5n-sendmem m5r-{0,1,2,3} m5r-t m5s-ndm m5s-a m5t-nd m5t-route-a m5t-route-b m5u-{0,1,2,3,4}; do
	v=$r/verdict.txt; [ -s $v ] || { echo "missing $r" >&2; continue; }
	tail -1 $v | grep -q "INVALID\|UNFINISHED" && { echo "not valid: $r" >&2; continue; }
	grep "^[A-Z]* *cunit-" $v | sed "s/$/ [$r]/"
done
