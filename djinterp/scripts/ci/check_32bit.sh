#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                   check_32bit.sh
#
# The C suites as 32-bit programs, under the address and undefined-behavior
# sanitizers, on an x86-64 Linux with GCC. A size, a count and an address of
# 32 bits wrap where those of 64 do not, so what fails here is, as a rule, a
# length that a file or a caller chose and that nothing checked: a zip entry's
# was the first (2026.12.26).
#   The suites are the executables that CMake links as C programs, as its own
# file API names them, so a new one is taken without a word here. The C++
# suites are not built. A file's offset and a time have 64 bits, as programs
# for 32 bits are built now, and arithmetic on a double is SSE2's: that is what
# mathematics' headers ask for, and MSVC's own choice. The x87's, GCC's where
# it is told nothing, keeps more bits than a double has, and a comparison of
# two doubles in a suite may then fail where nothing is wrong.
#   GCC's 32-bit libraries come from gcc-multilib and g++-multilib. OpenSSL's
# and zlib's come from libssl-dev:i386 and zlib1g-dev:i386, once dpkg knows
# the architecture i386; without them the suites that need them are left out.
#
#   usage:   bash scripts/ci/check_32bit.sh [<build folder>]   (from anywhere;
#            default: a new one under $RUNNER_TEMP, $TMPDIR or /tmp)
#   env:     CC, CXX       the compilers (default: gcc and g++)
#            JOBS          parallel jobs (default: the processors)
#   exit:    0 when every suite built and passed; 1 otherwise
#
#
# path:      /scripts/ci/check_32bit.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
#                                                            revised: 2026.12.31
#*******************************************************************************
set -u

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
jobs="${JOBS:-$(getconf _NPROCESSORS_ONLN 2> /dev/null || echo 4)}"
temporary="${RUNNER_TEMP:-${TMPDIR:-/tmp}}"
build="${1:-$(mktemp -d "${temporary%/}/djinterp-32bit.XXXXXX")}"
libraries="/usr/lib/i386-linux-gnu"

for tool in cmake python3; do
    if ! command -v "$tool" > /dev/null 2>&1; then
        echo "check_32bit: no $tool here" >&2
        exit 1
    fi
done

# the compiler must link a 32-bit program at all
if ! echo 'int main(void) { return 0; }' |
        "${CC:-gcc}" -m32 -x c -o /dev/null - 2> /dev/null; then
    echo "check_32bit: ${CC:-gcc} links no 32-bit program here" >&2
    exit 1
fi

mkdir -p "$build" || exit 1
build="$(cd "$build" && pwd)"

# What DTest's suite asks of its own sanitizer, and others with it:
#   an allocation there is no room for gives a null pointer, as malloc's does,
# and so does one past the largest that an object may be, which the sanitizer
# by itself would grant;
#   a crash is the program's own to answer, since the suite crashes a child to
# see that it does;
#   and a local stays on the stack. In the place of its own that the sanitizer
# would give it, an old copy of a pointer hides a leak made on purpose. The
# nightly's address job watches for a local used after its function returned.
export ASAN_OPTIONS="allocator_may_return_null=1:max_allocation_size_mb=2047"
export ASAN_OPTIONS="$ASAN_OPTIONS:handle_segv=0"
export ASAN_OPTIONS="$ASAN_OPTIONS:detect_stack_use_after_return=0"
export UBSAN_OPTIONS="print_stacktrace=1"

# the wrapped C library's: where a time has 64 bits, glibc calls nanosleep by
# another name, which the link does not wrap, and the test sleeps for an hour
leave="c_test_wrap_tests"

# programs <build folder>
#   the C programs of the build, by CMake's name for them, one to a line
programs() {
    python3 -I - "$1" "$leave" << 'PYTHON'
import glob
import json
import os
import sys

reply = os.path.join(sys.argv[1], '.cmake', 'api', 'v1', 'reply')
index = max(glob.glob(os.path.join(reply, 'index-*.json')))
with open(index, encoding='utf-8') as file:
    model = json.load(file)['reply']['codemodel-v2']['jsonFile']
with open(os.path.join(reply, model), encoding='utf-8') as file:
    targets = json.load(file)['configurations'][0]['targets']
for target in targets:
    with open(os.path.join(reply, target['jsonFile']),
              encoding='utf-8') as file:
        target = json.load(file)
    # a program linked as C, and not one that is left out
    if (target['type'] == 'EXECUTABLE' and
            target.get('link', {}).get('language') == 'C' and
            target['name'] not in sys.argv[2].split()):
        print(target['name'])
PYTHON
}

