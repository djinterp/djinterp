#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                 check_dstdint.sh
#
# Builds re_std's dstdint.h in the configurations its two checks were written
# for, and runs them: src/re_std/c/cstdint/dstdint.c, which holds the
# header's claims for the compiler to check wherever it is compiled, and
# tests/re_std/c/cstdint/t_dstdint.c, the harness that prints and reads back
# every type's limits with every format and checks the digits. Beside
# dstdint.c goes src/djinterp/env/env_arch.c, which holds env's own word on a
# pointer's width to the compiler's, as dstdint.c holds re_std's: the two
# libraries state it apart, and must agree on every target. Each row is one
# configuration, of one of five kinds:
#     unit     dstdint.c compiled, then env_arch.c the same way (checked, not
#              linked), every warning an error: natively from C99 and C++98
#              up, on both backends, in 32-bit processes, and with the
#              predefined types or the platform's headers taken away
#              (RE_STD_INTERNAL_STDINT_USE_LIMITS, RE_STD_HAS_HEADER_INTTYPES,
#              RE_STD_HAS_HEADER_STDINT), as a compiler or library without
#              them builds it; and for other targets with Clang, whose C++11
#              build on the header's own backend holds each format macro to
#              the specifier Clang predefines for the type, and with zig's C
#              libraries
#     header   dstdint.h alone, in C++98's default mode with -Wlong-long on,
#              as a program that only declares with it builds it: on the
#              header's own backend, where a 64-bit type is long long (a
#              32-bit process, 64-bit Windows) and the header must quiet
#              the extension's warning itself
#     run      the harness and dstdint.c built, linked and run; a row passes
#              when the harness reports no failed check
#     free     the harness compiled as a freestanding target's build
#              (T_DSTDINT_FREESTANDING): every format passed to a function
#              with GCC's format attribute, for -Wformat to check
#     error    dstdint.c compiled with a configuration the header must
#              refuse; a row passes when the compile fails with the header's
#              own #error, the text the row names
#   A configuration that cannot be built is a failure, not a pass: the
# 32-bit rows need the multilib packages and the zig rows zig, and a row
# whose compiler cannot build for its target fails the run unless
# ALLOW_SKIP=1 says the gap is known. The number of configurations that
# reported is compared with the matrix's, so that a row lost to an edit fails
# too. CI runs it on every push and pull request (the repository's
# .github/workflows/ci.yml, its filesys job, whose runner has both), so that
# no row is skipped there.
#
#   usage:   bash scripts/ci/check_dstdint.sh
#   env:     ZIG             the zig command (default: python3 -m ziglang,
#                            pip's ziglang, at the version
#                            scripts/ci/filesys_requirements.txt pins)
#            ALLOW_SKIP      1 lets a configuration whose compiler cannot
#                            build for its target be skipped
#            EXPECT_CONFIGS  the number of configurations that must report
#                            (default: the matrix's); empty for no check
#   exit:    0 when every configuration passes, none was skipped without
#            leave and the count is right; 1 otherwise; 2 when the run
#            cannot be made
#
# path:      /scripts/ci/check_dstdint.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
#                                                            revised: 2026.12.28
#*******************************************************************************
# the flag lists below are split into words on purpose, everywhere
# shellcheck disable=SC2086
set -u

root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root" || exit 2

zig="${ZIG-python3 -m ziglang}"
allow_skip="${ALLOW_SKIP-0}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

unit="src/re_std/c/cstdint/dstdint.c"
width="src/djinterp/env/env_arch.c"
harness="tests/re_std/c/cstdint/t_dstdint.c"
header="inc/re_std/c/cstdint/dstdint.h"
warn="-Wall -Wextra -Werror"
fmt="-Wformat=2"
own="-DRE_STD_CFG_STDINT_BACKEND=RE_STD_CFG_STDINT_BACKEND_OWN"
platform="-DRE_STD_CFG_STDINT_BACKEND=RE_STD_CFG_STDINT_BACKEND_PLATFORM"
strict="-pedantic-errors -DRE_STD_CFG_ISO_STRICT=1"
limits="-DRE_STD_INTERNAL_STDINT_USE_LIMITS=1"
no_inttypes="-DRE_STD_HAS_HEADER_INTTYPES=0"
no_headers="-DRE_STD_HAS_HEADER_INTTYPES=0 -DRE_STD_HAS_HEADER_STDINT=0"
cpp="-x c++"
free="-ffreestanding -nostdlibinc"
passes=0
failures=0
skips=0

