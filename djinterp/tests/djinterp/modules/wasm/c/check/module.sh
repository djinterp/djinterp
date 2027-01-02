#!/usr/bin/env bash
#*******************************************************************************
# djinterp [wasm]                                                      module.sh
#
# The wasm module's checks (modules/wasm/c and build/wasm/js/load.mjs).
#     native        console.c and host.c compile natively, as C99 and C11
#                   with -pedantic-errors -Werror, and as C++98, to units
#                   with nothing in them; wasm.h, host.h and cfg_wasm.h
#                   are included from C and C++ alike.
#     console       probe_console.c, built as a module with console.c and
#                   host.c, and driven by console.mjs through js/load.mjs:
#                   the form, the shared exports, the console and the
#                   environment reader; and load's refusal of a module
#                   whose import the host lacks.
#     transcript    transcript.mjs over the same module: its transcript is
#                   the one a native tool would write, and a transcript
#                   that differs is named at its first differing line.
#     ostream       probe_ostream.c, built as a module with c/util/ostream's
#                   console stream and driven by ostream.mjs: the bytes of
#                   either stream reach the host as they are and in order
#                   with printf's, and a host that is full, or that lacks a
#                   stream, is told apart.
# A line per check, PASS or FAIL, then the count.
#   Until env names a module whose only system is its host
# (D_ENV_OS_FLAG_WASM_HOST), the module's build here defines that name and
# D_ENV_OS_ID itself; once env has it, nothing is defined.
#
#   usage:   bash tests/djinterp/modules/wasm/c/check/module.sh [OUT]
#                                    OUT keeps what was built (default: a
#                                    folder removed at the end)
#   needs:   cc and c++ (CC_NATIVE and CXX_NATIVE name others), clang with
#            the wasm32 target, wasm-ld, llvm-ar and node 18 or later
#   exit:    0 when every check passes; 1 when one fails; 2 when the run
#            could not start
#
#
# path:      /tests/djinterp/modules/wasm/c/check/module.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
#                                                            revised: 2026.12.29
#*******************************************************************************
set -u

here=$(cd "$(dirname "$0")" && pwd)
tree=$(cd "$here/../../../../../.." && pwd)
kit=$tree/build/wasm
native_cc=${CC_NATIVE:-cc}
native_cxx=${CXX_NATIVE:-c++}
cc=${CC:-clang}
ld=${LD:-wasm-ld}
module_dir=$tree/src/djinterp/modules/wasm/c
header_dir=$tree/inc/djinterp/modules/wasm/c

for tool in "$native_cc" "$native_cxx" "$cc" "$ld" node; do
    if ! command -v "$tool" > /dev/null; then
        echo "module.sh: $tool is not found" >&2
        exit 2
    fi
done

if [ -n "${1:-}" ]; then
    out=$1
    mkdir -p "$out" || exit 2
else
    out=$(mktemp -d) || exit 2
    trap 'rm -rf "$out"' EXIT
fi

passed=0
failed=0

result() {  # name, 0 for a pass
    if [ "$2" = 0 ]; then
        echo "PASS $1"
        passed=$((passed + 1))
    else
        echo "FAIL $1"
        failed=$((failed + 1))
    fi
}

# env's name for a module whose only system is its host, until env has it
simulate=""
if ! grep -q "D_ENV_OS_FLAG_WASM_HOST" "$tree/inc/djinterp/env/env_os.h"; then
    simulate="-DD_ENV_OS_FLAG_WASM_HOST=0x21 -DD_ENV_OS_ID=0x21"
fi

# natively: empty units, and headers any language includes
status=0
for source in "$module_dir"/console.c "$module_dir"/host.c; do
    for std in c99 c11; do
        "$native_cc" -std=$std -pedantic-errors -Wall -Wextra -Werror \
            -c "$source" -o "$out/native.o" 2>> "$out/native.log" || status=1
    done
    "$native_cxx" -x c++ -std=c++98 -Wall -Wextra -Werror \
        -c "$source" -o "$out/native.o" 2>> "$out/native.log" || status=1
