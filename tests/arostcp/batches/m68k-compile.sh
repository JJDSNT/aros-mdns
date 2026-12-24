#!/bin/bash
# m68k-compile.sh BASE FILE...: compiles bsdsocket files of BASE and of the tree for m68k, compares warnings. No execution.
T=~/AROS-sdk-d02e9b6-claude; N=workbench/network/stacks/AROSTCP/bsdsocket; P=~/aros-sdk/amiga-m68k/current; O=~/aros-mdns/.work/m68k/$(git -C $T rev-parse --short HEAD); base=$1; shift
rm -rf $O; mkdir -p $O/old; git -C $T archive $base $N workbench/network/common/include | tar x -C $O/old
for v in new old; do D=$T; [ $v = old ] && D=$O/old; for f; do o=$O/$v-$(basename $f)
(cd $D/$N && taskset -c 4-7 nice $P/bin/m68k-aros-gcc -c -O2 -std=gnu99 -Wall -Wno-uninitialized -Wno-parentheses -I$D/workbench/network/common/include -idirafter . -idirafter ./protos -DDIRECTED_BROADCAST -DENABLE_MULTICAST -DENABLE_FDLIBRARY -DAMITCP -DKERNEL -DENABLE_SYSCTL -DINET6 -D_XOPEN_SOURCE=600 -D__BSD_VISIBLE=1 -o $o.o $f.c > $o.log 2>&1; echo $? > $o.rc); done; done
for f; do b=$(basename $f); echo "$f: before rc $(cat $O/old-$b.rc), now rc $(cat $O/new-$b.rc)$(diff <(sed 's/:[0-9]*:[0-9]*:/:/' $O/old-$b.log | grep warning: | sort) <(sed 's/:[0-9]*:[0-9]*:/:/' $O/new-$b.log | grep warning: | sort) | grep '^>' | cut -c1-160)"; done; grep -h " error" $O/*.log | sort | uniq -c | head
