#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                check_db_neo4j.sh
#
# Builds djinterp's Neo4j layer (modules/db/c/neo4j/, over db_common.c and
# db_internal.c, and over net's sockets and TLS, since the layer is a client
# of its own) and runs its suites, with every compiler, at every standard, and
# fails if any build or run fails. A suite is a word; the first three are C's,
# at each C standard:
#     server       neo4j_tests.c, against the server the environment names
#     wire         neo4j_wire_tests.c's sections, over scripted servers in
#                  memory and on this machine's sockets; its limit on a message
#                  is lowered, so that a test can pass it
#     stubs        neo4j_stubs_tests.c, over the layer built without its client
#                  (D_CFG_NEO4J=0), linked with neither net nor TLS
# the next two the C++ face's, neo4j_face.hpp, at each C++ standard, ISO strict
# C++98 included, over the layer built as C:
#     face         neo4j_face_tests.hpp's sections, over scripted servers in
#                  memory; and neo4j_face_misuse.cpp, built once for each
#                  misuse the face must refuse, from the level that refuses it,
#                  which must fail in the face's words (check_misuse)
#     face-server  neo4j_face_live_tests.cpp, against the server
# and the last two core/db's, neo4j.hpp and neo4j_table.hpp, at each C++
# standard from C++17, below which they compile to nothing:
#     core         neo4j_connection_tests.hpp's and neo4j_table_tests.hpp's
#                  sections, a program each, over scripted servers in memory
#     core-server  neo4j_core_live_tests.cpp, against the server
# `wire`, `stubs`, `face` and `core` need no server. The suites are DTest's:
# each is built with its runner, in the CMake leaves (build/cmake/config/
# testing/djinterp/modules/db/, c/neo4j/ and cpp/neo4j/), and DTest's C face,
# core/db's its C++ face, with -pedantic-errors -Wall -Wextra -Wshadow -Werror,
# and run with --failures --no-table, so that a failure's log ends with what
# failed.
#   TLS is OpenSSL's, found by pkg-config; without it, or with TLS=0, the
# layer is built without TLS, and the tests of it are skipped, as the leaf has
# them.
#   Every compile defines _XOPEN_SOURCE=700, as the ladders do.
#   Besides the layer and net, a suite links what they and DTest call: what
# the build's djinterp_c_runtime, djinterp_c_filesys, djinterp_c_sync and
# djinterp_c_test give the CMake leaves. DTest's C++ face reaches the compress
# kernel too, which is built with no codec, so that no library need be there for
# it but zlib, whose version it asks for where zlib.h is found.
#
#   usage:   scripts/ci/check_db_neo4j.sh
#                [server | wire | stubs | face | face-server | core |
#                 core-server] ...
#            (no argument: all seven)
#   env:     DJINTERP_TEST_NEO4J_URI, DJINTERP_TEST_NEO4J_USER,
#            DJINTERP_TEST_NEO4J_PASSWORD
#                          the server, as neo4j_tests.c reads them (default:
#                          bolt://127.0.0.1:7687, neo4j, no password);
#                          scripts/ci/neo4j_up.sh starts one and prints them
#            CC_LIST       C compilers               (default: "gcc clang")
#            C_STD_LIST    C standards            (default: "c99 c11 c17 c2x")
#            CXX_LIST      C++ compilers, each paired with the C compiler named
#                          like it (g++ -> gcc, clang++ -> clang)
#                                                     (default: "g++ clang++")
#            CXX_STD_LIST  C++ standards, c++98-strict meaning ISO strict C++98
#                          and c++26 -std=c++2c (default: "c++98-strict c++98
#                          c++11 c++14 c++17 c++20 c++23 c++26"); one a compiler
#                          does not have is skipped, and said to be
#            RUNNER        runs a suite, e.g. wine64           (default: none)
#            EXTRA_FLAGS   added to every compile and link, e.g.
#                          -fsanitize=address,undefined         (default: none)
#            LIBS          what every link ends with, e.g. -lws2_32 for
#                          MinGW                       (default: -lpthread -lm)
#            TLS           0 builds without TLS       (default: with OpenSSL,
#                          where it is found)
#            EXE           the executable suffix               (default: none)
#            JOBS          compiles at a time     (default: the processors)
#   exit:    0 when everything passes or is skipped, 1 when something fails, 2
#            when the run cannot be made (a missing compiler, or a word that is
#            no suite)
#
# path:      /scripts/ci/check_db_neo4j.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.27
#*******************************************************************************
set -u

root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root" || exit 2

