#!/bin/sh
# cycle.sh [ARGS]: one round of work on desc - generate, check the data
# against its ABNF specs, lay desc's tree over a fresh djinterp, build, run
# the C and C++ tests, compare the stack's transcript, and read the corpus
# (ARGS go to corpus).
H=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$H/../../../../.." && pwd)
D=${DJINTERP:-/home/claude/src/djinterp/djinterp/djinterp}
B=${CYCLE_ROOT:-/tmp/ce/b}
O=${CYCLE_OUT:-/tmp/ce/out}
mkdir -p "$O" || exit 1
"$L/tests/djinterp/tools/desc_gen/build.sh" "$L" "$O/desc_gen" || exit 1
"$O/desc_gen" --root "$L" --update || exit 1
(cd "$L" && python3 -I scripts/ci/check_desc_abnf.py | tail -1) || exit 1
"$H/overlay.sh" "$D" "$B" || exit 1
mkdir -p "$O" && cd "$O" || exit 1
"$H/build.sh" "$B" > build.log 2>&1 || { tail -30 build.log; exit 1; }
grep -E "warning|error" build.log | head
echo "C:   $(./desc_session_tests 2>&1 | grep -E 'checks:' | tr -s ' ')"
./desc_session_tests 2>&1 | grep -iE "fail" | grep -v "failed: 0\|0 fail" |
    head -20
echo "C++: $(./desc_session_tests_cpp 2>&1 | grep -E 'checks:' | tr -s ' ')"
./desc_session_tests_cpp 2>&1 | grep -iE "fail" | grep -v "failed: 0\|0 fail" | head -20
./desc_talk < "$H/english.txt" > talk.out 2>&1
if cmp -s talk.out "$H/english.expected"; then echo "talk: same"; else echo "talk: DIFFERS"; diff "$H/english.expected" talk.out | head -20; fi
"$H/corpus.sh" "$B" "$@"
