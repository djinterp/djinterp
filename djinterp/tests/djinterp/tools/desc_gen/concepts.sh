#!/bin/sh
# concepts.sh ROOT DESC_GEN [WORK]: each word of a language other than
# English names a concept by its sense (DS136 B). On copies of ROOT's
# res/desc and desc's made folders, desc_gen --check: refuses French's plus
# given the sense plus, said; refuses a French noun whose sense, blicket,
# no concept names, and takes it once res/desc/core.concepts lists one;
# takes a French particle with no sense, said only as its grammar writes
# it, and English's noun blicket, its lemma a concept; refuses a module's
# concept core.concepts lists too, and a concepts line of another shape.
# Its last line says what it found; it exits 1 at the first that is not so.
R=${1:?usage: concepts.sh ROOT DESC_GEN [WORK]}
G=${2:?usage: concepts.sh ROOT DESC_GEN [WORK]}
W=${3:-/tmp/desc-gen-concepts}
R=$(cd "$R" && pwd)
G=$(cd "$(dirname "$G")" && pwd)/$(basename "$G")
rm -rf "$W" && mkdir -p "$W" && cd "$W" || exit 1
# a copy of the tree's data and made folders, named $1
copy() { rm -rf "$1" && mkdir "$1" || exit 1
         for d in res inc/djinterp/c/desc inc/djinterp/cpp/desc \
                  src/djinterp/c/desc src/djinterp/c/container/stack \
                  inc/djinterp/cpp/container/stack; do
             mkdir -p "$1/$(dirname $d)" && cp -a "$R/$d" "$1/$d" || exit 1
         done; }
# refused: desc_gen --check on copy $1 says $2
refused() { "$G" --root "$1" --check > "$1.txt" 2>&1 &&
                { echo "concepts: $3 was taken"; exit 1; }
            grep -q "$2" "$1.txt" ||
                { echo "concepts: $3 refused otherwise: $(tail -1 "$1.txt")"
                  exit 1; }; }
# taken: desc_gen --check on copy $1 refuses no word's concept
taken() { "$G" --root "$1" --check > "$1.txt" 2>&1
          grep -q "names no concept\|desc_gen: res/desc/" "$1.txt" &&
              { echo "concepts: $2 was refused: $(tail -1 "$1.txt")"
                exit 1; }; }
copy plus
grep -q '^op plus sense=+$' plus/res/desc/fr/core.lex ||
    { echo "concepts: French's plus is not sense=+"; exit 1; }
sed -i 's/^op plus sense=+$/op plus sense=plus/' plus/res/desc/fr/core.lex
refused plus \
        "core.lex:[0-9]*: 'op plus sense=plus' names no concept (DS136 B)" \
        "French's plus as plus"
copy noun
echo 'noun blicket m sense=blicket' >> noun/res/desc/fr/core.lex
refused noun "'noun blicket m sense=blicket' names no concept" \
        "a French noun of no concept"
echo 'concept blicket' >> noun/res/desc/core.concepts
taken noun "a French noun of a concept listed"
copy said
echo 'particle blicket function' >> said/res/desc/fr/core.lex
taken said "a French particle with no sense"
copy en
echo 'noun blicket gloss="a small thing"' >> en/res/desc/en/core.lex
taken en "English's noun blicket"
copy twice
echo 'concept exist' > twice/res/desc/container.stack.concepts
refused twice "concept exist is res/desc/core.concepts' already (DS136 B)" \
        "a module's concept core.concepts lists"
copy shape
echo 'concept two words' >> shape/res/desc/core.concepts
refused shape "core.concepts:[0-9]*: a line is concept NAME" \
        "a concepts line of two names"
echo "concepts: a word of no concept refused, said; one listed, one said as" \
     "written and English's taken; a concept listed twice refused"
