#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                check_programs.sh
#
# djinterp's four programs, built and tested: djinterp, the language's command
# line; djman, which writes a manual page; and the command lines of bitwisedom
# and vparse. Each is a CMake leaf of its own under
# build/cmake/config/djinterp/tools/, which the build of the tree leaves out,
# so a library that no longer links into one of them shows nowhere else. Here
# each leaf is configured by itself, built, going on past what fails, and its
# tests run; and each has one line at the end. ci.yml's programs job runs this,
# with GCC and with Clang.
#   The build is not optimized unless BUILD_TYPE says so: an optimized one may
# do without a library that the leaf forgot to name, since the compiler has
# then made the calls into it disappear.
#
#   usage:   bash scripts/ci/check_programs.sh [<build folder>]   (from
#            anywhere; default: a new one under $RUNNER_TEMP, $TMPDIR or /tmp)
#   env:     CC, CXX       the compilers (default: the system's own)
#            JOBS          parallel jobs (default: the processors)
#            BUILD_TYPE    CMake's (default: Debug)
#            PROGRAMS      which of them (default: "djinterp djman bitwisedom
#                          vparse")
#   exit:    0 when each built and its tests passed; 1 otherwise
#
#
# path:      /scripts/ci/check_programs.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
#                                                            revised: 2026.12.27
#*******************************************************************************
set -u

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
jobs="${JOBS:-$(getconf _NPROCESSORS_ONLN 2> /dev/null || echo 4)}"
type="${BUILD_TYPE:-Debug}"
programs="${PROGRAMS:-djinterp djman bitwisedom vparse}"
temporary="${RUNNER_TEMP:-${TMPDIR:-/tmp}}"
build="${1:-$(mktemp -d "${temporary%/}/djinterp-programs.XXXXXX")}"

if ! command -v cmake > /dev/null 2>&1; then
    echo "check_programs: no cmake here" >&2
    exit 1
fi

mkdir -p "$build" || exit 1
build="$(cd "$build" && pwd)"

# check <program>
#   one leaf, configured, built and tested, its line added to the report;
# false when any of the three fails.
check() {
    local name="$1"
    local leaf="$root/build/cmake/config/djinterp/tools/$name"
    local out="$build/$name"
    local log="$build/$name.log"
    local keep=( -k )
    local how="built"
    local passed=""

    echo "== $name" >&2
    if ! cmake -S "$leaf" -B "$out" -DCMAKE_BUILD_TYPE="$type" \
               > "$log" 2>&1; then
        tail -n 40 "$log"
        report+=( "$name: the configure failed (log: $log)" )
        return 1
    fi

    # make goes on past a failure at -k, and ninja at -k 0
    if grep -q '^CMAKE_GENERATOR:INTERNAL=Ninja' "$out/CMakeCache.txt"; then
        keep=( -k 0 )
    fi
    if ! cmake --build "$out" --config "$type" --parallel "$jobs" -- \
               "${keep[@]}" >> "$log" 2>&1; then
        how="did not build whole"
        grep -E '(: |^)(fatal )?error[: ]|undefined reference' "$log" |
            sort -u | head -n 30 | cut -c 1-200
    fi

    # the tests run over whatever was built
    if ! ctest --test-dir "$out" -C "$type" --output-on-failure \
               --no-tests=error --parallel "$jobs" --timeout 900 \
               > "$build/$name.tests.log" 2>&1; then
        sed -n '/^The following tests FAILED/,$p' "$build/$name.tests.log" |
            head -n 40
        how="$how, and some tests failed"
    fi
    passed="$(grep -E 'tests passed|No tests were found' \
                   "$build/$name.tests.log" | tail -n 1)"
    report+=( "$name: $how; ${passed:-no word from ctest} (logs: $log)" )

    [[ "$how" == "built" ]]
}

failed=0
report=()
# the names are split into words on purpose
# shellcheck disable=SC2086
for program in $programs; do
    check "$program" || failed=1
done

echo
printf '%s\n' "${report[@]}"
if [[ "$failed" == 0 ]]; then
    echo "check_programs: each program built, and its tests passed"
else
    echo "check_programs: something failed"
fi
exit "$failed"
