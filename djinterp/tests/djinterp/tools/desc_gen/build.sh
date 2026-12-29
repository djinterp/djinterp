#!/bin/sh
# build.sh ROOT OUT [CC]: builds desc_gen, desc's generator, from the
# djinterp tree at ROOT into OUT, outside CMake (desc_gen.cmake builds it
# within): its units, text's UTF-8 codec and the sinks it writes through
# (desc_gen_text.c and filesys call it), and filesys's with the runtime's
# forms filesys links, at C99 with no extensions, POSIX's names given, every
# warning shown. CC is gcc by default. check_desc.sh, cycle.sh and
# abnf_differential.py build it here.
R=${1:?usage: build.sh ROOT OUT [CC]}
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
O=${2:?usage: build.sh ROOT OUT [CC]}
CC=${3:-gcc}
S="$R/src/djinterp"
"$CC" -std=c99 -O1 -Wall -Wextra -pedantic -D_XOPEN_SOURCE=700 \
    -I "$R/inc" \
    "$S"/tools/desc_gen/desc_gen_*.c \
    "$S"/c/filesys/file_*.c \
    "$S/c/text/unicode/utf.c" "$S/c/util/sink_common.c" \
    "$S/c/dtime.c" "$S/c/string_fn.c" "$S/c/memory/dmemory.c" \
    "$S/c/dstdlib.c" \
    -o "$O"
