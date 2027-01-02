#!/bin/sh
# negative.sh ROOT [CXX] [STD...]: case 0 must compile, each other case must
# not, at each standard; prints one line per build and exits 1 on a surprise.
R=${1:?usage: negative.sh ROOT [CXX] [STD...]}
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
CXX=${2:-g++}
shift 2 2>/dev/null
STDS=${*:-c++98 c++11 c++17 c++20}
HERE=$(cd "$(dirname "$0")" && pwd)
bad=0
for std in $STDS; do
    for n in 0 1 2 3 4 5 6; do
        if $CXX -std=$std -fsyntax-only -Wno-variadic-macros -I"$R/inc" -DCASE_$n=1 \
               "$HERE/cases.cpp" 2>/tmp/negative_$n.txt; then got=compiles; else got=refused; fi
        want=refused; [ $n = 0 ] && want=compiles
        if [ $got = $want ]; then mark=ok; else mark=WRONG; bad=1; fi
        why=$(grep -m1 -o "error: .*" /tmp/negative_$n.txt | cut -c1-90)
        echo "$CXX $std case $n: $got ($mark) $why"
    done
done
exit $bad
