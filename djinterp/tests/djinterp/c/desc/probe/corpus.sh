#!/bin/sh
# corpus.sh ROOT [ARGS]: builds corpus against ROOT and runs it on corpus.txt
set -e
R=${1:?usage: corpus.sh ROOT [ARGS]}
shift
HERE=$(cd "$(dirname "$0")" && pwd)
O=${TMPDIR:-/tmp}/desc-corpus
mkdir -p "$O"
gcc -std=c99 -O1 -D_XOPEN_SOURCE=700 -I"$R/inc" "$HERE/corpus.c" \
    $("$HERE/units.sh" "$R" stack files) \
    -o "$O/corpus"
"$O/corpus" "$@" < "$HERE/corpus.txt"
