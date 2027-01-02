#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                              check_db_mongodb.sh
#
# Builds djinterp's MongoDB layer (modules/db/c/mongodb/, over db_common.c and
# db_internal.c) and runs its harnesses through every driver given, with every
# compiler, at every language level, against the deployment the environment
# names, and fails if any build or run fails:
#     mongodb_tests.c      the C suite, at each C standard, with
#                          -pedantic-errors -Wall -Wextra -Wshadow -Werror
#     t_mongodb_cpp.cpp    the C++ consumer, at each C++ standard, ISO strict
#                          C++98 included, linked against the layer built as C
#     t_mongodb_face.cpp   the C++ face, mongodb_face.hpp, likewise; and built
#                          once more for each misuse the face must refuse,
#                          from the level that refuses it, which must fail in
#                          the face's words (check_misuse)
#     t_mongodb_core.cpp   core/db's mongo_connection and mongo_table
#                          (core/db/mongodb/), and
#     t_database.cpp       core/db's vocabulary and utilities, each from
#                          C++17, core/db's floor, built with core/db's
#                          sources over the layer built as C
# A client is a word: `libmongoc` for the installed driver of the 1.x line,
# found by pkg-config as libmongoc-1.0; `mongoc2` for one of the 2.x line,
# found as mongoc2; `custom` for one the environment describes
# (CLIENT_CFLAGS, CLIENT_LIBS, CLIENT_LIBRARY_PATH), a driver built from
# source, say; or `stubs`, which builds the layer without the driver
# (D_CFG_MONGODB=0), runs mongodb_stubs_tests.c in place of mongodb_tests.c,
# and needs no deployment. Over a driver the layer guards its log handler
# with dmutex.c, which those builds compile, and link with the platform's
# threads. Each test asks the server its version for every check whose
# answer depends on it, so one suite covers MongoDB from 4.2.
# The C suites are DTest's: tests/djinterp/modules/db/c/mongodb/mongodb_tests.c
# and mongodb_stubs_tests.c, each built with its runner, in the CMake leaf
# (build/cmake/config/testing/djinterp/modules/db/c/mongodb/), and DTest's C
# face, and run with --failures --no-table, so that a failure's log ends with
# what failed.
#   Every compile defines _XOPEN_SOURCE=700, as the ladders do.
#   Besides the layer, every suite and harness links dstdlib.c, the
# environment's portable form, and c/filesys's units, whose streams and
# removals the suites make their files with: what the build's
# djinterp_c_runtime and djinterp_c_filesys give the CMake leaves. Each C
# suite links DTest's C face, test_suite.c, with the units it calls: the
# stream's four (ostream.c, ostream_format.c, mem_source.c, mem_common.c),
# timer.c, dtime.c, string_fn.c and dmemory.c, what djinterp_c_test gives.
#
#   usage:   scripts/ci/check_db_mongodb.sh [libmongoc | mongoc2 | custom | stubs] ...
#            (no argument: libmongoc)
#   env:     DJINTERP_TEST_MONGODB_URI
#                          the deployment, a replica set, as a connection
#                          string, which carries the password: give it here
#                          only, never in a file; a client run sets
#                          DJINTERP_TEST_MONGODB_REQUIRED=1, so that every
#                          harness fails without one, as the C suite does
#            DJINTERP_TEST_MONGODB_STANDALONE_URI
#                          a standalone server, for the checks that need one
#                                                         (default: none)
#            CLIENT_CFLAGS, CLIENT_LIBS
#                          the `custom` client's compile and link flags
#            CLIENT_LIBRARY_PATH
#                          where the `custom` client's shared library is, for
#                          the runs                       (default: none)
#            CC_LIST       C compilers               (default: "gcc clang")
#            C_STD_LIST    C standards            (default: "c99 c11 c17 c2x")
#            CXX_LIST      C++ compilers, each paired with the C compiler
#                          named like it (g++ -> gcc, clang++ -> clang)
#                                                     (default: "g++ clang++")
#            CXX_STD_LIST  C++ standards, c++98-strict meaning ISO strict
#                          C++98 and c++26 -std=c++2c (default: "c++98-strict
#                          c++98 c++11 c++14 c++17 c++20 c++23 c++26"); one a
#                          compiler does not have is skipped, and said to be
#            RUNNER        runs a harness, e.g. wine64         (default: none)
#            EXTRA_FLAGS   added to every compile and link, e.g.
#                          -fsanitize=address,undefined         (default: none)
#            EXE           the executable suffix               (default: none)
#   exit:    0 when everything passes or is skipped, 1 when something
#            fails, 2 when the run cannot be made (a missing compiler or
#            client)
#
# path:      /scripts/ci/check_db_mongodb.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
#                                                            revised: 2026.12.28
#*******************************************************************************
set -u