# the rows:
#   label | kind | compiler | flags | the text an error row expects
# The compiler is gcc, g++, clang, clang++ or zig (zig cc, its target in the
# flags). A C++ row says -x c++, since both files are C sources.
rows=(
    # dstdint.c, natively
    "C99|unit|gcc|-std=c99 -pedantic-errors|"
    "C11|unit|gcc|-std=c11 -pedantic-errors|"
    "C17, own|unit|gcc|-std=c17 -pedantic-errors $own|"
    "C2x|unit|clang|-std=c2x -pedantic-errors|"
    "C11, own|unit|clang|-std=c11 -pedantic-errors $own|"
    "ISO strict C++98|unit|g++|$cpp -std=c++98 $strict|"
    "C++98, default mode|unit|g++|$cpp -std=c++98 -pedantic-errors -Wlong-long|"
    "C++11, own|unit|g++|$cpp -std=c++11 -pedantic-errors $own|"
    "C++20|unit|g++|$cpp -std=c++20 -pedantic-errors|"
    "ISO strict C++98|unit|clang++|$cpp -std=c++98 $strict|"
    "C++17, own|unit|clang++|$cpp -std=c++17 -pedantic-errors $own|"
    # dstdint.c, 32-bit
    "C99, 32-bit|unit|gcc|-m32 -std=c99 -pedantic-errors|"
    "C11, 32-bit, own|unit|gcc|-m32 -std=c11 -pedantic-errors $own|"
    "ISO strict C++98, 32-bit|unit|g++|-m32 $cpp -std=c++98 $strict|"
    "C++11, 32-bit, own|unit|clang++|-m32 $cpp -std=c++11 -pedantic-errors $own|"
    # dstdint.c, with what a compiler or library lacks taken away
    "C99, no predefined types|unit|gcc|-std=c99 -pedantic-errors $own $limits|"
    "C99, 32-bit, no predefined types|unit|gcc|-m32 -std=c99 -pedantic-errors $own $limits|"
    "C++98, no predefined types|unit|g++|$cpp -std=c++98 -pedantic-errors -Wlong-long $own $limits|"
    "C99, <stdint.h> alone|unit|gcc|-std=c99 -pedantic-errors $no_inttypes|"
    "C99, no <stdint.h>|unit|clang|-std=c99 -pedantic-errors $no_headers|"
    # dstdint.h alone, on its own backend where int64_t is long long
    "C++98, default mode, 32-bit, own|header|g++|-m32 $cpp -std=c++98 -pedantic-errors -Wlong-long $own|"
    "C++98, default mode, 32-bit, own|header|clang++|-m32 $cpp -std=c++98 -pedantic-errors -Wlong-long $own|"
    "C++98, default mode, 32-bit, no predefined types|header|g++|-m32 $cpp -std=c++98 -pedantic-errors -Wlong-long $own $limits|"
    "C++98, default mode, x86_64-windows-gnu, own|header|zig|-target x86_64-windows-gnu $cpp -std=c++98 -pedantic-errors -Wlong-long $own|"
    # the harness, run
    "C99|run|gcc|-std=c99 $fmt|"
    "C11, own|run|gcc|-std=c11 $fmt $own|"
    "C11, the platform's types redeclared|run|gcc|-std=c11 $fmt -DT_DSTDINT_WITH_SYSTEM|"
    "C2x|run|clang|-std=c2x $fmt|"
    "C17, own, the platform's types redeclared|run|clang|-std=c17 $fmt $own -DT_DSTDINT_WITH_SYSTEM|"
    "ISO strict C++98|run|g++|$cpp -std=c++98 $strict $fmt|"
    "C++11|run|g++|$cpp -std=c++11 $fmt|"
    "C++20, own, the platform's types redeclared|run|g++|$cpp -std=c++20 $fmt $own -DT_DSTDINT_WITH_SYSTEM|"
    "ISO strict C++98, own|run|clang++|$cpp -std=c++98 $strict $fmt $own|"
    "C99, 32-bit|run|gcc|-m32 -std=c99 $fmt|"
    "C11, 32-bit, own|run|clang|-m32 -std=c11 $fmt $own|"
    "ISO strict C++98, 32-bit|run|g++|-m32 $cpp -std=c++98 $strict $fmt|"
    "C99, no predefined types|run|gcc|-std=c99 $fmt $own $limits|"
    "C99, 32-bit, no predefined types|run|gcc|-m32 -std=c99 $fmt $own $limits|"
    "C99, <stdint.h> alone|run|gcc|-std=c99 $fmt $no_inttypes|"
    "C99, no <stdint.h>|run|clang|-std=c99 $fmt $no_headers|"
    # the harness, freestanding
    "arm-none-eabi|free|clang|--target=arm-none-eabi $free -std=c11|"
    "thumbv6m-none-eabi|free|clang|--target=thumbv6m-none-eabi $free -std=c99|"
    "riscv32-unknown-elf|free|clang|--target=riscv32-unknown-elf $free -std=c11|"
    "msp430-none-elf|free|clang|--target=msp430-none-elf $free -std=c11|"
    "avr|free|clang|--target=avr -mmcu=atmega328p $free -std=c11|"
    "x86_64-windows-gnu|free|zig|-target x86_64-windows-gnu -ffreestanding -std=c11|"
    "x86-windows-gnu|free|zig|-target x86-windows-gnu -ffreestanding -std=c11|"
    # dstdint.c for other targets: freestanding, C11 and Clang's C++11
    # oracle; and with zig's C libraries, hosted
    "arm-none-eabi|unit|clang|--target=arm-none-eabi $free -std=c11|"
    "arm-none-eabi, own|unit|clang|--target=arm-none-eabi $free $cpp -std=c++11 $own|"
    "riscv32-unknown-elf, own|unit|clang|--target=riscv32-unknown-elf $free $cpp -std=c++11 $own|"
    "msp430-none-elf|unit|clang|--target=msp430-none-elf $free -std=c11|"
    "msp430-none-elf, own|unit|clang|--target=msp430-none-elf $free $cpp -std=c++11 $own|"
    "avr|unit|clang|--target=avr -mmcu=atmega328p $free -std=c11|"
    "avr, own|unit|clang|--target=avr -mmcu=atmega328p $free $cpp -std=c++11 $own|"
    "aarch64-none-elf, own|unit|clang|--target=aarch64-none-elf $free $cpp -std=c++11 $own|"
    "x86_64-windows-gnu|unit|zig|-target x86_64-windows-gnu -std=c11|"
    "x86_64-windows-gnu, own|unit|zig|-target x86_64-windows-gnu $cpp -std=c++11 $own|"
    "x86-windows-gnu, own|unit|zig|-target x86-windows-gnu $cpp -std=c++11 $own|"
    "aarch64-macos|unit|zig|-target aarch64-macos -std=c11|"
    "aarch64-macos, own|unit|zig|-target aarch64-macos $cpp -std=c++11 $own|"
    "x86_64-freebsd, own|unit|zig|-target x86_64-freebsd $cpp -std=c++11 $own|"
    "x86_64-netbsd, own|unit|zig|-target x86_64-netbsd $cpp -std=c++11 $own|"
    "x86_64-linux-musl|unit|zig|-target x86_64-linux-musl -std=c11|"
    "x86_64-linux-musl, own|unit|zig|-target x86_64-linux-musl $cpp -std=c++11 $own|"
    "wasm32-wasi, own|unit|zig|-target wasm32-wasi $cpp -std=c++11 $own|"
    # what the header must refuse
    "a backend misspelled|error|gcc|-std=c99 -DRE_STD_CFG_STDINT_BACKEND=RE_STD_CFG_STDINT_BACKEND_OWNN|not a RE_STD_CFG_STDINT_BACKEND_* value"
    "the platform pinned, without <stdint.h>|error|gcc|-std=c99 $platform $no_headers|the platform's <stdint.h> is unusable"
)