# numbers <build folder> <file of programs>
#   the tests that run one of those programs and need no server, as ctest
# numbers them, with commas between
numbers() {
    ctest --test-dir "$1" --show-only=json-v1 2> /dev/null |
        python3 -I -c '
import json
import os
import sys

with open(sys.argv[1], encoding="utf-8") as file:
    built = set(file.read().split())
chosen = []
for number, test in enumerate(json.load(sys.stdin)["tests"], 1):
    labels = [label for each in test.get("properties", [])
              if each["name"] == "LABELS" for label in each["value"]]
    command = test.get("command", [])
    if ("needs-server" not in labels and command and
            os.path.basename(command[0]) in built):
        chosen.append(str(number))
print(",".join(chosen))
' "$2"
}

target="-m32 -msse2 -mfpmath=sse -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64"
sanitized="-O1 -g1 -fno-omit-frame-pointer -fsanitize=address,undefined"
arguments=()
keep=( -k )
built="yes"
passed="yes"

# CMake finds the 64-bit libraries where it is not told of these
if [[ -e "$libraries/libssl.so" ]]; then
    arguments+=( "-DOPENSSL_CRYPTO_LIBRARY=$libraries/libcrypto.so"
                 "-DOPENSSL_SSL_LIBRARY=$libraries/libssl.so" )
else
    arguments+=( -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON )
fi

echo "== configure ($build)" >&2
mkdir -p "$build/.cmake/api/v1/query" || exit 1
: > "$build/.cmake/api/v1/query/codemodel-v2"
if ! cmake -S "$root/build/cmake/config" -B "$build" \
           -DCMAKE_BUILD_TYPE=Bits32 -DDJINTERP_MEM_TALLY=ON \
           "-DCMAKE_C_COMPILER=${CC:-gcc}" "-DCMAKE_CXX_COMPILER=${CXX:-g++}" \
           "-DCMAKE_C_FLAGS=$target" "-DCMAKE_CXX_FLAGS=$target" \
           "-DCMAKE_C_FLAGS_BITS32=$sanitized" \
           "-DCMAKE_CXX_FLAGS_BITS32=$sanitized" \
           -DCMAKE_DISABLE_FIND_PACKAGE_CURL=ON "${arguments[@]}" \
           > "$build/configure.log" 2>&1; then
    tail -n 40 "$build/configure.log"
    echo "check_32bit: the configure failed (log: $build/configure.log)"
    exit 1
fi

# make goes on past a failure at -k, and ninja at -k 0
if grep -q '^CMAKE_GENERATOR:INTERNAL=Ninja' "$build/CMakeCache.txt"; then
    keep=( -k 0 )
fi

programs "$build" > "$build/programs.txt"
echo "== build ($(wc -l < "$build/programs.txt") programs, $jobs at a time)" >&2
# the names are split into words on purpose
# shellcheck disable=SC2046
cmake --build "$build" --parallel "$jobs" \
      --target $(cat "$build/programs.txt") -- "${keep[@]}" \
      > "$build/build.log" 2>&1 || built="no"

# the tests run over whatever was built; ctest's list of numbers begins with a
# range, which is the first of them alone
echo "== test" >&2
chosen="$(numbers "$build" "$build/programs.txt")"
ctest --test-dir "$build" --output-on-failure --no-tests=error \
      --parallel "$jobs" --timeout 1800 \
      -I "${chosen%%,*},${chosen%%,*},1,$chosen" \
      > "$build/tests.log" 2>&1 || passed="no"

echo
echo "djinterp check_32bit on $(uname -srm), $(date '+%Y-%m-%d %H:%M')"
echo "  compiler: $("${CC:-gcc}" --version | head -n 1)"
echo "  built:    $built"
echo "  logs:     $build/build.log"
echo "            $build/tests.log"
if [[ "$built" == "no" ]]; then
    echo "  the first errors:"
    grep -E '(: |^)(fatal )?error[: ]|undefined reference' \
         "$build/build.log" | sort -u | head -n 30 | cut -c 1-200 |
        sed 's/^/    /'
fi
grep -E 'tests passed|No tests were found' "$build/tests.log" | sed 's/^/  /'
if [[ "$passed" == "no" ]]; then
    sed -n '/^The following tests FAILED/,/^Errors while/p' \
        "$build/tests.log" | grep -E '^[[:space:]]+[0-9]+ - ' |
        sed 's/^[[:space:]]*/    /'
fi

if [[ "$built" == "yes" && "$passed" == "yes" ]]; then
    echo "check_32bit: every suite built and passed"
    exit 0
fi

echo "check_32bit: something failed"
exit 1
