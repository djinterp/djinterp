#!/usr/bin/env bash
#*******************************************************************************
# djinterp [wasm]                                                        libc.sh
#
# The small C library's checks.
#     transcript    libc_transcript.c built natively, against the platform's
#                   C library, and for wasm32 with the kit in build/wasm,
#                   and run: the module in node, through the kit's
#                   js/run.mjs. Standard output, standard error and the
#                   status must be the same, byte for byte.
#     heap          probe_heap.c, against an archive whose library is built
#                   with D_CFG_WASM_HEAP_MAX at 4 MiB: refused with ENOMEM
#                   before the memory passes the limit, and what is freed
#                   taken again.
#     link          probe_link.c calls a function nothing defines: the link
#                   must fail, naming it.
#     assert        probe_stop.c's failed assert: the host is told what and
#                   where, and the module stops (134).
#     streams       probe_stop.c's writes, to a host that takes one byte and
#                   then refuses the stream: short with ENOSPC, then EBADF.
# A line per check, PASS or FAIL, then the count.
#
#   usage:   bash tests/djinterp/c/modules/wasm/check/libc.sh [OUT]
#                                    OUT keeps what was built (default: a
#                                    folder removed at the end)
#   needs:   a native C compiler (cc, or CC_NATIVE), clang with the wasm32
#            target, wasm-ld, llvm-ar and node 18 or later
#   exit:    0 when every check passes; 1 when one fails; 2 when the run
#            could not start
#
#
# path:      /tests/djinterp/c/modules/wasm/check/libc.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
#                                                            revised: 2026.11.18
#*******************************************************************************
set -u

here=$(cd "$(dirname "$0")" && pwd)
tree=$(cd "$here/../../../../../.." && pwd)
kit=$tree/build/wasm
native_cc=${CC_NATIVE:-cc}
cc=${CC:-clang}
ld=${LD:-wasm-ld}

for tool in "$native_cc" "$cc" "$ld" node; do
    if ! command -v "$tool" > /dev/null; then
        echo "libc.sh: $tool is not found" >&2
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

cflags=$(bash "$kit/build.sh" --cflags) || exit 2
ldflags=$(bash "$kit/build.sh" --ldflags) || exit 2
bash "$kit/build.sh" "$out/lib" > /dev/null || exit 2
bash "$kit/build.sh" "$out/lib_4mib" -DD_CFG_WASM_HEAP_MAX=4194304 \
    > /dev/null || exit 2
archive=$out/lib/libdjinterp_wasm_libc.a

# module SOURCE NAME [ARCHIVE]: SOURCE compiled and linked as NAME.wasm
module() {
    # shellcheck disable=SC2086
    $cc $cflags -c "$1" -o "$out/$2.o" &&
        $ld $ldflags --export=main "$out/$2.o" "${3:-$archive}" \
            -o "$out/$2.wasm"
}

# the transcript
long=$(printf 'x%.0s' $(seq 1 5000))
# the native compiler's warnings (it knows the sizes are impossible) kept
# for a failure
if "$native_cc" -std=c11 -O2 -ffp-contract=off \
       -o "$out/transcript_native" "$here/libc_transcript.c" \
       2> "$out/transcript_native.log" &&
   module "$here/libc_transcript.c" transcript; then
    D_WASM_CHECK_LONG=$long "$out/transcript_native" \
        > "$out/native.out" 2> "$out/native.err"
    echo "status $?" >> "$out/native.err"
    node "$kit/js/run.mjs" --env D_WASM_CHECK_LONG="$long" \
        "$out/transcript.wasm" > "$out/wasm.out" 2> "$out/wasm.err"
    echo "status $?" >> "$out/wasm.err"
    same=0
    for stream in out err; do
        if ! cmp -s "$out/native.$stream" "$out/wasm.$stream"; then
            same=1
            diff "$out/native.$stream" "$out/wasm.$stream" | head -20 |
                sed 's/^/    /'
        fi
    done
    result "transcript ($(wc -l < "$out/native.out") lines)" "$same"
else
    result "transcript: it does not build" 1
fi

# the heap, held to 4 MiB
if module "$here/probe_heap.c" heap "$out/lib_4mib/libdjinterp_wasm_libc.a"
then
    node "$kit/js/run.mjs" "$out/heap.wasm" > "$out/heap.out" 2>&1
    status=$?
    sed 's/^/    /' "$out/heap.out"
    result "heap" "$status"
else
    result "heap: it does not build" 1
fi

# the link, refused by name
# shellcheck disable=SC2086
$cc $cflags -c "$here/probe_link.c" -o "$out/link.o"
if $ld $ldflags --export=main "$out/link.o" "$archive" -o "$out/link.wasm" \
       2> "$out/link.err"; then
    result "link: a missing function was allowed" 1
else
    grep -q "undefined symbol: d_probe_link_nowhere" "$out/link.err"
    result "link" "$?"
fi

# a failed assert, and the streams
if module "$here/probe_stop.c" stop; then
    node "$kit/js/run.mjs" "$out/stop.wasm" > "$out/stop.out" 2> "$out/stop.err"
    status=$?
    sed 's/^/    /' "$out/stop.err"
    grep -q "probe_stop.c:[0-9]*: main: assertion failed: two + two == 5" \
        "$out/stop.err" && [ "$status" = 134 ]
    result "assert" "$?"

    node --input-type=module - "$kit/js/host.mjs" "$out/stop.wasm" \
        > "$out/streams.out" 2> "$out/streams.err" <<'EOF'
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
const { createHost } = await import(pathToFileURL(process.argv[2]).href);
let calls = 0;
const host = createHost({
  write: (stream, bytes) => {
    if (stream === 2) { process.stderr.write(bytes); return bytes.length; }
    calls += 1;
    return calls === 1 ? Math.min(1, bytes.length) : -1;
  },
});
const bytes = readFileSync(process.argv[3]);
const { instance } = await WebAssembly.instantiate(bytes, host.imports);
host.attach(instance);
instance.exports.d_probe_stop_streams();
EOF
    sed 's/^/    /' "$out/streams.err"
    printf '%s\n' 'fputs -1 ferror 1 ENOSPC 1' 'printf -1 EBADF 1 fwrite 0' \
        'cleared 0' | cmp -s - "$out/streams.err"
    result "streams" "$?"
else
    result "assert: it does not build" 1
    result "streams: it does not build" 1
fi

echo "libc.sh: $passed passed, $failed failed"
[ "$failed" = 0 ]
