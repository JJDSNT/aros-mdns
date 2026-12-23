#!/bin/sh
# build-stack.sh TREE BUILD OUT [PATCH...] - build AROSTCP (core and every
# module) from TREE, with the test-only PATCHes of fault/ applied for the
# time of the build, and stage it in OUT for run-guest.sh. TREE must be clean
# and is left as it was: the patches never reach a commit of it. BUILD is the
# configured build directory of TREE (your own: aros-sdk POLICY.md); after a
# build with patches run it again without, so BUILD holds the plain stack.
set -eu
[ -n "${QUAL_SCRIPTS:-}" ] || exec "$(dirname "$0")/frozen.sh" "$0" "$@"
tree=$1; build=$2; out=$3; shift 3
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd)
[ -z "$(git -C "$tree" status --porcelain)" ] || { echo "$tree is not clean" >&2; exit 2; }
[ ! -e "$out" ] || { echo "$out exists" >&2; exit 2; }
undo() {
	find "$tree/workbench/network" -name '*.rej' -delete
	for p in $(git -C "$tree" diff --name-only); do git -C "$tree" checkout -q -- "$p"; done
	# files a patch made: the tree was clean, untracked ones included
	git -C "$tree" clean -fdq -- workbench/network
}
patches=$*
trap undo EXIT INT TERM
for p in "$@"; do patch -d "$tree" -p1 -F3 -s --no-backup-if-mismatch < "$here/fault/$p"; done
b=workbench-network-stacks-arostcp
set -- network-includes-copy $b-bsdsocket-quick
for m in admin demo inet inet6 netconfig packet resolver transport; do set -- "$@" $b-modules-$m-quick; done
mkdir -p "$out"
for t in "$@" $b-services-dhcp-quick; do
	make -C "$build" "$t" >> "$out/build.log" 2>&1 || { echo "$t failed: $out/build.log" >&2; exit 1; }
done
N=System/Network/AROSTCP
mkdir -p "$out/$N"
cp -r "$build/bin/linux-x86_64/AROS/$N/C" "$build/bin/linux-x86_64/AROS/$N/Libs" "$out/$N/"
{ git -C "$tree" rev-parse HEAD; git -C "$tree" diff | sha256sum; (cd "$out" && find "$N" -type f -exec sha256sum {} +); } > "$out/manifest.txt"
echo "$out built"
{ echo "origin=$(git -C "$tree" rev-parse HEAD)"; echo "branch=$(git -C "$tree" branch --show-current)"
  echo "patches=$patches"; echo "scripts=$QUAL_SCRIPTS"; } > "$out/origin.txt"
