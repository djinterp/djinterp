#!/bin/sh
# corpus.sh ROOT [ARGS]: builds corpus against ROOT and runs it on corpus.txt
set -e
R=${1:?usage: corpus.sh ROOT [ARGS]}
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
shift
HERE=$(cd "$(dirname "$0")" && pwd)
O=${TMPDIR:-/tmp}/desc-corpus
mkdir -p "$O"
gcc -std=c99 -O1 -D_XOPEN_SOURCE=700 -I"$R/inc" "$HERE/corpus.c" \
    $("$HERE/units.sh" "$R" stack files) \
    -o "$O/corpus"
"$O/corpus" "$@" < "$HERE/corpus.txt"
