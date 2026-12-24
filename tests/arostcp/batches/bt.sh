#!/bin/sh
# bt.sh PROGRAM...: harness programs of tests/arostcp into $BIN
for p in "$@"; do ~/aros-sdk/hosted-x86_64/current/bin/x86_64-aros-gcc -w -O2 -I$HOME/AROS-sdk-d02e9b6-claude/developer/debug/test/net/socket -I$HOME/aros-mdns/.work/src/cunit-3.5.5/CUnit -o $BIN/$p $HOME/aros-mdns/tests/arostcp/$p.c -lposixc || exit 1; done