# pass <line>, fail <line> [detail file], skip <line>
#   report one configuration and count it; a skip fails the run unless
# ALLOW_SKIP=1.
pass() {
    echo "ok    $1"
    passes=$((passes + 1))
}

fail() {
    echo "FAIL  $1"
    [[ -n "${2-}" ]] && grep -E "error|FAIL|failed" "$2" | head -8 |
        sed 's/^/        /'
    failures=$((failures + 1))
}

skip() {
    echo "skip  $1"
    skips=$((skips + 1))
}

# compiler <name>
#   the command for a row's compiler: zig's is zig cc, which must have -c
# where the others take -fsyntax-only, since it passes -c itself.
compiler() {
    case "$1" in
        zig) echo "$zig cc" ;;
        *)   echo "$1" ;;
    esac
}

# can_build <command> <flags...>
#   succeeds when the command can compile for the flags' target and
# machine: a 32-bit row needs the multilib packages, a cross row the target,
# a zig row zig.
can_build() {
    local cc="$1"
    shift
    printf 'int d_internal_probe;\n' |
        $cc "$@" -x c -c - -o "$tmp/probe.o" > /dev/null 2>&1
}

# can_link <command> <machine...>
#   succeeds when the command can build and link a program for the machine.
can_link() {
    local cc="$1"
    shift
    printf 'int main(void) { return 0; }\n' |
        $cc "$@" -x c - -o "$tmp/probe" > /dev/null 2>&1
}

