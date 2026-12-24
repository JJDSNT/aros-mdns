#!/bin/bash
# m68k-net.sh NAME STACK [SHARDS]: every m68k test, a network board in each emulated Amiga; the slowest tests in guests of their own
cd ~/aros-mdns; export GUEST_NET=1 BIN=$PWD/.work/bin-m68k-i6; n=${3:-3}; all=($(ls .work/bin-m68k-i6 | grep '^cunit-net-' | grep -v '\.log$\|sendwhy\|sendmem\|tcpinfo'))
sp='cunit-net-(mod.*|adminmod|demand|netconfig|clockstep|packetmod|resolvermod|config|addrsig|ifgone|ndstate6)'
rest=($(printf '%s\n' "${all[@]}" | grep -vxE "$sp"))
for ((i=0;i<n;i++)); do s=(); for ((j=i;j<${#rest[@]};j+=n)); do s+=("${rest[j]}"); done; tests/arostcp/run-m68k.sh $1-$i 900 $2 "${s[@]}" >/dev/null 2>&1 & done
for p in sendmem tcpinfo; do tests/arostcp/run-m68k.sh $1-$p 1100 $2 cunit-net-$p >/dev/null 2>&1 & done
tests/arostcp/run-m68k.sh $1-x 900 $2 $(printf '%s\n' "${all[@]}" | grep -xE "$sp") >/dev/null 2>&1 & wait
tests/arostcp/summary.sh $1 > .work/$1.txt; tail -3 .work/$1.txt; grep "^FAIL\|^UNF\|^INV" .work/$1.txt | cut -c1-200
