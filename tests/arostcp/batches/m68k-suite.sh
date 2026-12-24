#!/bin/bash
# m68k-suite.sh NAME STACK [SHARDS]: every m68k test, in parallel emulated Amigas
cd ~/aros-mdns; n=${3:-6}; all=($(ls .work/bin-m68k | grep '^cunit-net-' | grep -v '\.log$'))
sp='cunit-net-(mod.*|adminmod|demand|netconfig|clockstep|packetmod|resolvermod|config|addrsig|ifgone|ndstate6)'
rest=($(printf '%s\n' "${all[@]}" | grep -vxE "$sp"))
for ((i=0;i<n;i++)); do s=(); for ((j=i;j<${#rest[@]};j+=n)); do s+=("${rest[j]}"); done; tests/arostcp/run-m68k.sh $1-$i 900 $2 "${s[@]}" >/dev/null 2>&1 & done
tests/arostcp/run-m68k.sh $1-x 900 $2 $(printf '%s\n' "${all[@]}" | grep -xE "$sp") >/dev/null 2>&1 & wait
tests/arostcp/summary.sh $1 > .work/$1.txt; tail -3 .work/$1.txt; grep "^FAIL\|^UNF\|^INV" .work/$1.txt | cut -c1-200