root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root" || exit 2

# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
# shellcheck source=/dev/null
source "$root/scripts/ci/re_std_env.sh"

compilers="${CC_LIST:-gcc clang}"
c_standards="${C_STD_LIST:-c99 c11 c17 c2x}"
cxx_compilers="${CXX_LIST:-g++ clang++}"
all_cxx="c++98-strict c++98 c++11 c++14 c++17 c++20 c++23 c++26"
cxx_standards="${CXX_STD_LIST:-$all_cxx}"
runner="${RUNNER:-}"
extra="${EXTRA_FLAGS:-}"
exe="${EXE:-}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

if [[ $# -eq 0 ]]; then
    set -- libmongoc
fi

core=(src/djinterp/modules/db/cpp/database.cpp
      src/djinterp/modules/db/cpp/database_statement.cpp
      src/djinterp/modules/db/cpp/mongodb/mongodb.cpp)
suites=tests/djinterp/modules/db/c/mongodb
leaf=build/cmake/config/testing/djinterp/modules/db/c/mongodb
# DTest's C face and the units it calls: the stream it writes through
# (ostream, its formatter and the memory sources it rests on), the timer,
# the time, string and memory forms, and dio, which the face measures a
# format with; dstdlib.c, c/filesys's and the rest of text's core are in
# support (the build's test, runtime and filesys libraries)
dtest=(src/djinterp/modules/test/c/test_suite.c
       src/djinterp/c/util/ostream/ostream.c
       src/djinterp/c/text/ostream_format.c
       src/djinterp/c/memory/mem_source.c
       src/djinterp/c/memory/mem_common.c
       src/djinterp/c/util/timer/timer.c
       src/djinterp/c/dtime.c
       src/djinterp/c/string_fn.c
       src/djinterp/c/memory/dmemory.c
       src/djinterp/c/dio.c)
# besides the layer, what the suites and harnesses call: the environment's
# portable form, c/filesys, and what the layer, the formatter and filesys
# call in text's core: float text, and the codec with the sinks it writes
# through (the build's runtime and filesys libraries)
support=(src/djinterp/c/dstdlib.c src/djinterp/c/filesys/*.c
         src/djinterp/c/text/float_text.c src/djinterp/c/text/unicode/utf.c
         src/djinterp/c/util/sink_common.c)
warnings=(-pedantic-errors -Wall -Wextra -Wshadow -Werror -Werror=undef)
passed=0
failed=0
skipped=0
misuse_done=" "

# c_for <c++ compiler>
#   the C compiler named like a C++ one.
c_for() {
    case "$1" in
        *clang++*) echo "${1/clang++/clang}" ;;
        *g++*)     echo "${1/g++/gcc}" ;;
        *)         echo "" ;;
    esac
}

# std_flags <standard>
#   the flags one entry of a standard list stands for.
std_flags() {
    case "$1" in
        c++98-strict)
            echo "-std=c++98 -DD_CFG_ENV_ISO_STRICT=1 -DRE_STD_CFG_ISO_STRICT=1"
            ;;
        c++98|c++03)
            echo "-std=$1 -Wno-variadic-macros"
            ;;
        c++26)
            echo "-std=c++2c"
            ;;
        *)
            echo "-std=$1"
            ;;
    esac
}

# year_of <standard>
#   the year one entry of a standard list stands for, so that levels compare.
year_of() {
    case "$1" in
        c++98*|c++03)  echo 1998 ;;
        c++11)         echo 2011 ;;
        c++14)         echo 2014 ;;
        c++17)         echo 2017 ;;
        c++20|c++2a)   echo 2020 ;;
        c++23|c++2b)   echo 2023 ;;
        c++26|c++2c)   echo 2026 ;;
        *)             echo 0 ;;
    esac
}

# supports_std <c++ compiler> <standard>
#   true when the compiler takes the standard's flags.
supports_std() {
    printf 'int main() { return 0; }\n' |
        "$1" $(std_flags "$2") -x c++ -fsyntax-only - > /dev/null 2>&1
}

# format_check_on <c++ compiler> <standard>
#   true when the face reads formats at compile time with the compiler at the
# standard (db_face.hpp's D_INTERNAL_DB_FACE_FORMAT_CHECK): C++20, with
# consteval and concepts.
format_check_on() {
    printf '%s\n' '#include "djinterp/modules/db/cpp/db_face.hpp"' \
           '#if !D_INTERNAL_DB_FACE_FORMAT_CHECK' '#error off' '#endif' |
        "$1" $(std_flags "$2") -D_XOPEN_SOURCE=700 -Iinc -x c++ \
             -fsyntax-only - > /dev/null 2>&1
}

# client_flags <client> <cflags|libs>
#   a client's compile or link flags, from pkg-config, or, for `custom`, the
# environment; nothing for `stubs`.
client_flags() {
    local package=""

    case "$1" in
        stubs)     return 0 ;;
        custom)
            if [[ "$2" == cflags ]]; then
                echo "${CLIENT_CFLAGS:-}"
            else
                echo "${CLIENT_LIBS:-}"
            fi
            return 0
            ;;
        libmongoc) package=libmongoc-1.0 ;;
        mongoc2)   package=mongoc2 ;;
        *)         return 1 ;;
    esac
    pkg-config --exists "$package" 2> /dev/null || return 1
    pkg-config "--$2" "$package" || return 1
    return 0
}

# report <verdict> <what> [<log>]
#   counts and prints one configuration's result, and the tail of its log on
# a failure.
report() {
    if [[ "$1" == PASS ]]; then
        passed=$((passed + 1))
        echo "PASS $2"
    elif [[ "$1" == SKIP ]]; then
        skipped=$((skipped + 1))
        echo "SKIP $2"
    else
        failed=$((failed + 1))
        echo "FAIL $2"
        [[ -n "${3:-}" && -f "$3" ]] && tail -n 15 "$3" | sed 's/^/     /'
    fi
}

# misuse_case <c++ compiler> <standard> <n> <from year> <words> [<flag> ...]
#   builds the face test with misuse <n> (D_TESTS_MONGODB_FACE_MISUSE), from
# the level it is refused at, and passes when the build fails and its log
# has the words the face refuses it in.
misuse_case() {
    local cxx="$1" std="$2" n="$3" from="$4" words="$5"
    local name="cxx=$1 std=$2 misuse $3"
    local log="$tmp/misuse-$3-$1-$2.log"

    shift 5
    [[ $(year_of "$std") -lt $from ]] && return 0

    if "$cxx" $(std_flags "$std") $extra "$@" -D_XOPEN_SOURCE=700 -Iinc \
            ${flags[@]+"${flags[@]}"} -DD_TESTS_MONGODB_FACE_MISUSE="$n" \
            -fsyntax-only tests/unintegrated/cpp/db/mongodb/t_mongodb_face.cpp \
            > "$log" 2>&1; then
        report FAIL "$name (it compiled)"
    elif grep -q "$words" "$log"; then
        report PASS "$name: refused"
    else
        report FAIL "$name (refused, but not by the face)" "$log"
    fi
}

# check_misuse <c++ compiler> <standard>
#   each misuse the face must refuse, once per compiler and standard, from
# the level that refuses it (t_mongodb_face.cpp lists them):
#     1  a std::string through an f form's `...`, from C++11
#     2  a literal format its argument does not match, from C++20 where the
#        compiler reads formats at compile time, and skipped where it cannot
#     3  a std::string as a format, from C++11
#     4  a guard made and dropped at once, from C++17, its warning an error
#     5  %T, which JSON's dialect has not, as 2
#     6  a savepoint guard, which MongoDB cannot have, from C++20
check_misuse() {
    [[ "$misuse_done" == *" $1/$2 "* ]] && return 0
    misuse_done="$misuse_done$1/$2 "

    misuse_case "$1" "$2" 1 2011 "an f form takes numbers"
    if [[ $(year_of "$2") -ge 2020 ]] && ! format_check_on "$1" "$2"; then
        report SKIP "cxx=$1 std=$2 misuse 2 and 5 (formats unchecked here)"
    else
        misuse_case "$1" "$2" 2 2020 \
                    "the_format_argument_does_not_match_its_conversion"
        misuse_case "$1" "$2" 5 2020 \
                    "the_format_has_a_conversion_its_dialect_lacks"
    fi
    misuse_case "$1" "$2" 3 2011 "execf"
    misuse_case "$1" "$2" 4 2017 "nodiscard" -Werror
    misuse_case "$1" "$2" 6 2020 "face::DSavepoint guards a face"
}

# suite_counts <log>
#   a DTest report's counts, for a PASS line: "<n> checks (<m> failed)".
suite_counts() {
    sed -n 's/^  checks: *\([0-9]*\) (\(.*\))$/\1 checks (\2)/p' "$1" |
        tail -n 1
}

# run_harness <binary> <log> [<argument> ...]
#   runs a harness, or a suite, through the runner, if one is set, with the
# client's shared library findable.
run_harness() {
    local binary="$1" log="$2"
    local ld="${library_path}${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    local dyld="${library_path}${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"

    shift 2
    LD_LIBRARY_PATH="$ld" DYLD_LIBRARY_PATH="$dyld" $runner "$binary" "$@" \
        >> "$log" 2>&1
}

# build_layer <c compiler> <directory>
#   the layer, as C99, into object files in the directory; false, its log
# there, when a source does not compile.
build_layer() {
    local ok=0

    mkdir -p "$2"
    for source in "${layer[@]}" "${support[@]}"; do
        "$1" -std=c99 "${warnings[@]}" $extra -D_XOPEN_SOURCE=700 \
             -Iinc ${flags[@]+"${flags[@]}"} -c "$source" \
             -o "$2/$(basename "$source" .c).o" >> "$2/build.log" 2>&1 ||
            ok=1
    done

    return $ok
}

# run_part <c++ compiler> <standard> <part> <source> ...
#   builds a C++ harness with the sources given over the layer's objects,
# runs it, and reports.
run_part() {
    local cxx="$1" std="$2" part="$3"
    local name="client=$client cxx=$cxx std=$std $part"
    local binary="$tmp/t_mongodb_$part-$client-$cxx-$std$exe"
    local log="$tmp/t_mongodb_$part-$client-$cxx-$std.log"

    shift 3
    if "$cxx" $(std_flags "$std") "${warnings[@]}" $extra \
            -D_XOPEN_SOURCE=700 -Iinc ${flags[@]+"${flags[@]}"} \
            "$@" "$objects"/*.o $libs -lm -o "$binary" > "$log" 2>&1 &&
       run_harness "$binary" "$log"; then
        report PASS "$name: $(tail -n 1 "$log")"
    else
        report FAIL "$name" "$log"
    fi
}

# ${flags[@]+"${flags[@]}"} below expands an empty array to nothing under
# `set -u` on every bash, macOS's 3.2 included, where "${flags[@]}" fails
for client in "$@"; do
    if ! cflags="$(client_flags "$client" cflags | tr '\n' ' ')" ||
       ! libs="$(client_flags "$client" libs)"; then
        echo "client not found: $client" >&2
        exit 2
    fi

    flags=()
    layer=(src/djinterp/modules/db/c/db_common.c
           src/djinterp/modules/db/c/db_internal.c
           src/djinterp/modules/db/c/mongodb/mongodb_*.c)
    suite=("$suites/mongodb_tests.c" "$leaf/mongodb_tests_runner.c")
    library_path=""
    if [[ "$client" == stubs ]]; then
        flags=(-DD_CFG_MONGODB=0)
        suite=("$suites/mongodb_stubs_tests.c"
               "$leaf/mongodb_stubs_tests_runner.c")
    else
        # the client's own words for its headers and library, and the lock
        read -r -a flags <<< "$cflags"
        layer+=(src/djinterp/c/sync/dmutex.c)
        libs="$libs -lpthread"
        [[ "$client" == custom ]] && library_path="${CLIENT_LIBRARY_PATH:-}"
        : "${DJINTERP_TEST_MONGODB_REQUIRED:=1}"
        export DJINTERP_TEST_MONGODB_REQUIRED
    fi

    for cc in $compilers; do
        if ! command -v "$cc" > /dev/null 2>&1; then
            echo "compiler not found: $cc" >&2
            exit 2
        fi

        # the C suite, at each standard
        for std in $c_standards; do
            name="client=$client cc=$cc std=$std"
            binary="$tmp/mongodb_tests-$client-$cc-$std$exe"
            log="$tmp/mongodb_tests-$client-$cc-$std.log"
            if "$cc" $(std_flags "$std") "${warnings[@]}" $extra \
                    -D_XOPEN_SOURCE=700 -Iinc -I"$suites" \
                    ${flags[@]+"${flags[@]}"} "${layer[@]}" \
                    "${support[@]}" "${suite[@]}" \
                    "${dtest[@]}" $libs -lm -o "$binary" > "$log" 2>&1 &&
               run_harness "$binary" "$log" --failures --no-table; then
                report PASS "$name: $(suite_counts "$log")"
            else
                report FAIL "$name" "$log"
            fi
        done
    done

    # the C++ consumer and the face, at each standard, over the layer built
    # as C
    for cxx in $cxx_compilers; do
        cc="$(c_for "$cxx")"
        if [[ -z "$cc" ]] || ! command -v "$cxx" > /dev/null 2>&1 ||
           ! command -v "$cc" > /dev/null 2>&1; then
            echo "compiler not found: $cxx, or its C partner" >&2
            exit 2
        fi

        objects="$tmp/layer-$client-$cc"
        if ! build_layer "$cc" "$objects"; then
            report FAIL "client=$client cxx=$cxx (the layer as C)" \
                   "$objects/build.log"
            continue
        fi

        for std in $cxx_standards; do
            # a standard the compiler does not have
            if ! supports_std "$cxx" "$std"; then
                report SKIP "client=$client cxx=$cxx std=$std (not in $cxx)"
                continue
            fi

            # the consumer, and the face
            for part in cpp face; do
                run_part "$cxx" "$std" "$part" \
                         "tests/unintegrated/cpp/db/mongodb/t_mongodb_$part.cpp"
            done

            check_misuse "$cxx" "$std"

            # core/db, from its floor: the connection, and the vocabulary
            [[ $(year_of "$std") -lt 2017 ]] && continue

            run_part "$cxx" "$std" core \
                     tests/unintegrated/cpp/db/mongodb/t_mongodb_core.cpp \
                     "${core[@]}"
            run_part "$cxx" "$std" database \
                     tests/unintegrated/cpp/db/t_database.cpp \
                     src/djinterp/modules/db/cpp/database.cpp
        done
    done
done

echo "$passed passed, $failed failed, $skipped skipped"
[[ $failed -eq 0 ]]
