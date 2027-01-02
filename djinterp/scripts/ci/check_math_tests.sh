#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                              check_math_tests.sh
#
# Builds and runs the math module's tests: every C harness under
# tests/djinterp/modules/math/c/ (t_*.c, each in its submodule's folder) and
# every face test under tests/djinterp/modules/math/cpp/ (t_*_face.cpp),
# found afresh on each run, so a new test is in the next run. Each test prints
# "<name>: <n> checks, <m> failures" last. A build passes when it compiles
# (warnings are errors), exits 0, and its last line ends in ", 0 failures".
#   Four tiers:
#     smoke  every harness once, by gcc at C99, and every face test by g++ at
#            three rungs: ISO strict C++98, C++14 and C++20, at the host's
#            width. Needs gcc and g++ only.
#     full   the math lane's matrix. Each harness 12 ways: gcc and clang at
#            C99 and C11; g++ and clang++ compiling it as ISO strict C++98;
#            gcc and clang at C99 -m32 on SSE (-msse2 -mfpmath=sse); gcc at
#            C99 -m32 on the x87; g++ and clang++ as ISO strict C++98 -m32 on
#            SSE; and g++ so on the x87. A harness with a C++14 section (it
#            tests __cplusplus >= 201402L, where it checks that its kernels
#            are constant expressions with the run time's bits) 4 ways more:
#            g++ and clang++ at C++14 and C++20. A harness whose banner has
#            it built with -mlong-double-64 2 more, by gcc at C99: long
#            double as wide as double, and of 113 bits; and one whose banner
#            has it built with -DD_CFG_MATH_LAST_PHASE 2 more: the last phase
#            never, and always (cfg_precision.h); and with
#            -DD_CFG_MATH_GEOMETRY 1 more: the plain names the fast forms
#            (cfg_geometry.h). Each face test 64 ways: g++
#            and clang++, 64- and 32-bit, the C++ ladder's 8 rungs, plain and
#            testing (-DD_TESTING=1). Needs gcc, g++, clang and clang++ and
#            their 32-bit libraries.
#     fused  where the compiler fuses multiplies and adds: each harness by gcc
#            and clang in GNU C11, and from C++14 by g++ and clang++ in GNU
#            C++14 and C++20 too, and each face test by g++ and clang++ in GNU
#            C++17, plain and testing, all with the host's fused multiply-add
#            (-march=x86-64-v3 on x86-64; nothing more on ARM64, which always
#            has it). gcc fuses there by default; clang within an expression.
#            The results must be every other tier's. Needs gcc, g++, clang and
#            clang++, and a processor with the instruction.
#     compiled
#            the expression language's compiled form (D_CFG_MATH_EXPR_COMPILED
#            1, math/config/cpp/expr/cfg_expr.h): its source,
#            src/djinterp/modules/math/cpp/expr/expr.cpp, built once at C++17
#            with -O2 by g++ and clang++, 64- and 32-bit, plain and testing;
#            and each face test whose banner has the knob set to 1, linked
#            with it 24 ways, at C++11, C++17 and C++23, so that one source
#            serves programs of other levels. A test whose banner builds the
#            language's entry for C links that too, and one whose banner
#            builds the interpreter links it and what the module's djin calls:
#            the djin, the option core, the kit's argument parser and the rest.
#            One whose banner has it built with -fno-exceptions 4 more, at
#            C++17 by g++ and clang++, 64- and 32-bit: it and all it links of
#            the language's without exceptions, each call for C with memory kept
#            back (D_CFG_MATH_EXPR_MEMORY_RESERVE). Needs what the full tier
#            needs.
#   ISO strict C++98 is -std=c++98 -DD_CFG_ENV_ISO_STRICT=1
# -DRE_STD_CFG_ISO_STRICT=1; with -m32 it leaves no 64-bit integer at all.
#   One tier more, msvc, is a model of Windows as MSVC has it, on x86-64
# Linux: each harness at C17 and each face test at C++20, testing, by MinGW-w64
# with long double as wide as double, on the C library MSVC's programs run on
# - the Universal CRT, as wine has it, for the math functions and for numbers
# written and read (tests/djinterp/modules/math/msvc/) - and run by wine. MSVC
# itself compiles nothing here: what it refuses shows on Windows alone. Needs
# MinGW-w64's gcc and g++ of the posix kind, and wine.
# Harnesses build with -O2 -Wall -Wextra -Werror -pedantic-errors, face tests
# with -Wall -Wextra -Werror -Wshadow -pedantic-errors, and both link -lm.
#   Face tests link expression core v2's C units too, which the expression
# language parses with (modules/parse/c/expr/'s six, diagnostic.c and
# storage.c): each built first as C99, by the C compiler of the face's
# (gcc for g++, clang for clang++), at its width and in its mode (plain, or
# testing with -DD_TESTING=1), with -O2 -Wall -Wextra -Werror
# -pedantic-errors -D_XOPEN_SOURCE=700, into an archive, so that a face
# links only what it calls. A unit that does not build stops the run.
#
#   Each build gives one line, "<name> <build> ok|BUILD-FAIL|RUN-FAIL ...". A
# build has the same label in the smoke and the full tiers, so a smoke run's
# lines are a subset of a full run's. Failures are printed as they happen,
# progress once a minute; then the builds and passes per test, and the time.
#
#   usage:   scripts/ci/check_math_tests.sh [smoke|full|fused|compiled]
#                                   [--save <file>] [--list]
#                                   [name ...]
#              smoke   the default
#              msvc    in a tier's place: the model of MSVC, above
#              --save  also writes every build's line, sorted, to <file>
#              --list  prints each build's command instead of running it
#              name    only the tests named (t_decomp, t_eigen_face, ...)
#   env:     JOBS      parallel builds        (default: processor count)
#            WINEPREFIX  wine's own folder, for msvc (default: a new one)
#   exit:    0 when every build passes, 1 when one does not, 2 when the run
#            cannot be made (an unknown tier, option or name, a missing
#            compiler, no 32-bit support for the full or the compiled tier, no
#            fused multiply-add for the fused tier, or a unit the tests link
#            that does not build)
#
# path:      /scripts/ci/check_math_tests.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.14
#                                                            revised: 2026.12.31
#*******************************************************************************
set -u
export LC_ALL=C

