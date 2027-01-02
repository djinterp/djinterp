#!/bin/sh
# build.sh: builds desc's talk probe and its C and C++ tests from a djinterp
# tree with desc in it (overlay.sh lays it over a checkout), without CMake.
#
#   build.sh DJINTERP_ROOT [CC] [STD] [CXX] [CXXSTD] [EXTRA]
#                  (gcc, c99, g++ and c++98 by default; EXTRA: more flags)
#
# Writes desc_talk, desc_conflicts (step 4's gate), desc_session_tests and
# desc_session_tests_cpp into the current folder.
set -e
R=${1:?usage: build.sh DJINTERP_ROOT [CC] [STD] [CXX] [CXXSTD] [EXTRA]}
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
CC=${2:-gcc}
STD=${3:-c99}
CXX=${4:-g++}
CXXSTD=${5:-c++98}
EXTRA=${6:-}
HERE=$(cd "$(dirname "$0")" && pwd)
UNITS=$("$HERE/units.sh" "$R" stack)
LRUNITS=$("$HERE/units.sh" "$R" stack lr)
FORMUNITS=$("$HERE/units.sh" "$R" stack elicit)
FLAGS="-std=$STD -pedantic -Wall -Wextra -O1 -g $EXTRA -I$R/inc"
T="$R/tests/djinterp"
RUN="$R/build/cmake/config/testing/djinterp"
O=$(mktemp -d)

# DTest's C face and the units it calls (dtest_units.sh), but those desc
# links already, built as djinterp's own scripts build them: C99 with
# _XOPEN_SOURCE 700, for filesys's and the timer's POSIX calls
printf '%s\n' $FORMUNITS > "$O/units.txt"
for c in $("$HERE/dtest_units.sh" "$R" | grep -v -x -F -f "$O/units.txt"); do
    $CC -std=c99 -O1 -g $EXTRA -D_XOPEN_SOURCE=700 -I"$R/inc" -c "$c" \
        -o "$O/dt_$(basename "$c" .c).o"
done

$CC $FLAGS "$HERE/desc_talk.c" $UNITS -o desc_talk
# desc_conflicts writes a file: the tree's portable fopen, filesys's, which
# needs POSIX (units.sh's "files", DS81 A)
$CC $FLAGS -D_XOPEN_SOURCE=700 "$HERE/desc_conflicts.c" \
    $("$HERE/units.sh" "$R" stack lr files) -o desc_conflicts
$CC $FLAGS -I"$T/c/desc" "$RUN/c/desc/desc_session_tests_runner.c" \
    "$T/c/desc/desc_session_tests.c" "$T/c/desc/desc_session_tests_data.c" \
    "$T/c/desc/desc_session_tests_lr.c" "$T/c/desc/desc_session_tests_glr.c" \
    "$T/c/desc/desc_session_tests_calc.c" \
    "$T/c/desc/desc_session_tests_pack.c" \
    "$T/c/desc/desc_session_tests_frames.c" \
    "$T/c/desc/desc_session_tests_elicit.c" \
    "$T/c/desc/desc_session_tests_min_stack.c" \
    $FORMUNITS "$R/src/djinterp/c/text/numeric/number_to_string_en.c" "$O"/dt_*.o \
    -o desc_session_tests

# the C++ face is header-only: its tests link the same C units, built as C;
# at C++98 DTest's variadic macros are the extension djinterp's ladder allows
case $CXXSTD in c++98|c++03) CXXFLAGS="-Wno-variadic-macros";; *) CXXFLAGS="";; esac
for c in $UNITS; do
    $CC -std=c99 -O1 -g $EXTRA -I"$R/inc" -c "$c" -o "$O/$(basename "$c" .c).o"
done
$CXX -std=$CXXSTD -pedantic -Wall -Wextra $CXXFLAGS -O1 -g $EXTRA -DD_TESTING=1 \
    -I"$R/inc" -I"$T/cpp/desc" "$RUN/cpp/desc/desc_session_tests_runner.cpp" \
    "$T/cpp/desc/desc_session_tests.cpp" \
    "$T/cpp/desc/desc_session_tests_min_stack.cpp" \
    "$T/cpp/desc/desc_session_tests_object.cpp" \
    "$T/cpp/desc/desc_session_tests_receiver.cpp" "$O"/*.o \
    -o desc_session_tests_cpp
rm -rf "$O"
echo "built desc_talk, desc_conflicts, desc_session_tests and desc_session_tests_cpp"
