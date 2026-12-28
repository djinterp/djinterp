#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                check_db_neo4j.sh
#
# Builds djinterp's Neo4j layer (modules/db/c/neo4j/, over db_common.c and
# db_internal.c, and over net's sockets and TLS, since the layer is a client
# of its own) and runs its suites, with every compiler, at every C standard,
# and fails if any build or run fails. A suite is a word:
#     server    neo4j_tests.c, against the server the environment names
#     wire      neo4j_wire_tests.c's sections, over scripted servers in memory
#               and on this machine's sockets; its limit on a message is
#               lowered, so that a test can pass it
#     stubs     neo4j_stubs_tests.c, over the layer built without its client
#               (D_CFG_NEO4J=0), linked with neither net nor TLS
# `wire` and `stubs` need no server. The suites are DTest's: each is built
# with its runner, in the CMake leaf (build/cmake/config/testing/djinterp/
# modules/db/c/neo4j/), and DTest's C face, with -pedantic-errors -Wall -Wextra
# -Wshadow -Werror, and run with --failures --no-table, so that a failure's log
# ends with what failed.
#   TLS is OpenSSL's, found by pkg-config; without it, or with TLS=0, the
# layer is built without TLS, and the tests of it are skipped, as the leaf has
# them.
#   Every compile defines _XOPEN_SOURCE=700, as the ladders do.
#   Besides the layer and net, a suite links what they and DTest call: what
# the build's djinterp_c_runtime, djinterp_c_filesys, djinterp_c_sync and
# djinterp_c_test give the CMake leaves.
#
#   usage:   scripts/ci/check_db_neo4j.sh [server | wire | stubs] ...
#            (no argument: all three)
#   env:     DJINTERP_TEST_NEO4J_URI, DJINTERP_TEST_NEO4J_USER,
#            DJINTERP_TEST_NEO4J_PASSWORD
#                          the server, as neo4j_tests.c reads them (default:
#                          bolt://127.0.0.1:7687, neo4j, no password);
#                          scripts/ci/neo4j_up.sh starts one and prints them
#            CC_LIST       C compilers               (default: "gcc clang")
#            C_STD_LIST    C standards            (default: "c99 c11 c17 c2x")
#            RUNNER        runs a suite, e.g. wine64           (default: none)
#            EXTRA_FLAGS   added to every compile and link, e.g.
#                          -fsanitize=address,undefined         (default: none)
#            LIBS          what every link ends with, e.g. -lws2_32 for
#                          MinGW                       (default: -lpthread -lm)
#            TLS           0 builds without TLS       (default: with OpenSSL,
#                          where it is found)
#            EXE           the executable suffix               (default: none)
#            JOBS          compiles at a time     (default: the processors)
#   exit:    0 when everything passes, 1 when something fails, 2 when the
#            run cannot be made (a missing compiler, or a word that is no
#            suite)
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
runner="${RUNNER:-}"
extra="${EXTRA_FLAGS:-}"
libs="${LIBS:--lpthread -lm}"
exe="${EXE:-}"
jobs="${JOBS:-$(getconf _NPROCESSORS_ONLN 2> /dev/null || echo 2)}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

if [[ $# -eq 0 ]]; then
    set -- server wire stubs
fi

suites=tests/djinterp/modules/db/c/neo4j
leaf=build/cmake/config/testing/djinterp/modules/db/c/neo4j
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
warnings=(-pedantic-errors -Wall -Wextra -Wshadow -Werror -Werror=undef)
passed=0
failed=0

# OpenSSL's flags, or the knobs that say it is not there
if [[ "${TLS:-1}" != 0 ]] && pkg-config --exists openssl 2> /dev/null; then
    read -r -a tls_flags <<< "$(pkg-config --cflags openssl)"
    tls_libs="$(pkg-config --libs openssl)"
else
    tls_flags=(-DD_CFG_TLS_OPENSSL=0 -DD_ENV_TLS_HAS_OPENSSL=0)
    tls_libs=""
    echo "the layer is built without TLS" >&2
fi

# compile <c compiler> <standard> <directory> [<flag> ...] '--' <source> ...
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
             "$@" -c "$source" -o "$out/$(basename "$source" .c).o"' \
            _ "$out" {} "$cc" "-std=$std" "${warnings[@]}" $extra \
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

for suite in "$@"; do
    case "$suite" in
        server|wire|stubs) ;;
        *)
            echo "no such suite: $suite (server, wire or stubs)" >&2
            exit 2
            ;;
    esac
done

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

        for suite in "$@"; do
            run_suite "$cc" "$std" "$suite"
        done
        rm -rf "$out" "$out"-*
    done
done

echo "$passed passed, $failed failed"
[[ $failed -eq 0 ]]