here="$(pwd)"
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root" || exit 2

tier="smoke"
save=""
list=0
names=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        smoke|full|fused|compiled)
            tier="$1"
            ;;
        --save)
            if [[ $# -lt 2 ]]; then
                echo "--save needs a file" >&2
                exit 2
            fi
            save="$2"
            shift
            ;;
        --list)
            list=1
            ;;
        msvc)
            tier="msvc"
            ;;
        -h|--help)
            sed -n '/^#   usage/,/^#            that does/p' "$0" |
                sed 's/^#//'
            exit 0
            ;;
        -*)
            echo "unknown option: $1" >&2
            exit 2
            ;;
        *)
            names+=("$1")
            ;;
    esac
    shift
done
if [[ -n "$save" && "$save" != /* ]]; then
    save="$here/$save"
fi
jobs="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)}"
tmp="$(mktemp -d)"

# cleanup
#   what the run made removed: once more after a while where that fails, as
# wine's own server writes its folder some seconds after the last program.
cleanup() {
    rm -rf "$tmp" 2> /dev/null || { sleep 5; rm -rf "$tmp" || true; }
}
trap cleanup EXIT

warn_c="-O2 -Wall -Wextra -Werror -pedantic-errors"
warn_cpp="-Wall -Wextra -Werror -Wshadow -pedantic-errors"
strict="-DD_CFG_ENV_ISO_STRICT=1 -DRE_STD_CFG_ISO_STRICT=1"
# the fused tier's: the host's fused multiply-add
fused=""
[[ "$(uname -m)" == x86_64 ]] && fused="-march=x86-64-v3"
# the compiled tier's: the language declared, and the folders of the sources
# that define it, its entry for C, and the interpreter
compiled="-DD_CFG_MATH_EXPR_COMPILED=1"
language="src/djinterp/modules/math/cpp/expr"
interp="src/djinterp/modules/interp/cpp"

# the tests, and the names asked for
find tests/djinterp/modules/math/c -name 't_*.c' | sort > "$tmp/harnesses"
find tests/djinterp/modules/math/cpp -name 't_*_face.cpp' | sort > "$tmp/faces"
for name in ${names[@]+"${names[@]}"}; do
    if ! grep -q -E "/${name}\.(c|cpp)\$" "$tmp/harnesses" "$tmp/faces"; then
        echo "no harness or face test named $name" >&2
        exit 2
    fi
done

# wanted <name>
#   whether the test of that name is to run: every one when none was named.
wanted() {
    local name
    [[ ${#names[@]} -eq 0 ]] && return 0
    for name in "${names[@]}"; do
        [[ "$name" == "$1" ]] && return 0
    done
    return 1
}

# the msvc tier's: MinGW-w64's compilers, where its model of the C library
# lies, and what each test is built with: long double as wide as double, none of
# the older C library's own inline functions, what the model takes the place of
# (msvc_model.h), the stack CMake asks for, and no DLL of MinGW-w64's
mingw="x86_64-w64-mingw32"
model="tests/djinterp/modules/math/msvc"
narrow="-mlong-double-64 -D__USE_MINGW_ANSI_STDIO=0 -D__CRT__NO_INLINE"
msvc="$narrow -DD_TESTING=1 -include $model/msvc_model.h -static"
msvc="$msvc -Wl,--allow-multiple-definition -Wl,--stack,8388608"
runner=""

# model_step <command ...>
#   one step of the model's making: what it says shown, and the run ended,
# where it fails.
model_step() {
    local log
    if ! log="$("$@" 2>&1)"; then
        echo "the model of MSVC cannot be made: $*" >&2
        head -n 5 <<< "$log" >&2
        exit 2
    fi
}

# model_make
#   the model of MSVC's C library, as a libm.a for each language that names
# what every test links: the model's own objects, the Universal CRT's functions
# by an import library, and core v2's units, for a face test that calls them;
# and wine, by which each test is run, with a folder of its own.
model_make() {
    local tool dll name unit units="$tmp/units"
    for tool in gcc-posix g++-posix objdump dlltool ar; do
        if ! command -v "$mingw-$tool" > /dev/null 2>&1; then
            echo "$mingw-$tool not found: the msvc tier needs MinGW-w64 and" \
                 "wine. On Ubuntu:" >&2
            echo "  sudo apt-get install g++-mingw-w64-x86-64-posix wine64" >&2
            exit 2
        fi
    done
    runner="$(command -v wine64 || command -v wine ||
              ls /usr/lib/wine/wine64 2> /dev/null)"
    dll="$(find -L /usr/lib /usr/local/lib /opt \
                -path '*x86_64-windows/ucrtbase.dll' 2> /dev/null | head -n 1)"
    if [[ -z "$runner" || -z "$dll" ]]; then
        echo "wine not found, or its ucrtbase.dll: the msvc tier runs the" \
             "tests by it. On Ubuntu: sudo apt-get install wine64" >&2
        exit 2
    fi

    mkdir -p "$tmp/msvc-c" "$tmp/msvc-c++" "$units"
    # shellcheck disable=SC2086
    model_step "$mingw-gcc-posix" -std=gnu17 -O1 -fno-builtin $narrow \
               -c "$model/msvc_model.c" -o "$tmp/model.o"
    # shellcheck disable=SC2086
    model_step "$mingw-g++-posix" -std=c++17 -O1 $narrow \
               -c "$model/msvc_streams.cpp" -o "$tmp/streams.o"
    for unit in src/djinterp/modules/parse/c/expr/*.c \
                src/djinterp/modules/parse/c/{diagnostic,storage}.c; do
        # shellcheck disable=SC2086
        model_step "$mingw-gcc-posix" -std=c17 -O1 $narrow -DD_TESTING=1 \
                   -Iinc -c "$unit" -o "$units/$(basename "$unit" .c).o"
    done
    model_step "$mingw-ar" rcs "$tmp/units.a" "$units"/*.o

    # the functions the DLL has, of double and of float, by its own names
    "$mingw-objdump" -p "$dll" |
        awk '/\[Ordinal\/Name Pointer\] Table/ { on = 1; next }
             on && /\[/ { print $NF }' | sort -u > "$tmp/exports"
    {
        echo "LIBRARY ucrtbase.dll"
        echo "EXPORTS"
        echo "__stdio_common_vsprintf"
        echo "__stdio_common_vsscanf"
        for name in acos acosh asin asinh atan atan2 atanh cbrt ceil copysign \
                    cos cosh erf erfc exp exp2 expm1 fabs fdim floor fma fmax \
                    fmin fmod frexp hypot ilogb ldexp lgamma llrint llround \
                    log log10 log1p log2 logb lrint lround modf nan nearbyint \
                    nextafter pow remainder remquo rint round scalbln scalbn \
                    sin sinh sqrt tan tanh tgamma trunc; do
            grep -x -e "$name" -e "${name}f" "$tmp/exports"
        done
    } > "$tmp/ucrt.def"
    model_step "$mingw-dlltool" -d "$tmp/ucrt.def" -l "$tmp/ucrt.a"
    echo "INPUT ( $tmp/model.o ) GROUP ( $tmp/ucrt.a $tmp/units.a )" \
        > "$tmp/msvc-c/libm.a"
    echo "INPUT ( $tmp/streams.o $tmp/model.o )" \
         "GROUP ( $tmp/ucrt.a $tmp/units.a )" > "$tmp/msvc-c++/libm.a"

    # wine's folder, made once; Ubuntu's 9.0 wants XDG_RUNTIME_DIR to be there
    export WINEPREFIX="${WINEPREFIX:-$tmp/wine}" WINEARCH=win64 WINEDEBUG=-all
    export WINEDLLOVERRIDES="mscoree,mshtml="
    export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-$tmp}"
    mkdir -p "$XDG_RUNTIME_DIR"
    model_step "$runner" wineboot -u
}

# rung_flags <rung>
#   the flags that select one of the C++ ladder's rungs.
rung_flags() {
    case "$1" in
        c++98-strict) echo "-std=c++98 $strict" ;;
        c++98|c++03)  echo "-std=$1 -Wno-variadic-macros" ;;
        *)            echo "-std=$1" ;;
    esac
}

# mode_flags <mode>
#   what a build is given for its mode, after a space: plain, nothing; testing;
# or bare, without exceptions, and memory kept back.
mode_flags() {
    case "$1" in
        testing) echo " -DD_TESTING=1" ;;
        bare)    echo " -fno-exceptions" \
                      "-DD_CFG_MATH_EXPR_MEMORY_RESERVE=65536" ;;
    esac
}

# core_of <c++ compiler> <bits> <mode>
#   the archive of core v2's units a face test links, by the C compiler of
# its C++ compiler's, at its width and in its mode; C has no bare one.
core_of() {
    local cc="gcc"
    [[ "$1" == clang++ ]] && cc="clang"
    echo "$tmp/core-$cc-$2-${3/bare/plain}.a"
}

# objects_of <face test> <c++ compiler> <bits> <mode>
#   the objects a face test of the compiled tier links, each built by that
# compiler, at that width and in that mode: the expression language's source;
# before it its entry for C, and the interpreter's sources, where the test's
# banner builds them.
objects_of() {
    local kind kinds="language" all=""
    grep -q -F "expr/expr_entry.cpp" "$1" && kinds="entry $kinds"
    grep -q -F "modules/interp/cpp/" "$1" && kinds="djins evaluate read $kinds"
    for kind in $kinds; do
        all="$all${all:+ }$tmp/$kind-$2-$3-$4.o"
    done
    echo "$all"
}

# object_build <object>
#   the command that builds one of them, but where the object goes: math's as
# the tests are built, optimized; the interpreter's, whose own suites build
# them so, with neither.
object_build() {
    local kind cxx bits mode arch="" flag how="-O2 $warn_cpp" source
    IFS='-' read -r kind cxx bits mode <<< "$(basename "$1" .o)"
    [[ "$bits" == 32 ]] && arch=" -m32"
    flag="$(mode_flags "$mode")"
    case "$kind" in
        language) source="$language/expr.cpp" ;;
        entry)    source="$language/expr_entry.cpp" ;;
        read)     source="$interp/language.cpp"; how="-O0 -w" ;;
        *)        source="$interp/$kind.cpp"; how="-O0 -w" ;;
    esac
    echo "$cxx -std=c++17 $how $compiled$arch$flag -Iinc -c $source"
}

# archives_of <face test> <c++ compiler> <bits> <mode>
#   the archives a face test of the compiled tier links: core v2's units; before
# them the djin's, where the test's banner builds the interpreter.
archives_of() {
    local core
    core="$(core_of "$2" "$3" "$4")"
    grep -q -F "modules/interp/cpp/" "$1" &&
        core="${core/core-/djin-} $core"
    echo "$core"
}

core_units="$(ls src/djinterp/modules/parse/c/expr/*.c | sort)
src/djinterp/modules/parse/c/diagnostic.c
src/djinterp/modules/parse/c/storage.c"
# the module's djin and its settings, and what they and the interpreter call
djin_units="src/djinterp/modules/math/c/math_djin.c
src/djinterp/modules/math/c/settings.c"
called_units="src/djinterp/modules/interp/c/djin.c
$(ls src/djinterp/modules/parse/c/cli/arg_parser/*.c | sort)
$(ls src/djinterp/c/filesys/file_{common,desc,dir,io,open,ops}.c)
$(ls src/djinterp/c/filesys/file_{path,seek,stat,temp}.c)
$(ls src/djinterp/c/option/option_{common,env,env_registry,set_common}.c)
$(ls src/djinterp/c/text/{command_line,float_text,text_distance,text_wrap}.c)
$(ls src/djinterp/c/util/{dregex,dvalue,sink_common}.c)
src/djinterp/c/dio.c
src/djinterp/c/dstdlib.c
src/djinterp/c/text/symbol/ascii.c
src/djinterp/c/text/unicode/utf.c"
# filesys, among them, needs a 32-bit glibc's large files
large="-D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64"

# the builds, one a line: "<name>|<label>|<source>|<compiler and flags>",
# for a face test "|<archives>", core v2's units it links (core_of), and in the
# compiled tier the djin's (archives_of) and "|<objects>", the language's source
# and the rest it links (objects_of)
: > "$tmp/jobs"
host_bits="$(getconf LONG_BIT 2>/dev/null || echo 64)"
while read -r src; do
    t="$(basename "$src" .c)"
    wanted "$t" || continue
    [[ "$tier" == compiled ]] && continue
    if [[ "$tier" == smoke ]]; then
        echo "$t|gcc-c99|$src|gcc -std=c99 $warn_c" >> "$tmp/jobs"
        continue
    fi
    if [[ "$tier" == msvc ]]; then
        echo "$t|mingw-c17-msvc|$src|$mingw-gcc-posix -std=c17 $warn_c $msvc" \
             "-L$tmp/msvc-c" >> "$tmp/jobs"
        continue
    fi
    if [[ "$tier" == fused ]]; then
        {
            for cc in gcc clang; do
                echo "$t|$cc-gnu11-fused|$src|$cc -std=gnu11 $warn_c $fused"
            done
            if grep -q '__cplusplus >= 201402L' "$src"; then
                for cxx in g++ clang++; do
                    for std in gnu++14 gnu++20; do
                        echo "$t|$cxx-$std-fused|$src|$cxx -x c++" \
                             "-std=$std $warn_c $fused"
                    done
                done
            fi
        } >> "$tmp/jobs"
        continue
    fi
    {
        for cc in gcc clang; do
            for std in c99 c11; do
                echo "$t|$cc-$std|$src|$cc -std=$std $warn_c"
            done
        done
        for cxx in g++ clang++; do
            echo "$t|$cxx-c++98-strict|$src|$cxx -x c++ -std=c++98 $warn_c" \
                 "$strict"
        done
        for cc in gcc clang; do
            echo "$t|$cc-c99-m32-sse|$src|$cc -std=c99 $warn_c -m32 -msse2" \
                 "-mfpmath=sse"
        done
        echo "$t|gcc-c99-m32-x87|$src|gcc -std=c99 $warn_c -m32"
        for cxx in g++ clang++; do
            echo "$t|$cxx-c++98-strict-m32-sse|$src|$cxx -x c++ -std=c++98" \
                 "$warn_c $strict -m32 -msse2 -mfpmath=sse"
        done
        echo "$t|g++-c++98-strict-m32-x87|$src|g++ -x c++ -std=c++98 $warn_c" \
             "$strict -m32"
        if grep -q '__cplusplus >= 201402L' "$src"; then
            for cxx in g++ clang++; do
                for std in c++14 c++20; do
                    echo "$t|$cxx-$std|$src|$cxx -x c++ -std=$std $warn_c"
                done
            done
        fi
        if grep -q -e '-mlong-double-64' "$src"; then
            for width in 64 128; do
                echo "$t|gcc-c99-long-double-$width|$src|gcc -std=c99 $warn_c" \
                     "-mlong-double-$width"
            done
        fi
        if grep -q -e '-DD_CFG_MATH_LAST_PHASE=' "$src"; then
            for phase in 1:never 3:always; do
                echo "$t|gcc-c99-last-${phase#*:}|$src|gcc -std=c99 $warn_c" \
                     "-DD_CFG_MATH_LAST_PHASE=${phase%:*}"
            done
        fi
        if grep -q -e '-DD_CFG_MATH_GEOMETRY=' "$src"; then
            echo "$t|gcc-c99-geometry-fast|$src|gcc -std=c99 $warn_c" \
                 "-DD_CFG_MATH_GEOMETRY=2"
        fi
    } >> "$tmp/jobs"
done < "$tmp/harnesses"
while read -r src; do
    t="$(basename "$src" .cpp)"
    wanted "$t" || continue
    if [[ "$tier" == smoke ]]; then
        for rung in c++98-strict c++14 c++20; do
            echo "$t|g++-$rung-$host_bits-plain|$src|g++" \
                 "$(rung_flags "$rung") $warn_cpp|$(core_of g++ \
                 "$host_bits" plain)" >> "$tmp/jobs"
        done
        continue
    fi
    if [[ "$tier" == msvc ]]; then
        echo "$t|mingw-c++20-msvc|$src|$mingw-g++-posix -std=c++20 $warn_cpp" \
             "$msvc -Wa,-mbig-obj -L$tmp/msvc-c++" >> "$tmp/jobs"
        continue
    fi
    if [[ "$tier" == fused ]]; then
        for cxx in g++ clang++; do
            for mode in plain testing; do
                flag=""
                [[ "$mode" == testing ]] && flag=" -DD_TESTING=1"
                echo "$t|$cxx-gnu++17-$host_bits-$mode-fused|$src|$cxx" \
                     "-std=gnu++17 $warn_cpp $fused$flag|$(core_of "$cxx" \
                     "$host_bits" "$mode")" >> "$tmp/jobs"
            done
        done
        continue
    fi
    if [[ "$tier" == compiled ]]; then
        grep -q -F "D_CFG_MATH_EXPR_COMPILED=1" "$src" || continue
        for cxx in g++ clang++; do
            for bits in 64 32; do
                arch=""
                [[ "$bits" == 32 ]] && arch=" -m32"
                for rung in c++11 c++17 c++23; do
                    for mode in plain testing bare; do
                        if [[ "$mode" == bare ]]; then
                            [[ "$rung" == c++17 ]] || continue
                            grep -q -e '-fno-exceptions' "$src" || continue
                        fi
                        flag="$(mode_flags "$mode")"
                        echo "$t|$cxx-$rung-$bits-$mode-compiled|$src|$cxx" \
                             "$(rung_flags "$rung") $warn_cpp" \
                             "$compiled$arch$flag|$(archives_of "$src" \
                             "$cxx" "$bits" "$mode")|$(objects_of "$src" \
                             "$cxx" "$bits" "$mode")"
                    done
                done
            done
        done >> "$tmp/jobs"
        continue
    fi
    for cxx in g++ clang++; do
        for bits in 64 32; do
            arch=""
            [[ "$bits" == 32 ]] && arch=" -m32"
            for rung in c++98-strict c++98 c++03 c++11 c++14 c++17 c++20 \
                        c++23; do
                for mode in plain testing; do
                    flag=""
                    [[ "$mode" == testing ]] && flag=" -DD_TESTING=1"
                    echo "$t|$cxx-$rung-$bits-$mode|$src|$cxx" \
                         "$(rung_flags "$rung") $warn_cpp$arch$flag|$(core_of \
                         "$cxx" "$bits" "$mode")"
                done
            done
        done
    done >> "$tmp/jobs"
done < "$tmp/faces"

if [[ "$list" -eq 1 ]]; then
    awk -F'|' '$5 != "" { print $5 }' "$tmp/jobs" | tr ' ' '\n' | sort -u |
        while read -r archive; do
            what="$(basename "$archive" .a)"
            IFS='-' read -r kind cc bits mode <<< "$what"
            arch=""
            [[ "$bits" == 32 ]] && arch=" -m32"
            flag=""
            [[ "$mode" == testing ]] && flag=" -DD_TESTING=1"
            units="$core_units"
            [[ "$kind" == djin ]] && units="$djin_units"
            [[ "$kind$bits" == djin32 ]] && arch="$arch $large"
            echo "$what.a: each of $(echo $units) by $cc -std=c99" \
                 "-O2 -Wall -Wextra -Werror -pedantic-errors" \
                 "-D_XOPEN_SOURCE=700$arch$flag -Iinc -c, then ar rcs"
            [[ "$kind" == djin ]] &&
                echo "$what.a: each of $(echo $called_units) by $cc" \
                     "-std=c99 -O0 -w -D_XOPEN_SOURCE=700$arch$flag -Iinc" \
                     "-c, before it"
        done
    awk -F'|' '$6 != "" { print $6 }' "$tmp/jobs" | tr ' ' '\n' | sort -u |
        while read -r object; do
            echo "$(basename "$object"): $(object_build "$object")"
        done
    awk -F'|' -v tmp="$tmp/" \
        '{ gsub(tmp, "", $5); gsub(tmp, "", $6)
           print $1 " " $2 ": " $4 " -Iinc " $3 \
                 ( ($6 != "") ? " " $6 : "" ) \
                 ( ($5 != "") ? " " $5 : "" ) " -lm" }' "$tmp/jobs"
    exit 0
fi

# what the tier needs: the compilers, and for full and compiled their 32-bit
# libraries
if [[ "$tier" == smoke ]]; then
    compilers="gcc g++"
else
    compilers="gcc g++ clang clang++"
fi
if [[ "$tier" == msvc ]]; then
    compilers="$mingw-gcc-posix $mingw-g++-posix"
    model_make
fi
export runner
for cc in $compilers; do
    if ! command -v "$cc" > /dev/null 2>&1; then
        echo "$cc not found: the $tier tier needs $compilers" >&2
        exit 2
    fi
done
if [[ "$tier" == fused ]]; then
    printf '%s\n' 'int main(void) { volatile double a = 1.0 + 0x1p-30;' \
        '  return (__builtin_fma(a, a, -(a * a)) == 0x1p-60) ? 0 : 1; }' \
        > "$tmp/fma.c"
    if ! { gcc -std=gnu11 -O0 $fused "$tmp/fma.c" -o "$tmp/fma" &&
           "$tmp/fma"; } > /dev/null 2>&1; then
        echo "no fused multiply-add on this host: the fused tier needs one" >&2
        exit 2
    fi
fi
if ! command -v ar > /dev/null 2>&1; then
    echo "ar not found: the face tests link an archive of core v2's units" >&2
    exit 2
fi
if [[ "$tier" == full || "$tier" == compiled ]]; then
    printf '#include <math.h>\nint main(void) { return (int)sqrt(0.0); }\n' \
        > "$tmp/probe.c"
    for cc in $compilers; do
        lang="c"
        [[ "$cc" == *++ ]] && lang="c++"
        if ! "$cc" -m32 -x "$lang" "$tmp/probe.c" -o "$tmp/probe" -lm \
                > /dev/null 2>&1; then
            echo "$cc -m32 cannot build and link a program: the $tier tier" \
                 "needs 32-bit libraries. On Ubuntu:" >&2
            echo "  sudo apt-get install gcc-multilib g++-multilib" \
                 "lib32stdc++-13-dev libc6-dev-i386" >&2
            exit 2
        fi
    done
fi

# core v2's units, and the djin's, each archive the jobs name built once; what
# the djin calls, which other suites build, with no optimization and no warning
for archive in $(awk -F'|' '$5 != "" { print $5 }' "$tmp/jobs" |
                     tr ' ' '\n' | sort -u); do
    IFS='-' read -r kind cc bits mode <<< "$(basename "$archive" .a)"
    arch=""
    [[ "$bits" == 32 ]] && arch="-m32"
    flag=""
    [[ "$mode" == testing ]] && flag="-DD_TESTING=1"
    dir="${archive%.a}"
    mkdir -p "$dir"
    units="$core_units"
    [[ "$kind" == djin ]] && units="$djin_units $called_units"
    [[ "$kind$bits" == djin32 ]] && arch="$arch $large"
    for unit in $units; do
        how="-O2 -Wall -Wextra -Werror -pedantic-errors"
        grep -q -x -F "$unit" <<< "$called_units" && how="-O0 -w"
        # shellcheck disable=SC2086
        if ! log="$("$cc" -std=c99 $how -D_XOPEN_SOURCE=700 $arch $flag \
                         -Iinc -c "$unit" \
                         -o "$dir/$(basename "$unit" .c).o" 2>&1)"; then
            echo "$unit does not build by $cc $arch $flag:" >&2
            grep -m1 'error' <<< "$log" >&2
            exit 2
        fi
    done
    ar rcs "$archive" "$dir"/*.o
done

# the expression language's source and the rest, each object the jobs name built
# once, as many at a time as the tests: the language's a minute or more, and up
# to 2 GB, each
awk -F'|' '$6 != "" { print $6 }' "$tmp/jobs" | tr ' ' '\n' | sort -u |
    while read -r object; do
        echo "$object|$(object_build "$object")"
    done > "$tmp/objects"
cat > "$tmp/object.sh" <<'EOF'
#!/usr/bin/env bash
IFS='|' read -r object cmd <<< "$1"
# shellcheck disable=SC2086
if ! log="$($cmd -o "$object" 2>&1)"; then
    echo "it does not build: $cmd" >&2
    grep -m1 'error' <<< "$log" >&2
    exit 1
fi
EOF
if [[ -s "$tmp/objects" ]]; then
    echo "the expression language's source, and what its tests link beside" \
         "it: $(wc -l < "$tmp/objects") builds"
    tr '\n' '\0' < "$tmp/objects" |
        xargs -0 -P "$jobs" -I{} bash "$tmp/object.sh" {} || exit 2
fi

# one build: compile in the tree, link core v2's units for a face test, and in
# the compiled tier the expression language's source and the rest, run, report
# the run's last line
cat > "$tmp/one.sh" <<'EOF'
#!/usr/bin/env bash
IFS='|' read -r name label src cmd core language <<< "$1"
exe="$(mktemp "$2/t.XXXXXX")"
# shellcheck disable=SC2086
if ! log="$($cmd -Iinc "$src" -o "$exe" $language $core -lm 2>&1)"; then
    echo "$name $label BUILD-FAIL $(grep -m1 'error' <<< "$log" | cut -c1-200)"
    rm -f "$exe"
    exit 0
fi
# (bash's own notice of a crash goes nowhere: the line below reports it)
{ $runner "$exe" > "$exe.out" 2>&1; } 2> /dev/null
status=$?
last="$(tail -n 1 "$exe.out" | tr -d '\r')"
rm -f "$exe" "$exe.out"
if [[ $status -eq 0 && "$last" =~ ,\ 0\ failures$ ]]; then
    echo "$name $label ok $last"
else
    echo "$name $label RUN-FAIL(exit $status) $last"
fi
EOF

total="$(wc -l < "$tmp/jobs")"
if [[ "$total" -eq 0 ]]; then
    echo "no builds to run" >&2
    exit 2
fi
for cc in $compilers; do
    echo "$cc: $("$cc" --version | head -n 1)"
done
echo "math tests, $tier tier: $total builds of" \
     "$(cut -d'|' -f1 "$tmp/jobs" | sort -u | wc -l) tests, $jobs at a time"
start="$(date +%s)"
tr '\n' '\0' < "$tmp/jobs" |
    xargs -0 -P "$jobs" -I{} bash "$tmp/one.sh" {} "$tmp" |
    {
        count=0
        report="$start"
        while IFS= read -r line; do
            echo "$line" >> "$tmp/results"
            count=$((count + 1))
            read -r _ _ verdict _ <<< "$line"
            [[ "$verdict" == ok ]] || echo "  $line"
            # progress, with no estimate of the time left: the harnesses
            # come first, and one of their builds can take minutes where a
            # face test's takes seconds
            now="$(date +%s)"
            if (( now - report >= 60 )); then
                echo "  $count of $total builds in $((now - start))s"
                report="$now"
            fi
        done
    }
spent=$(( $(date +%s) - start ))

touch "$tmp/results"
sort -o "$tmp/results" "$tmp/results"
ran="$(wc -l < "$tmp/results")"
passed="$(awk '$3 == "ok"' "$tmp/results" | wc -l)"
awk '{ n[$1]++; if ($3 == "ok") k[$1]++ }
     END { for (t in n)
               printf "  %-26s %3d builds, %3d pass\n", t, n[t], k[t] }' \
    "$tmp/results" | sort
if [[ -n "$save" ]]; then
    cp "$tmp/results" "$save"
fi
echo "$ran of $total builds ran, $passed pass, in ${spent}s with $jobs job(s)"
if [[ "$ran" -ne "$total" || "$passed" -ne "$total" ]]; then
    exit 1
fi
exit 0
