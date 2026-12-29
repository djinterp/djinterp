#!/bin/sh
# cxx_ladder.sh ROOT: desc's C++ tests at each standard, with g++ and
# clang++, the C units built once; one line per rung, FAIL on a rung whose
# tests exit otherwise than 0.
R=${1:?usage: cxx_ladder.sh ROOT}
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
O=$(mktemp -d)
H=$(cd "$(dirname "$0")" && pwd)
"$H/units.sh" "$R" stack > "$O/units.txt"
for c in $(cat "$O/units.txt"); do
    gcc -std=c99 -O1 -I"$R/inc" -c "$c" -o "$O/$(basename "$c" .c).o" || exit 2
done
# DTest's C face and what it calls, as djinterp's own scripts build them
for c in $("$H/dtest_units.sh" "$R" | grep -v -x -F -f "$O/units.txt"); do
    gcc -std=c99 -O1 -D_XOPEN_SOURCE=700 -I"$R/inc" -c "$c" \
        -o "$O/dt_$(basename "$c" .c).o" || exit 2
done
T="$R/tests/djinterp/cpp/desc"
RUN="$R/build/cmake/config/testing/djinterp/cpp/desc"
RUN="$RUN/desc_session_tests_runner.cpp"
for cxx in g++ clang++; do
    for std in c++98 c++03 c++11 c++14 c++17 c++20 c++23; do
        case $std in c++98|c++03) X="-Wno-variadic-macros";; *) X="";; esac
        if $cxx -std=$std -pedantic -Wall -Wextra $X -O1 -DD_TESTING=1 -I"$R/inc" -I"$T" \
               "$RUN" $(ls $T/*.cpp) "$O"/*.o -o "$O/t" 2>"$O/err"; then
            w=$(grep -c "warning" "$O/err")
            "$O/t" > "$O/out" 2>&1; s=$?
            r=$(grep -E "checks:" "$O/out" | tr -s ' ')
            [ $s -eq 0 ] || r="$r FAIL (exit $s)"
            echo "$cxx $std: warnings $w;${r:- no count}"
        else
            echo "$cxx $std: BUILD FAILED"; grep -m3 "error" "$O/err"
        fi
    done
done
rm -rf "$O"
