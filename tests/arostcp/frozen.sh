#!/bin/sh
# frozen.sh SCRIPT [ARG...] - runs SCRIPT of this directory from a read-only copy
# of the whole directory, named by its contents: .work/scripts/ID. The scripts
# here call it on themselves, so a run is not touched by an edit made while it
# is going on, and its manifest (scripts=ID) says exactly what ran. To repeat a
# run with the same scripts, call them in that copy. What a script starts uses
# the same copy (QUAL_SCRIPTS). .work in the copy is a link to the real one.
set -eu
here=$(CDPATH= cd -P -- "$(dirname -- "$0")" && pwd)
W=$(CDPATH= cd -P -- "$here/../.." && mkdir -p .work && cd -P .work && pwd)
script=$(basename -- "$1"); shift
id=$(cd "$here" && find . -type f ! -path '*/__pycache__/*' | LC_ALL=C sort | xargs sha256sum | sha256sum | cut -c1-16)
copy=$W/scripts/$id
if [ ! -d "$copy" ]; then
	mkdir -p "$W/scripts"; tmp=$(mktemp -d "$W/scripts/.new.XXXXXX"); mkdir -p "$tmp/tests"
	cp -r "$here" "$tmp/tests/arostcp"; rm -rf "$tmp/tests/arostcp/__pycache__"
	ln -s "$W" "$tmp/.work"
	{ echo "repository=$(git -C "$here" rev-parse HEAD)"
	  echo "changed_since=$(git -C "$here" status --porcelain -- . | tr '\n' ';')"; } > "$tmp/origin.txt"
	# an edit between the sum and the copy: not what the name says
	got=$(cd "$tmp/tests/arostcp" && find . -type f | LC_ALL=C sort | xargs sha256sum | sha256sum | cut -c1-16)
	[ "$got" = "$id" ] || { rm -rf "$tmp"; echo "scripts changed while being copied: again" >&2; exit 2; }
	chmod -R a-w "$tmp/tests" "$tmp/origin.txt"
	mv -T "$tmp" "$copy" 2>/dev/null || { chmod -R u+w "$tmp"; rm -rf "$tmp"; }
fi
export QUAL_SCRIPTS="$id" PYTHONDONTWRITEBYTECODE=1
exec "$copy/tests/arostcp/$script" "$@"
