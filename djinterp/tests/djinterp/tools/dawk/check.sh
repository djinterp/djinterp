#!/bin/sh
# check.sh - build dawk with its extensions from the tree, and run every
# suite that needs nothing outside it: the unit tests - the explainer's,
# test_dexplain, among them - regress.sh, story.sh, cmake.sh, which also
# reads every CMake file under build/cmake and, where cmake is installed,
# compares the CMake reader with CMake itself,
# ninja.sh, which, where ninja is installed, has ninja answer as dninja does,
# msvs.sh, which reads every Visual Studio file there and, where python3 is
# installed, has Python read what it generates, wiki.sh, which proves
# every page it makes sound and, where markdown-it-py or pandoc is
# installed, has them read the pages too, and git.sh, which, where git is
# installed, has git answer as dgit does over repositories it makes.
#
# The differential and T.* suites need another awk and one-true-awk's testdir,
# so they run apart; see diff_awk.sh and conformance.sh. dcheck builds through
# CMake, and its suites are ctest's.
#
#   sh tests/djinterp/tools/dawk/check.sh [build directory]
#
# Run it from the repository root. CC names the compiler, cc by default, and
# CFLAGS adds to the flags; SAN=1 builds everything under AddressSanitizer and
# UBSan. It stops at the first build that fails, and exits 1 when any suite
# does.
set -e
OUT=${1:-build/dawk}
CC=${CC:-cc}
S=src/djinterp/tools/dawk
T=tests/djinterp/tools/dawk
W="-std=c11 -D_XOPEN_SOURCE=700 -Wall -Wextra -Wshadow -pedantic"
if [ "${SAN:-0}" = 1 ]; then
    W="$W -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer"
else
    W="$W -O2"
fi
W="$W ${CFLAGS:-}"

# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I scripts/ci/re_std_root.py) || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"

# the interpreter; then each extension's units, in ext/<name>/, which use
# only the interpreter's and the shared dxml, dzip and dfs, and the library's
# text edit and text source, c/text's, and the wiki c/text's regions too;
# the source opens its files through c/filesys's portable streams, whose two
# units go with it, as in dawk's CMake libraries
E=$S/ext
# text's codec and the sinks it writes through, which filesys, dxml and the
# wiki call; a program takes them once, through TX or by name
CODEC="src/djinterp/c/text/unicode/utf.c src/djinterp/c/util/sink_common.c"
TX="src/djinterp/c/text/text_edit.c src/djinterp/c/text/text_source.c
    src/djinterp/c/filesys/file_common.c src/djinterp/c/filesys/file_open.c
    $CODEC"
# the regular expressions are the library's, c/util/dregex, which dawk uses
RX=src/djinterp/c/util/dregex.c
CORE="$S/dinterp.c $S/dparse.c $S/dlex.c $RX $S/dvalue.c $S/dtree.c
      $S/dexplain.c $S/dfs.c $S/dsettings.c"
STORY="$S/dzip.c $S/dxml.c $E/story/dhost_story.c $E/story/dhost_articulate.c
       $E/story/daudio.c"
DCMAKE="$E/cmake/dcmake.c $E/cmake/dcmake_doc.c $TX"
CMAKE="$DCMAKE $E/cmake/dhost_cmake.c"
DNINJA="$E/ninja/dninja.c $E/ninja/dninja_eval.c $E/ninja/dninja_doc.c
        $TX"
NINJA="$E/ninja/dninja.c $E/ninja/dninja_eval.c $E/ninja/dninja_doc.c
       $E/ninja/dhost_ninja.c"
DMSVS="$E/msvs/dmsvs.c $E/msvs/dmsvs_doc.c $S/dxml.c $TX"
MSVS="$E/msvs/dmsvs.c $E/msvs/dmsvs_doc.c $E/msvs/dhost_sln.c
      $E/msvs/dhost_vcxproj.c $E/msvs/dhost_msvs.c"
DWIKI="$E/wiki/dwiki.c $E/wiki/dwiki_markdown.c $E/wiki/dwiki_mediawiki.c
       $E/wiki/dwiki_doc.c src/djinterp/c/text/text_region.c"
WIKI="$DWIKI $E/wiki/dhost_wiki.c"
DGIT="$E/git/dgit_text.c $E/git/dgit_doc.c $E/git/dgit_file.c
      $E/git/dgit_hash.c $E/git/dgit_inflate.c $E/git/dgit_object.c
      $E/git/dgit_repo.c $E/git/dgit_index.c"
GIT="$DGIT $E/git/dhost_git.c"

mkdir -p "$OUT"
# made absolute, since story.sh runs dawk from a directory of its own
OUT=$(cd "$OUT" && pwd)
$CC $W -o "$OUT/dawk" $S/main.c $CORE $STORY $CMAKE $NINJA $MSVS $WIKI \
    $GIT -lm