done
for header in "$header_dir"/wasm.h "$header_dir"/host.h \
              "$tree/inc/djinterp/modules/wasm/config/c/cfg_wasm.h"; do
    printf '#include "%s"\ntypedef int d_check_unit;\n' "$header" \
        > "$out/include.c"
    "$native_cc" -std=c99 -pedantic-errors -Werror -c "$out/include.c" \
        -o "$out/native.o" 2>> "$out/native.log" || status=1
    "$native_cxx" -x c++ -std=c++98 -Werror -c "$out/include.c" \
        -o "$out/native.o" 2>> "$out/native.log" || status=1
done
sed 's/^/    /' "$out/native.log" | head -20
result "native" "$status"

# the console, through the loader
cflags=$(bash "$kit/build.sh" --cflags) || exit 2
ldflags=$(bash "$kit/build.sh" --ldflags) || exit 2
bash "$kit/build.sh" "$out/lib" > /dev/null || exit 2

# shellcheck disable=SC2086
if $cc $cflags $simulate -c "$module_dir/console.c" -o "$out/console.o" &&
   $cc $cflags $simulate -c "$module_dir/host.c" -o "$out/host.o" &&
   $cc $cflags $simulate -c "$here/probe_console.c" -o "$out/probe.o" &&
   $ld $ldflags "$out/probe.o" "$out/console.o" "$out/host.o" \
       "$out/lib/libdjinterp_wasm_libc.a" -o "$out/console.wasm" &&
   $cc $cflags -c "$here/probe_link.c" -o "$out/link.o" &&
   $ld --no-entry --allow-undefined --export=main "$out/link.o" \
       -o "$out/unknown.wasm"
then
    node "$here/console.mjs" "$out/console.wasm" "$out/unknown.wasm" \
        > "$out/console.out" 2>&1
    status=$?
    sed 's/^/    /' "$out/console.out"
    result "console" "$status"
else
    result "console: it does not build" 1
fi

# the transcript kit, against the frame a native tool writes
if [ -f "$out/console.wasm" ]; then
    printf 'cfg' > "$out/config.txt"
    printf 'hello\nnone\n\nagain\n' > "$out/lines.txt"
    printf '= 0\n> hello\ncfg|hello|1\n> none\n(none)\n> \ncfg||2\n' \
        > "$out/expected.txt"
    printf '> again\ncfg|again|3\n' >> "$out/expected.txt"
    sed 's/again|3/again|4/' "$out/expected.txt" > "$out/wrong.txt"
    node "$here/transcript.mjs" --config "$out/config.txt" \
        --lines "$out/lines.txt" --expect "$out/expected.txt" \
        "$out/console.wasm" > "$out/transcript.out" 2>&1
    same=$?
    node "$here/transcript.mjs" --config "$out/config.txt" \
        --lines "$out/lines.txt" --expect "$out/wrong.txt" \
        "$out/console.wasm" >> "$out/transcript.out" 2>&1
    differs=$?
    sed 's/^/    /' "$out/transcript.out"
    [ "$same" = 0 ] && [ "$differs" = 1 ] &&
        grep -q "differs at line 9" "$out/transcript.out"
    result "transcript" "$?"
else
    result "transcript: there is no module" 1
fi

# the console stream, which writes through the host's d_host_write
ostream_objects=""
status=0
for unit in util/ostream/ostream util/ostream/ostream_console \
            util/sink_common; do
    object=$out/$(basename "$unit").o
    # shellcheck disable=SC2086
    $cc $cflags $simulate -c "$tree/src/djinterp/c/$unit.c" -o "$object" ||
        status=1
    ostream_objects="$ostream_objects $object"
done
# shellcheck disable=SC2086
if [ "$status" = 0 ] &&
   $cc $cflags $simulate -c "$here/probe_ostream.c" \
       -o "$out/probe_ostream.o" &&
   $ld $ldflags "$out/probe_ostream.o" $ostream_objects \
       "$out/lib/libdjinterp_wasm_libc.a" -o "$out/ostream.wasm"
then
    node "$here/ostream.mjs" "$out/ostream.wasm" > "$out/ostream.out" 2>&1
    status=$?
    sed 's/^/    /' "$out/ostream.out"
    result "ostream" "$status"
else
    result "ostream: it does not build" 1
fi

echo "module.sh: $passed passed, $failed failed"
[ "$failed" = 0 ]
