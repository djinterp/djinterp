#!/bin/sh
# build.sh ROOT OUT [CC]: builds desc_gen, desc's generator, from the
# djinterp tree at ROOT into OUT, outside CMake (desc_gen.cmake builds it
# within): its units, text's UTF-8 codec and the sinks it writes through
# (desc_gen_text.c and filesys call it), and filesys's with the runtime's
# forms filesys links (runtime_forms_sources.cmake's, dio's fault hook among
# them), at C99 with no extensions, POSIX's names given, every warning
# shown. CC is gcc by default. check_desc.sh, cycle.sh and
# abnf_differential.py build it here.
R=${1:?usage: build.sh ROOT OUT [CC]}
O=${2:?usage: build.sh ROOT OUT [CC]}
CC=${3:-gcc}
S="$R/src/djinterp"
"$CC" -std=c99 -O1 -Wall -Wextra -pedantic -D_XOPEN_SOURCE=700 \
    -I "$R/inc" \
    "$S"/tools/desc_gen/desc_gen_*.c \
    "$S"/c/filesys/file_*.c \
    "$S/c/text/unicode/utf.c" "$S/c/util/sink_common.c" \
    "$S/c/dtime.c" "$S/c/string_fn.c" "$S/c/memory/dmemory.c" \
    "$S/c/dstdlib.c" "$S/c/dio.c" \
    -o "$O"