# check <row> <n>
#   builds, and for a run row runs, the configuration the row names, and
# reports it.
check() {
    local row="$1" n="$2"
    local label kind name flags expect cc target out="$tmp/row_$n"

    IFS='|' read -r label kind name flags expect <<< "$row"
    label="$kind, $name: $label"
    cc="$(compiler "$name")"
    # the flags that pick the target and machine, which the probe needs
    target="$(printf '%s\n' $flags |
              grep -E '^(-m32|--target=|-mmcu=|-ffreestanding)' | tr '\n' ' ')"
    if [[ "$name" == zig ]]; then
        target="-target $(printf '%s\n' $flags | grep -A1 '^-target$' |
                          tail -1) $target"
    fi

    case "$kind" in
        run)
            if ! can_link "$cc" $target; then
                skip "$label (no $name $target to link with)"
                return
            fi
            if ! $cc $flags $warn "$unit" "$harness" -o "$out" \
                     > "$out.build" 2>&1; then
                fail "$label: does not build" "$out.build"
                return
            fi
            "$out" > "$out.log" 2>&1
            local status=$?
            local last
            last="$(tail -1 "$out.log")"
            if [[ $status -ne 0 || "$last" != *", 0 failed"* ]]; then
                fail "$label: the harness failed ($last)" "$out.log"
            else
                pass "$label (${last#"${last%%[! ]*}"})"
            fi
            ;;
        unit|header|free|error)
            if ! can_build "$cc" $target; then
                skip "$label (no $name $target to compile with)"
                return
            fi
            local file="$unit" only="-fsyntax-only"
            [[ "$kind" == free ]] && file="$harness" &&
                flags="$flags -Wformat -DT_DSTDINT_FREESTANDING"
            [[ "$name" == zig ]] && only="-c -o $out.o"
            if [[ "$kind" == header ]]; then
                file="$out.h.c"
                printf '#include "%s/%s"\n' "$root" "$header" > "$file"
            fi
            $cc $flags $warn $only "$file" > "$out.build" 2>&1
            local status=$?
            # env's word on the pointer's width, for the same target
            if [[ "$kind" == unit && $status -eq 0 ]]; then
                $cc $flags $warn $only "$width" > "$out.build" 2>&1
                status=$?
            fi
            if [[ "$kind" == error ]]; then
                if [[ $status -ne 0 ]] && grep -qF "$expect" "$out.build"; then
                    pass "$label (refused: $expect)"
                else
                    fail "$label: not refused with \"$expect\"" "$out.build"
                fi
            elif [[ $status -ne 0 ]]; then
                fail "$label: does not compile" "$out.build"
            else
                pass "$label"
            fi
            ;;
        *)
            fail "$label: no such kind of row"
            ;;
    esac
}


for f in "$unit" "$width" "$harness" "$header"; do
    [[ -f "$f" ]] || { echo "check_dstdint: $f is missing" >&2; exit 2; }
done

# the matrix's number of configurations, one a row: 20 of the unit natively
# and as a lesser compiler or library builds it, 4 of the header, 16 runs, 7
# freestanding, 18 of the unit for other targets and 2 refusals. Change it
# with the matrix.
default_configs=67
expect_configs="${EXPECT_CONFIGS-$default_configs}"

n=0
for row in "${rows[@]}"; do
    n=$((n + 1))
    check "$row" "$n"
done

reported=$((passes + failures + skips))
echo "check_dstdint: $passes passed, $failures failed, $skips skipped"

if [[ -n "$expect_configs" && "$reported" -ne "$expect_configs" ]]; then
    echo "check_dstdint: $reported configurations reported," \
         "$expect_configs expected"
    exit 1
fi
if [[ $failures -ne 0 ]]; then
    exit 1
fi
if [[ $skips -ne 0 && "$allow_skip" != 1 ]]; then
    echo "check_dstdint: $skips configurations skipped; ALLOW_SKIP=1 to" \
         "allow it"
    exit 1
fi
exit 0
