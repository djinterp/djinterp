#!/bin/sh
# names.sh ROOT DESC_GEN [WORK]: a grammar names each of its constructions
# once (DS222 A), as each is a C++ handle too. On a copy of ROOT's res/desc
# and desc's made folders: a line of French's put in again with its name is
# refused by desc_gen --check, said, and so is one whose name has a "-" for
# its ".", one name in C++. Its last line says what it found; it exits 1 at
# the first that is not so.
R=${1:?usage: names.sh ROOT DESC_GEN [WORK]}
G=${2:?usage: names.sh ROOT DESC_GEN [WORK]}
W=${3:-/tmp/desc-gen-names}
R=$(cd "$R" && pwd)
G=$(cd "$(dirname "$G")" && pwd)/$(basename "$G")
rm -rf "$W" && mkdir -p "$W" && cd "$W" || exit 1
for d in res inc/djinterp/c/desc inc/djinterp/cpp/desc \
         src/djinterp/c/desc src/djinterp/c/container/stack \
         inc/djinterp/cpp/container/stack; do
    mkdir -p "t/$(dirname $d)" && cp -a "$R/$d" "t/$d" || exit 1
done
F=t/res/desc/fr/core.gram
cp "$F" core.gram
# a line of French's with the name $1, at the grammar's end: refused, said
again() { cp core.gram "$F" && printf '\n%s\n' \
              "S $1 read : rien du tout => (answer (none))" >> "$F"
          "$G" --root t --check > out.txt 2>&1 &&
              { echo "names: $1 twice was not refused"; exit 1; }
          grep -q "two constructions are named" out.txt ||
              { echo "names: $1 refused otherwise: $(tail -1 out.txt)"
                exit 1; }; }
grep -q "^S answer.nothing " core.gram ||
    { echo "names: French has no line answer.nothing"; exit 1; }
again answer.nothing
again answer-nothing
echo "names: a construction named twice refused, said, its C++ name also"
