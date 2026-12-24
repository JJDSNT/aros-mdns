cd ~/aros-mdns; W=$PWD/.work
while pgrep -f "poolmatrix.sh pms? sequence" >/dev/null; do sleep 3; done
export BIN=$W/bin-q
tests/arostcp/poolmatrix.sh ps split ref $W/stacks/integ
echo SPLIT DONE
