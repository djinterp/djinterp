#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                     run_local.sh
#
# CI's build and its tests, on this machine: configures the whole build, as
# ci.yml's build job does, builds all of it, going on past what fails, runs
# every suite that needs no server, and ends with one screen: the machine and
# the compiler, how many suites passed, and which files and suites failed. It
# is for a system that CI doesn't run on, or for a failure to look at by hand,
# and what to send back is that screen and the logs it names.
#   The programs go to the tree's bin folder, where one that no longer builds
# leaves the one built before it, and its suite runs with that. So read the
# errors on the screen before the count of suites.
#   The nightly's macOS job runs this script and nothing else, so what it does
# there and what it does by hand can't part. scripts/ci/run_all.sh is the
# other half: the checks over the sources, and no suite but a few that stand
# alone.
#   A Mac needs Apple's command line tools and CMake. OpenSSL and libssh2 come
# from Homebrew, which keeps OpenSSL where CMake doesn't look, so CMake is told
# where it is; without them, the suites that need them are left out, as on any
# system.
#
#   usage:   bash scripts/ci/run_local.sh [<build folder>]   (from anywhere;
#            default: a new one under $RUNNER_TEMP, $TMPDIR or /tmp)
#   env:     CC, CXX       the compilers (default: the system's own)
#            JOBS          parallel jobs (default: the processors)
#            BUILD_TYPE    CMake's (default: Debug, as CI's)
#            ONLY          one CTest label, container for one: its suites are
#                          built and run, and no others
#            CMAKE_ARGS    more for the configure, split into words
#   exit:    0 when everything built and every suite passed; 1 otherwise
#
#
# path:      /scripts/ci/run_local.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
#                                                            revised: 2026.12.26
#*******************************************************************************
set -u

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
jobs="${JOBS:-$(getconf _NPROCESSORS_ONLN 2> /dev/null || echo 4)}"
type="${BUILD_TYPE:-Debug}"
only="${ONLY:-}"
temporary="${RUNNER_TEMP:-${TMPDIR:-/tmp}}"
build="${1:-$(mktemp -d "${temporary%/}/djinterp-local.XXXXXX")}"

if ! command -v cmake > /dev/null 2>&1; then
    echo "run_local: no cmake here" >&2
    exit 1
fi

mkdir -p "$build" || exit 1
build="$(cd "$build" && pwd)"

# Homebrew's OpenSSL, which nothing on a Mac looks for by itself
if [[ "$(uname -s)" == "Darwin" && -z "${OPENSSL_ROOT_DIR:-}" ]] &&
   command -v brew > /dev/null 2>&1; then
    OPENSSL_ROOT_DIR="$(brew --prefix openssl@3 2> /dev/null || true)"
    export OPENSSL_ROOT_DIR
fi

echo "== configure ($build)" >&2
# CMAKE_ARGS is split into words on purpose
# shellcheck disable=SC2086
if ! cmake -S "$root/build/cmake/config" -B "$build" \
           -DCMAKE_BUILD_TYPE="$type" -DDJINTERP_MEM_TALLY=ON \
           ${CMAKE_ARGS:-} > "$build/configure.log" 2>&1; then
    tail -n 40 "$build/configure.log"
    echo "run_local: the configure failed (log: $build/configure.log)"
    exit 1
fi

# what to build and to run: all of it, or one label's
target="all"
select=( --label-exclude '^needs-server$' )
if [[ -n "$only" ]]; then
    target="djinterp_tests_$only"
    select=( --label-regex "^${only}\$" --label-exclude '^needs-server$' )
fi

# make goes on past a failure at -k, and ninja at -k 0
keep=( -k )
if grep -q '^CMAKE_GENERATOR:INTERNAL=Ninja' "$build/CMakeCache.txt"; then
    keep=( -k 0 )
fi

echo "== build ($jobs at a time)" >&2
built="yes"
cmake --build "$build" --parallel "$jobs" --target "$target" -- \
      "${keep[@]}" > "$build/build.log" 2>&1 || built="no"

echo "== test" >&2
passed="yes"
ctest --test-dir "$build" "${select[@]}" --output-on-failure \
      --parallel "$jobs" --timeout 1800 > "$build/tests.log" 2>&1 ||
    passed="no"

# the compiler CMake took, as it names itself
compiler="$(sed -n 's/^CMAKE_CXX_COMPILER:[A-Z]*=//p' "$build/CMakeCache.txt")"

echo
echo "djinterp run_local on $(uname -srm), $(date '+%Y-%m-%d %H:%M')"
echo "  tree:     $root"
echo "  compiler: $("$compiler" --version 2> /dev/null | head -n 1)"
echo "  built:    $built"
echo "  logs:     $build/build.log"
echo "            $build/tests.log"

if [[ "$built" == "no" ]]; then
    echo "  the first errors:"
    grep -E '(: |^)(fatal )?error[: ]|undefined reference|Undefined symbols' \
         "$build/build.log" | sort -u | head -n 30 | cut -c 1-200 |
        sed 's/^/    /'
fi

grep -E 'tests passed|No tests were found' "$build/tests.log" |
    sed 's/^/  /'
if [[ "$passed" == "no" ]]; then
    sed -n '/^The following tests FAILED/,/^Errors while/p' \
        "$build/tests.log" | grep -E '^[[:space:]]+[0-9]+ - ' |
        sed 's/^[[:space:]]*/    /'
fi

if [[ "$built" == "yes" && "$passed" == "yes" ]]; then
    echo "run_local: everything built, and every suite passed"
    exit 0
fi

echo "run_local: something failed"
exit 1
