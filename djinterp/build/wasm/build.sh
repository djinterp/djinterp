#!/usr/bin/env bash
#*******************************************************************************
# djinterp [wasm]                                                       build.sh
#
# The wasm32 kit without CMake. It builds the small C library, whose sources
# are in src/djinterp/modules/wasm/c/libc, into an archive, and prints the
# flags a program's own objects are compiled and linked with. Every flag is
# flags.txt's, and the only imports a link allows are imports.txt's; this
# script holds none of its own, so it, wasm.mk and the CMake toolchain build
# alike.
#   A program compiles its objects with --cflags, then links them with the
# archive and --ldflags:
#     clang $(bash build/wasm/build.sh --cflags) -c main.c -o main.o
#     wasm-ld $(bash build/wasm/build.sh --ldflags) --export=... main.o \
#         out/wasm/libdjinterp_wasm_libc.a -o main.wasm
# A program with imports of its own passes its own list too, as a second
# --allow-undefined-file. The flags hold the tree's paths as they are, so a
# tree whose path holds a space cannot be built this way.
#
#   usage:   bash build/wasm/build.sh [OUT [FLAG ...]]
#                                                   the archive, into OUT
#                                                   (default: out/wasm), its
#                                                   sources compiled with the
#                                                   FLAGs too, as
#                                                   -DD_CFG_WASM_HEAP_MAX=N
#            bash build/wasm/build.sh --cflags   the compile flags
#            bash build/wasm/build.sh --ldflags  wasm-ld's flags
#   needs:   clang with the wasm32 target, and llvm-ar; CC and AR name others;
#            and python3, which finds re_std (scripts/ci/re_std_root.py)
#   exit:    0 when built or printed; 1 when a compile fails; 2 when the run
#            could not start
#
#
# path:      /build/wasm/build.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
#                                                            revised: 2026.11.18
#*******************************************************************************
set -eu

here=$(cd "$(dirname "$0")" && pwd)
tree=$(cd "$here/../.." && pwd)
libc_inc=$tree/inc/djinterp/modules/wasm/c/libc
libc_src=$tree/src/djinterp/modules/wasm/c/libc

# flags.txt's flags of one kind, one a line; a line that is neither a
# comment nor "compile FLAG" or "link FLAG" stops the run
flags() {
    tr -d '\r' < "$here/flags.txt" | awk -v kind="$1" '
        /^[ \t]*(#|$)/ { next }
        NF != 2 || ($1 != "compile" && $1 != "link") {
            printf "flags.txt:%d: not \"compile FLAG\" or \"link FLAG\": %s\n",
                   NR, $0 > "/dev/stderr"
            bad = 1
            next
        }
        $1 == kind { print $2 }
        END { exit bad }'
}

cflags() {
    local f re_std
    f=$(flags compile) || exit 2
    re_std=$(python3 -I "$tree/scripts/ci/re_std_root.py" --include) || exit 2
    echo $f -isystem "$libc_inc" -isystem "$tree/inc" -isystem "$re_std"
}

ldflags() {
    local f
    f=$(flags link) || exit 2
    echo $f --allow-undefined-file="$here/imports.txt"
}

case "${1:-}" in
    --cflags)  cflags;  exit 0 ;;
    --ldflags) ldflags; exit 0 ;;
    -*)        echo "usage: build.sh [OUT [FLAG ...] | --cflags" \
                    "| --ldflags]" >&2
               exit 2 ;;
esac

out=${1:-out/wasm}
[ "$#" -gt 0 ] && shift
cc=${CC:-clang}
ar=${AR:-llvm-ar}

for tool in "$cc" "$ar"; do
    if ! command -v "$tool" > /dev/null; then
        echo "build.sh: $tool is not found" >&2
        exit 2
    fi
done

compile_flags=$(cflags)
mkdir -p "$out/obj"
objects=()

for source in "$libc_src"/*.c; do
    object="$out/obj/libc_$(basename "$source" .c).o"
    # shellcheck disable=SC2086
    $cc $compile_flags "$@" -c "$source" -o "$object" || exit 1
    objects+=("$object")
done

rm -f "$out/libdjinterp_wasm_libc.a"
"$ar" rcs "$out/libdjinterp_wasm_libc.a" "${objects[@]}"
echo "$out/libdjinterp_wasm_libc.a"