compilers="${CC_LIST:-gcc clang}"
standards="${C_STD_LIST:-c99 c11 c17 c2x}"
cxx_compilers="${CXX_LIST:-g++ clang++}"
all_cxx="c++98-strict c++98 c++11 c++14 c++17 c++20 c++23 c++26"
cxx_standards="${CXX_STD_LIST:-$all_cxx}"
runner="${RUNNER:-}"
extra="${EXTRA_FLAGS:-}"
libs="${LIBS:--lpthread -lm}"
exe="${EXE:-}"
jobs="${JOBS:-$(getconf _NPROCESSORS_ONLN 2> /dev/null || echo 2)}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

if [[ $# -eq 0 ]]; then
    set -- server wire stubs face face-server core core-server
fi

suites=tests/djinterp/modules/db/c/neo4j
leaf=build/cmake/config/testing/djinterp/modules/db/c/neo4j
face=tests/djinterp/modules/db/cpp/neo4j
face_leaf=build/cmake/config/testing/djinterp/modules/db/cpp/neo4j
db=src/djinterp/modules/db/cpp
# core/db: its connections and statements, and Neo4j's over the layer
core=("$db/database.cpp" "$db/database_statement.cpp" "$db/neo4j/neo4j.cpp")
net=src/djinterp/modules/net/c
layer=(src/djinterp/modules/db/c/neo4j/neo4j_*.c
       src/djinterp/modules/db/c/db_common.c
       src/djinterp/modules/db/c/db_internal.c)
# what the client stands on: net's core, its sockets, and TLS
client=("$net"/net_common.c "$net"/net_memory.c "$net"/net_url*.c
        "$net"/codec/codec_*.c "$net"/tcp/tcp.c "$net"/tls/tls.c
        "$net"/tls/tls_openssl.c)
# DTest's C face and the units it calls, c/filesys, the forms of the C
# runtime's functions the tree has, and threads
support=(src/djinterp/modules/test/c/test_suite.c
         src/djinterp/c/util/ostream/ostream.c
         src/djinterp/c/text/ostream_format.c
         src/djinterp/c/memory/mem_source.c
         src/djinterp/c/memory/mem_common.c
         src/djinterp/c/util/timer/timer.c
         src/djinterp/c/dtime.c
         src/djinterp/c/string_fn.c
         src/djinterp/c/memory/dmemory.c
         src/djinterp/c/dio.c
         src/djinterp/c/dstdlib.c
         src/djinterp/c/filesys/*.c
         src/djinterp/c/text/float_text.c
         src/djinterp/c/text/unicode/utf.c
         src/djinterp/c/util/sink_common.c
         src/djinterp/c/sync/dmutex.c)
# what DTest's C++ face calls besides
support_cxx=(src/djinterp/c/util/compress/compress_common.c
             src/djinterp/env/util/compress/env_compress.c)
no_codecs=(-DD_CFG_COMPRESS_ALL=0)
warnings=(-pedantic-errors -Wall -Wextra -Wshadow -Werror -Werror=undef)
passed=0
failed=0
skipped=0

# OpenSSL's flags, or the knobs that say it is not there
if [[ "${TLS:-1}" != 0 ]] && pkg-config --exists openssl 2> /dev/null; then
    read -r -a tls_flags <<< "$(pkg-config --cflags openssl)"
    tls_libs="$(pkg-config --libs openssl)"
else
    tls_flags=(-DD_CFG_TLS_OPENSSL=0 -DD_ENV_TLS_HAS_OPENSSL=0)
    tls_libs=""
    echo "the layer is built without TLS" >&2
fi

# c_for <c++ compiler>
#   the C compiler named like a C++ one.
c_for() {
    case "$1" in
        *clang++*) echo "${1/clang++/clang}" ;;
        *g++*)     echo "${1/g++/gcc}" ;;
        *)         echo "" ;;
    esac
}

# std_flags <c++ standard>
#   the flags one entry of the C++ standards stands for.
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

# year_of <c++ standard>
#   the year one entry of the C++ standards stands for, so that levels compare.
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

# supports_std <c++ compiler> <c++ standard>
#   true when the compiler takes the standard's flags.
supports_std() {
    printf 'int main() { return 0; }\n' |
        "$1" $(std_flags "$2") -x c++ -fsyntax-only - > /dev/null 2>&1
}

# format_check_on <c++ compiler> <c++ standard>
#   true when the face reads formats at compile time with the compiler at the
# standard (db_face.hpp's D_INTERNAL_DB_FACE_FORMAT_CHECK): C++20, with
# consteval and concepts.
format_check_on() {
    printf '%s\n' '#include "djinterp/modules/db/cpp/db_face.hpp"' \
           '#if !D_INTERNAL_DB_FACE_FORMAT_CHECK' '#error off' '#endif' |
        "$1" $(std_flags "$2") -D_XOPEN_SOURCE=700 -Iinc -x c++ \
             -fsyntax-only - > /dev/null 2>&1
}

# compile <compiler> <standard> <directory> [<flag> ...] '--' <source> ...
#   sources into object files in the directory, a few at a time; false, what
# the compiler said in the directory's build.log, when one does not compile.
compile() {
    local cc="$1" std="$2" out="$3"
    local flags=()

    shift 3
    while [[ "$1" != -- ]]; do
        flags+=("$1")
        shift
    done
    shift

    mkdir -p "$out"
    printf '%s\0' "$@" |
        xargs -0 -P "$jobs" -I{} sh -c \
            'out="$1"; source="$2"; shift 2
             name="$(basename "$source")"
             "$@" -c "$source" -o "$out/${name%.*}.o"' \
            _ "$out" {} "$cc" $(std_flags "$std") "${warnings[@]}" $extra \
            -D_XOPEN_SOURCE=700 -Iinc ${flags[@]+"${flags[@]}"} \
            > "$out/build.log" 2>&1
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
        [[ -n "${3:-}" && -f "$3" ]] && tail -n 25 "$3" | sed 's/^/     /'
    fi
}

# counts <log>
#   a DTest report's counts, for a PASS line: "<n> checks (<m> failed)".
counts() {
    tr -d '\r' < "$1" | tail -n 5 |
        sed -n 's/^  checks: *\([0-9]*\) (\(.*\))$/\1 checks (\2)/p'
}

# run_suite <c compiler> <standard> <suite>
#   builds one suite over the objects its compiler and standard share, runs
# it, and reports.
run_suite() {
    local cc="$1" std="$2" suite="$3"
    local name="suite=$3 cc=$1 std=$2"
    local out="$tmp/$1-$2" own="$tmp/$1-$2-$3"
    local binary="$tmp/neo4j-$3-$1-$2$exe" log="$tmp/neo4j-$3-$1-$2.log"
    local flags=("-I$suites") sources=() shared=("$out/support"/*.o) tls=""

    case "$suite" in
        server)
            sources=("$suites/neo4j_tests.c" "$leaf/neo4j_tests_runner.c")
            ;;
        wire)
            flags+=(-DD_CFG_NEO4J_MESSAGE_MAX=1048576)
            sources=("$suites"/neo4j_wire_tests*.c
                     "$leaf/neo4j_wire_tests_runner.c"
                     tests/djinterp/modules/net/c/net_tests_pki.c)
            ;;
        *)
            flags+=(-DD_CFG_NEO4J=0)
            sources=("$suites/neo4j_stubs_tests.c"
                     "$leaf/neo4j_stubs_tests_runner.c")
            ;;
    esac
    if [[ "$suite" != stubs ]]; then
        shared+=("$out/client"/*.o)
        tls="$tls_libs"
    fi

    if ! compile "$cc" "$std" "$own" "${tls_flags[@]+"${tls_flags[@]}"}" \
                 "${flags[@]}" -- "${layer[@]}" "${sources[@]}"; then
        report FAIL "$name (its build)" "$own/build.log"
        return
    fi

    if "$cc" $extra "$own"/*.o "${shared[@]}" $tls $libs -o "$binary" \
           > "$log" 2>&1 &&
       $runner "$binary" --failures --no-table >> "$log" 2>&1; then
        report PASS "$name: $(counts "$log")"
    else
        report FAIL "$name" "$log"
    fi
}

# run_face <c++ compiler> <c++ standard> <suite> <directory>
#   builds one of the face's suites over the directory's C objects, runs it, and
# reports.
run_face() {
    local cxx="$1" std="$2" suite="$3" out="$4"
    local name="suite=$3 cxx=$1 std=$2" own="$tmp/$1-$2-$3"
    local binary="$tmp/neo4j-$3-$1-$2$exe" log="$tmp/neo4j-$3-$1-$2.log"
    local sources=("$face"/neo4j_face_tests_*.cpp
                   "$face_leaf/neo4j_face_tests_runner.cpp")

    if [[ "$suite" == face-server ]]; then
        sources=("$face/neo4j_face_live_tests.cpp"
                 "$face_leaf/neo4j_face_live_tests_runner.cpp")
    fi

    if ! compile "$cxx" "$std" "$own" -- "${sources[@]}"; then
        report FAIL "$name (its build)" "$own/build.log"
        return
    fi

    if "$cxx" $extra "$own"/*.o "$out/layer"/*.o "$out/client"/*.o \
           "$out/support"/*.o $tls_libs $libs -o "$binary" > "$log" 2>&1 &&
       $runner "$binary" --failures --no-table >> "$log" 2>&1; then
        report PASS "$name: $(counts "$log")"
    else
        report FAIL "$name" "$log"
    fi
}

# run_core <c++ compiler> <c++ standard> <suite> <directory>
#   builds core/db's suites of one word over the directory's C objects, each a
# program of its own, runs them, and reports; below C++17 there are none.
run_core() {
    local cxx="$1" std="$2" suite="$3" out="$4" db_out="$tmp/$1-$2-db"
    local units=(connection table) unit name own binary log zlib=""

    [[ $(year_of "$std") -lt 2017 ]] && return 0
    [[ "$suite" == core-server ]] && units=(core_live)
    printf '#include <zlib.h>\n' | "$cxx" -E -x c++ - > /dev/null 2>&1 &&
        zlib=-lz

    # core/db once for both words, and what DTest's C++ face links
    if [[ ! -d "$db_out" ]] &&
       ! compile "$cxx" "$std" "$db_out" -- "${core[@]}"; then
        report FAIL "suite=$suite cxx=$cxx std=$std (core/db)" \
               "$db_out/build.log"
        return
    fi

    for unit in "${units[@]}"; do
        name="suite=$suite cxx=$cxx std=$std $unit"
        own="$tmp/$cxx-$std-$suite-$unit"
        binary="$tmp/neo4j-$suite-$unit-$cxx-$std$exe"
        log="$tmp/neo4j-$suite-$unit-$cxx-$std.log"

        if ! compile "$cxx" "$std" "$own" "${no_codecs[@]}" -- \
                     "$face/neo4j_${unit}_tests"*.cpp \
                     "$face_leaf/neo4j_${unit}_tests_runner.cpp"; then
            report FAIL "$name (its build)" "$own/build.log"
            continue
        fi

        if "$cxx" $extra "$own"/*.o "$db_out"/*.o "$out/layer"/*.o \
               "$out/client"/*.o "$out/support"/*.o "$out/support_cxx"/*.o \
               $tls_libs $zlib $libs -o "$binary" > "$log" 2>&1 &&
           $runner "$binary" --failures --no-table >> "$log" 2>&1; then
            report PASS "$name: $(sed -n 's/^Assertions: //p' "$log" |
                                  tr -d '\r')"
        else
            report FAIL "$name" "$log"
        fi
    done
}

# misuse_case <c++ compiler> <c++ standard> <n> <from year> <words> [<flag> ...]
#   builds neo4j_face_misuse.cpp with misuse <n>, from the level it is refused
# at, and passes when the build fails and its log has one of the words, parted
# by `|`, that it is refused in.
misuse_case() {
    local cxx="$1" std="$2" n="$3" from="$4" words="$5"
    local name="cxx=$1 std=$2 misuse $3" log="$tmp/misuse-$3-$1-$2.log"

    shift 5
    [[ $(year_of "$std") -lt $from ]] && return 0

    if "$cxx" $(std_flags "$std") $extra "$@" -D_XOPEN_SOURCE=700 -Iinc \
            -DD_TESTS_NEO4J_FACE_MISUSE="$n" -fsyntax-only \
            "$face/neo4j_face_misuse.cpp" > "$log" 2>&1; then
        report FAIL "$name (it compiled)"
    elif grep -qE "$words" "$log"; then
        report PASS "$name: refused"
    else
        report FAIL "$name (refused, but not by the face)" "$log"
    fi
}

# check_misuse <c++ compiler> <c++ standard>
#   each misuse neo4j_face_misuse.cpp lists, from the level that refuses it, and
# the uses beside them, which must compile. Formats are read from C++20, where
# the compiler can, and skipped where it cannot.
check_misuse() {
    local log="$tmp/misuse-0-$1-$2.log"

    if ! "$1" $(std_flags "$2") "${warnings[@]}" $extra -D_XOPEN_SOURCE=700 \
            -Iinc -fsyntax-only "$face/neo4j_face_misuse.cpp" > "$log" 2>&1
    then
        report FAIL "cxx=$1 std=$2 misuse 0 (the uses that must compile)" "$log"
        return
    fi

    misuse_case "$1" "$2" 1 1998 "private|deleted|owns its handle"
    misuse_case "$1" "$2" 2 1998 "DNeo4jValueArg"
    misuse_case "$1" "$2" 3 1998 "DNeo4jValueArg"
    misuse_case "$1" "$2" 4 1998 "DNeo4jValueArg"
    misuse_case "$1" "$2" 5 1998 "neo4j_vector_element"
    misuse_case "$1" "$2" 6 2011 "an f form takes numbers"
    misuse_case "$1" "$2" 7 2011 "execf|format"
    misuse_case "$1" "$2" 8 2017 "nodiscard" -Werror
    if [[ $(year_of "$2") -ge 2020 ]] && ! format_check_on "$1" "$2"; then
        report SKIP "cxx=$1 std=$2 misuse 9 and 10 (formats unchecked here)"
    else
        misuse_case "$1" "$2" 9 2020 \
                    "the_format_argument_does_not_match_its_conversion"
        misuse_case "$1" "$2" 10 2020 \
                    "the_format_has_a_conversion_its_dialect_lacks"
    fi
    misuse_case "$1" "$2" 11 2020 "face::DSavepoint guards a face"
}

c_suites=()
cxx_suites=()
for suite in "$@"; do
    case "$suite" in
        server|wire|stubs) c_suites+=("$suite") ;;
        face|face-server|core|core-server) cxx_suites+=("$suite") ;;
        *)
            echo "no such suite: $suite (server, wire, stubs, face," \
                 "face-server, core or core-server)" >&2
            exit 2
            ;;
    esac
done
[[ ${#c_suites[@]} -eq 0 ]] && compilers=""
[[ ${#cxx_suites[@]} -eq 0 ]] && cxx_compilers=""

for cc in $compilers; do
    if ! command -v "$cc" > /dev/null 2>&1; then
        echo "compiler not found: $cc" >&2
        exit 2
    fi

    for std in $standards; do
        # what every suite links, and what all but the stubs do
        out="$tmp/$cc-$std"
        if ! compile "$cc" "$std" "$out/support" -- "${support[@]}"; then
            report FAIL "cc=$cc std=$std (what the suites link)" \
                   "$out/support/build.log"
            continue
        fi
        if ! compile "$cc" "$std" "$out/client" \
                     "${tls_flags[@]+"${tls_flags[@]}"}" -- "${client[@]}"; then
            report FAIL "cc=$cc std=$std (net and TLS)" \
                   "$out/client/build.log"
            continue
        fi

        for suite in "${c_suites[@]}"; do
            run_suite "$cc" "$std" "$suite"
        done
        rm -rf "$out" "$out"-*
    done
done

for cxx in $cxx_compilers; do
    cc="$(c_for "$cxx")"
    if ! command -v "$cxx" > /dev/null 2>&1 ||
       ! command -v "$cc" > /dev/null 2>&1; then
        echo "compiler not found: $cxx, or the C compiler named like it" >&2
        exit 2
    fi

    # the layer, once, as C99, with the scripted server the suite runs it over
    out="$tmp/$cxx-c"
    if ! compile "$cc" c99 "$out/support" -- "${support[@]}" ||
       ! compile "$cc" c99 "$out/client" \
                 "${tls_flags[@]+"${tls_flags[@]}"}" -- "${client[@]}" ||
       ! compile "$cc" c99 "$out/support_cxx" "${no_codecs[@]}" -- \
                 "${support_cxx[@]}" ||
       ! compile "$cc" c99 "$out/layer" "${tls_flags[@]+"${tls_flags[@]}"}" \
                 -- "${layer[@]}" "$suites/neo4j_wire_tests_support.c"; then
        for log in "$out"/*/build.log; do
            [[ -s "$log" ]] && report FAIL "cc=$cc (the layer)" "$log"
        done
        continue
    fi

    for std in $cxx_standards; do
        if ! supports_std "$cxx" "$std"; then
            report SKIP "cxx=$cxx std=$std (not in $cxx)"
            continue
        fi

        for suite in "${cxx_suites[@]}"; do
            if [[ "$suite" == core* ]]; then
                run_core "$cxx" "$std" "$suite" "$out"
                continue
            fi
            run_face "$cxx" "$std" "$suite" "$out"
            [[ "$suite" == face ]] && check_misuse "$cxx" "$std"
        done
        rm -rf "$tmp/$cxx-$std"-*
    done
    rm -rf "$out"
done

echo "$passed passed, $failed failed, $skipped skipped"
[[ $failed -eq 0 ]]
