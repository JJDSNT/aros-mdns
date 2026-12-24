T=~/AROS-sdk-d02e9b6-claude; B=~/aros-build-sdk-d02e9b6-claude; W=~/aros-mdns/.work; cd ~/aros-mdns/tests/arostcp
git -C $T switch -q --detach upstream/master && ./build-stack.sh $T $B $W/stacks/ref-dump inventory-dump.patch
for b in 1-prefix6 2-ifconf 3-inventory; do git -C $T switch -q claude/at-m01-$b && ./build-stack.sh $T $B $W/stacks/m01-$b && BIN=$W/bin-m01-$b ./build-tests.sh $T; done
git -C $T switch -q claude/arostcp-at-m01 && ./build-stack.sh $T $B $W/stacks/m01-sum && BIN=$W/bin-m01-sum ./build-tests.sh $T
for f in $(cd $W/stacks/m01-sum; find System -type f); do cmp -s $W/stacks/m01-sum/$f $W/stacks/inv/$f || echo "differs from inv: $f"; done
grep -c "warning:" $W/stacks/m01-*/build.log