# dregex's suite is DTest's, its runner in its CMake leaf; DTest reports
# through a dj_ostream, whose units, and the memory source theirs stand on,
# it takes with it; it times its tests and reads its settings from the
# environment through the core's timer and dstdlib, whose units it takes too;
# and c/filesys whole, through which it makes and clears its tests' folders,
# keeps its state and asks whether its stream is a terminal
RXT=build/cmake/config/testing/djinterp/c/util/dregex
DTEST="src/djinterp/modules/test/c/test_suite.c
       src/djinterp/c/util/ostream/ostream.c
       src/djinterp/c/text/ostream_format.c
       src/djinterp/c/memory/mem_source.c src/djinterp/c/memory/mem_common.c
       src/djinterp/c/util/timer/timer.c src/djinterp/c/dtime.c
       src/djinterp/c/string_fn.c src/djinterp/c/memory/dmemory.c
       src/djinterp/c/dstdlib.c src/djinterp/c/dio.c
       src/djinterp/c/text/float_text.c src/djinterp/c/filesys/file_*.c
       $CODEC"
$CC $W -Itests/djinterp/c/util/dregex -o "$OUT/dregex_tests" \
    $RXT/dregex_tests_runner.c tests/djinterp/c/util/dregex/dregex_tests.c \
    $RX $DTEST
$CC $W -o "$OUT/test_dvalue" $T/test_dvalue.c $S/dvalue.c -lm
$CC $W -o "$OUT/test_dparse" $T/test_dparse.c $S/dparse.c $S/dlex.c $RX
$CC $W -o "$OUT/test_dexplain" $T/test_dexplain.c $S/dexplain.c $S/dparse.c \
    $S/dlex.c $RX -lm
$CC $W -o "$OUT/test_dzip" $T/test_dzip.c $S/dzip.c
$CC $W -o "$OUT/test_dedit" $T/test_dedit.c $S/dedit.c
$CC $W -o "$OUT/test_dxml" $T/test_dxml.c $S/dxml.c $CODEC
$CC $W -o "$OUT/test_dhost_story" $T/ext/story/test_dhost_story.c $CORE \
    $STORY $CMAKE -lm
$CC $W -o "$OUT/test_dcmake" $T/ext/cmake/test_dcmake.c $DCMAKE $S/dfs.c
$CC $W -o "$OUT/test_dcmake_doc" $T/ext/cmake/test_dcmake_doc.c $DCMAKE \
    $S/dfs.c
$CC $W -o "$OUT/test_dninja" $T/ext/ninja/test_dninja.c $DNINJA $S/dfs.c
DMAKE="$E/make/dmake.c $E/make/dmake_gnu.c $E/make/dmake_posix.c
    $E/make/dmake_bsd.c $E/make/dmake_nmake.c $E/make/dmake_doc.c"
$CC $W -o "$OUT/test_dmake" $T/ext/make/test_dmake.c $DMAKE $TX \
    $S/dfs.c
$CC $W -o "$OUT/test_dmsvs" $T/ext/msvs/test_dmsvs.c $E/msvs/dmsvs.c \
    $S/dxml.c $S/dfs.c $TX
$CC $W -o "$OUT/test_dmsvs_doc" $T/ext/msvs/test_dmsvs_doc.c $DMSVS $S/dfs.c
$CC $W -o "$OUT/test_dwiki" $T/ext/wiki/test_dwiki.c $DWIKI $S/dfs.c \
    $CODEC
$CC $W -o "$OUT/test_dgit" $T/ext/git/test_dgit.c $DGIT $S/dfs.c
set +e

# the unit tests write what they need into a directory of their own
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
failed=0
printf '%-18s ' dregex_tests
if out=$("$OUT/dregex_tests" --no-table 2>&1); then
    printf '%s\n' "$out" | grep 'checks:' | sed 's/^ *//'
else
    failed=1
    echo "FAILED"
    printf '%s\n' "$out" | grep -E 'FAIL|note' | sed 's/^/    /'
fi
for unit in test_dvalue test_dparse test_dexplain test_dzip test_dedit \
            test_dxml test_dhost_story test_dcmake test_dcmake_doc test_dninja \
            test_dmake test_dmsvs test_dmsvs_doc test_dwiki test_dgit; do
    printf '%-18s ' "$unit"
    if out=$("$OUT/$unit" "$work" 2>&1); then
        printf '%s\n' "$out" | tail -n 1
    else
        failed=1
        echo "FAILED"
        printf '%s\n' "$out" | grep -v '^  ok' | sed 's/^/    /'
    fi
done

# the scripts print their failures in full, and their count last; each
# takes dawk and the helper it builds its cases with
for suite in regress.sh:test_dhost_story ext/story/story.sh:test_dhost_story \
             ext/cmake/cmake.sh:test_dcmake ext/ninja/ninja.sh:test_dninja \
             ext/msvs/msvs.sh:test_dmsvs ext/wiki/wiki.sh:test_dwiki \
             ext/git/git.sh:test_dgit; do
    helper=${suite#*:}
    suite=${suite%%:*}
    printf '%-18s ' "${suite##*/}"
    if out=$(sh "$T/$suite" "$OUT/dawk" "$OUT/$helper" 2>&1); then
        printf '%s\n' "$out" | tail -n 1
    else
        failed=1
        echo "FAILED"
        printf '%s\n' "$out" | sed 's/^/    /'
    fi
done

[ "$failed" -eq 0 ] && echo "all passed" || echo "something failed"
exit "$failed"
