#!/bin/sh
# frames.sh ROOT DESC_GEN [WORK]: a verb of a language other than English
# names its own frames (DS129 B). On copies of ROOT's res/desc and desc's made
# folders: French's toucher with its frames taken off is refused by desc_gen
# --check, said; English's move with its frames taken off is not. Its last
# line says what it found; it exits 1 at the first that is not so.
R=${1:?usage: frames.sh ROOT DESC_GEN [WORK]}
G=${2:?usage: frames.sh ROOT DESC_GEN [WORK]}
W=${3:-/tmp/desc-gen-frames}
R=$(cd "$R" && pwd)
G=$(cd "$(dirname "$G")" && pwd)/$(basename "$G")
rm -rf "$W" && mkdir -p "$W" && cd "$W" || exit 1
# a copy, its one verb's frames taken off in a language's core.lex
copy() { rm -rf "t$1" && mkdir "t$1" || exit 1
         for d in res inc/djinterp/c/desc inc/djinterp/cpp/desc \
                  src/djinterp/c/desc src/djinterp/c/container/stack \
                  inc/djinterp/cpp/container/stack; do
             mkdir -p "t$1/$(dirname $d)" && cp -a "$R/$d" "t$1/$d" || exit 1
         done
         grep "^verb $2 " "t$1/res/desc/$1/core.lex" | grep -q " frame=" ||
             { echo "frames: $1's $2 names no frame to take off"; exit 1; }
         sed -i "/^verb $2 /s/ frame=.*\$//" "t$1/res/desc/$1/core.lex"; }
copy fr toucher
"$G" --root tfr --check > fr.txt 2>&1 &&
    { echo "frames: French's verb with no frame was not refused"; exit 1; }
grep -q "names its own frames (DS129 B)" fr.txt ||
    { echo "frames: refused otherwise: $(tail -1 fr.txt)"; exit 1; }
copy en move
"$G" --root ten --check > en.txt 2>&1
grep -q "names its own frames" en.txt &&
    { echo "frames: English's verb with no frame was refused"; exit 1; }
echo "frames: French's verb with no frame refused, said; English's not"
