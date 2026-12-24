#!/bin/bash
# selftest.sh - the tools of this directory on a project made up here, with other names than any of ours. 0 if each answers as it should.
T=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"
export GIT_CONFIG_GLOBAL=/dev/null GIT_AUTHOR_NAME=a GIT_AUTHOR_EMAIL=a@example.org GIT_COMMITTER_NAME=a GIT_COMMITTER_EMAIL=a@example.org
bad=0; is() { want=$1 what=$2; shift 2; "$@" > out 2>&1; r=$?; if [ $r = $want ]; then echo "ok    $what"; else echo "WRONG $what: $r, not $want"; sed 's/^/      /' out; bad=1; fi; }
c() { git -C clone commit -qam "$1"; }
git init -q -b main up; mkdir up/lib up/docs; seq 1 40 | sed 's/^/line number /' > up/lib/a.c; echo text > up/docs/x; git -C up add .; git -C up commit -qm base
git clone -q -o upstream up clone; git clone -q up clean
git -C clone switch -qc fix/one; echo 'first correction here' >> clone/lib/a.c; c one
git -C clone switch -qc fix/two main; sed -i 1s/^/'second correction here\n'/ clone/lib/a.c; c two
git -C clone switch -qc sum/1 fix/one; git -C clone cherry-pick fix/two > /dev/null
mkdir proj proj/keep; git init -q --bare pub; git -C proj init -q -b main; git -C proj remote add origin ../pub
cat > proj/keep/preserve.toml <<'X'
upstream = "upstream/main"
scope = '^lib/'
default = "others"
history = ["old"]
[[part]]
dir = "lib"
files = '.'
[[part]]
dir = "others"
custody = true
[integration]
groups = ["lib/now"]
sums = 'sum/(\d+)'
[leftovers]
blobs = 'correction'
X
printf 'lib/now fix/one\nlib/now fix/two\nlib/now sum/1\n' > proj/keep/refs.txt; : > proj/keep/not-integrated.txt
P=proj/keep/preserve.toml; pub() { git -C proj add -A; git -C proj commit -qm x; git -C proj push -qu origin main; }
is 1 "nothing kept yet: may not end" "$T/closing.py" $P clone
is 0 "export" "$T/export.py" $P clone
is 0 "rebuilt in a clone that has the upstream alone" "$T/rebuild.py" $P clean
is 0 "all in the sum" "$T/composition.py" $P clone
pub; is 0 "may end" "$T/closing.py" $P clone --rebuild clean
git -C clone switch -qc fix/three main; echo 'third correction, forgotten' >> clone/lib/a.c; c three; echo 'lib/now fix/three' >> proj/keep/refs.txt
is 1 "a branch not kept" "$T/closing.py" $P clone
"$T/export.py" $P clone > /dev/null; is 1 "a correction that is not in the sum" "$T/composition.py" $P clone
echo 'fix/three waits' > proj/keep/not-integrated.txt; is 0 "the same, said" "$T/composition.py" $P clone
echo 'fix/one waits' >> proj/keep/not-integrated.txt; is 1 "said to be out, and is in" "$T/composition.py" $P clone; sed -i 2d proj/keep/not-integrated.txt
git -C clone switch -q --detach main; echo 'only the reflog has this' >> clone/lib/a.c; c lost; git -C clone switch -q main
is 1 "a commit no branch has" "$T/leftovers.py" $P clone
echo 'given to git, never committed: correction correction correction' > clone/lib/b.c; git -C clone add lib/b.c; git -C clone rm -qf --cached lib/b.c; rm clone/lib/b.c
echo 'not committed at all' >> clone/lib/a.c; "$T/leftovers.py" $P clone > out; grep -q '1 ends, 1 files no commit has (1 of this project), changes in 1 places' out; is 0 "a commit, a file, a change" test $? = 0
is 0 "put away" "$T/leftovers.py" $P clone --write; is 0 "then nothing is left" "$T/leftovers.py" $P clone
printf 'given to git, never committed:  correction correction correction\n' > clone/lib/d.c; git -C clone hash-object -w lib/d.c > /dev/null; rm clone/lib/d.c
is 0 "a file with the lines of one that is kept" "$T/leftovers.py" $P clone
git -C clone checkout -q lib/a.c; git -C clone switch -q --detach main; echo 'first correction here' >> clone/lib/a.c; c 'same lines'; git -C clone switch -q main
is 0 "a superseded commit does not count" "$T/leftovers.py" $P clone
echo 'another correction correction correction, of no use' > clone/lib/c.c; b=$(git -C clone hash-object -w lib/c.c); rm clone/lib/c.c
is 1 "a file no commit has" "$T/leftovers.py" $P clone; echo "$b (file) of no use" > proj/keep/superseded.txt; is 0 "the same, judged" "$T/leftovers.py" $P clone
is 0 "leftovers come back" "$T/rebuild.py" $P clean --leftovers; git -C clean log --all --format=%H -- | while read h; do git -C clean show $h; done > all; is 0 "with what they had" sh -c "grep -q 'only the reflog' all && grep -q 'never committed' all && grep -q 'at all' all"
pub; is 0 "may end" "$T/closing.py" $P clone --rebuild clean
f=$(ls proj/keep/lib/commits/*one.patch); sed -i 's/first correction/First correction/' "$f"; is 1 "a patch with one byte changed" "$T/rebuild.py" $P clean --prefix again fix/one
is 1 "and the change is not published" "$T/closing.py" $P clone
[ $bad = 0 ] && echo "all as it should be"; exit $bad
