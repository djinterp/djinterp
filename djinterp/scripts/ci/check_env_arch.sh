#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                check_env_arch.sh
#
# Compiles src/djinterp/env/env_arch.c, which holds env's word on a pointer's
# width (D_ENV_ARCH_POINTER_BITS) to the compiler's own, for each language
# level and each target it has to be right on: natively, in 32-bit processes,
# and for the machines a runner is not, bare ones with Clang and hosted ones
# with zig's C libraries. re_std states the same width for itself, and holds it
# to the compiler's for the same targets in its own repository, so that the two
# agree wherever both are.
#   Each row is one configuration, checked and not linked, every warning an
# error. One that cannot be built is a failure, not a pass: the 32-bit rows
# need the multilib packages and the zig rows zig, and a row whose compiler
# cannot build for its target fails the run unless ALLOW_SKIP=1 says the gap is
# known. The number of configurations that reported is compared with the
# matrix's, so that a row lost to an edit fails too. CI runs it on every push
# and pull request (the repository's .github/workflows/ci.yml, its filesys job,
# whose runner has both).
#
#   usage:   bash scripts/ci/check_env_arch.sh
#   env:     ZIG             the zig command (default: python3 -m ziglang,
#                            pip's ziglang, at the version
#                            scripts/ci/filesys_requirements.txt pins)
#            ALLOW_SKIP      1 lets a configuration whose compiler cannot
#                            build for its target be skipped
#   exit:    0 when every configuration passes, none was skipped without
#            leave and the count is right; 1 otherwise; 2 when the run
#            cannot be made
#
# path:      /scripts/ci/check_env_arch.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************
# the flag lists below are split into words on purpose, everywhere
# shellcheck disable=SC2086
set -u

root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root" || exit 2

# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
# shellcheck source=/dev/null
source "$root/scripts/ci/re_std_env.sh"

zig="${ZIG-python3 -m ziglang}"
allow_skip="${ALLOW_SKIP-0}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

unit="src/djinterp/env/env_arch.c"
warn="-pedantic-errors -Wall -Wextra -Werror"
strict="-DD_CFG_ENV_ISO_STRICT=1 -DRE_STD_CFG_ISO_STRICT=1"
cpp="-x c++"
free="-ffreestanding -nostdlibinc"
passes=0
failures=0
skips=0

# the rows:
#   label | compiler | the flags that pick the target | the other flags
# The compiler is gcc, g++, clang, clang++ or zig (zig cc). A C++ row says
# -x c++, since the file is a C source.
rows=(
    # natively
    "C99|gcc||-std=c99"
    "C11|gcc||-std=c11"
    "C17|gcc||-std=c17"
    "C2x|clang||-std=c2x"
    "ISO strict C++98|g++||$cpp -std=c++98 $strict"
    "ISO strict C++98|clang++||$cpp -std=c++98 $strict"
    "C++11|g++||$cpp -std=c++11"
    "C++17|clang++||$cpp -std=c++17"
    "C++20|g++||$cpp -std=c++20"
    # in a 32-bit process
    "C99, 32-bit|gcc|-m32|-std=c99"
    "ISO strict C++98, 32-bit|g++|-m32|$cpp -std=c++98 $strict"
    "C++11, 32-bit|clang++|-m32|$cpp -std=c++11"
    # bare machines
    "arm-none-eabi|clang|--target=arm-none-eabi|$free -std=c11"
    "arm-none-eabi|clang|--target=arm-none-eabi|$free $cpp -std=c++11"
    "riscv32-unknown-elf|clang|--target=riscv32-unknown-elf|$free $cpp -std=c++11"
    "msp430-none-elf|clang|--target=msp430-none-elf|$free -std=c11"
    "avr|clang|--target=avr -mmcu=atmega328p|$free -std=c11"
    "aarch64-none-elf|clang|--target=aarch64-none-elf|$free $cpp -std=c++11"
    # other systems, with zig's C libraries
    "x86_64-windows-gnu|zig|-target x86_64-windows-gnu|-std=c11"
    "x86-windows-gnu|zig|-target x86-windows-gnu|$cpp -std=c++11"
    "aarch64-macos|zig|-target aarch64-macos|-std=c11"
    "x86_64-freebsd|zig|-target x86_64-freebsd|$cpp -std=c++11"
    "x86_64-netbsd|zig|-target x86_64-netbsd|$cpp -std=c++11"
    "x86_64-linux-musl|zig|-target x86_64-linux-musl|-std=c11"
    "wasm32-wasi|zig|-target wasm32-wasi|$cpp -std=c++11"
)

# check <row> <n>
#   compiles the configuration the row names, and reports it.
check() {
    local label name target flags cc only="-fsyntax-only" out="$tmp/row_$2"

    IFS='|' read -r label name target flags <<< "$1"
    label="$name: $label"
    cc="$name"
    # zig cc must have -c where the others take -fsyntax-only, since it passes
    # -c itself
    [[ "$name" == zig ]] && cc="$zig cc" && only="-c -o $out.o"

    if ! printf 'int d_internal_probe;\n' |
         $cc $target -x c -c - -o "$tmp/probe.o" > /dev/null 2>&1; then
        echo "skip  $label (no $name $target to compile with)"
        skips=$((skips + 1))
        return
    fi
    if $cc $target $flags $warn -Iinc $only "$unit" > "$out.build" 2>&1; then
        echo "ok    $label"
        passes=$((passes + 1))
    else
        echo "FAIL  $label: does not compile"
        grep -E "error|warning" "$out.build" | head -8 | sed 's/^/        /'
        failures=$((failures + 1))
    fi
}

if [[ ! -f "$unit" ]]; then
    echo "check_env_arch: $unit is missing" >&2
    exit 2
fi

# the matrix's number of configurations: 9 natively, 3 in 32 bits, 6 bare and 7
# hosted. Change it with the matrix.
expect_configs=25

n=0
for row in "${rows[@]}"; do
    n=$((n + 1))
    check "$row" "$n"
done

reported=$((passes + failures + skips))
echo "check_env_arch: $passes passed, $failures failed, $skips skipped"

if [[ "$reported" -ne "$expect_configs" ]]; then
    echo "check_env_arch: $reported configurations reported," \
         "$expect_configs expected"
    exit 1
fi
if [[ $failures -ne 0 ]]; then
    exit 1
fi
if [[ $skips -ne 0 && "$allow_skip" != 1 ]]; then
    echo "check_env_arch: $skips configurations skipped; ALLOW_SKIP=1 to" \
         "allow it"
    exit 1
fi
exit 0
