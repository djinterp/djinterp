#!/bin/sh
# wide.sh ROOT DESC_GEN [WORK] [CXX]: the C++ layout's table of used codes
# where a code passes 7 (DS130 A). On copies of ROOT's res/desc and desc's
# made folders, case is given codes to 9, and to 40, and French uses the
# highest; desc_gen --update makes each copy's desc_layout.hpp, which a test
# built at c++98, c++11 and c++17 (CXX, g++ by default) asks of: a code of
# 9 in a uint16_t, of 40 in a uint64_t. A code of 64 is refused, said. Its
# last line says what it found; it exits 1 at the first that is not so.
R=${1:?usage: wide.sh ROOT DESC_GEN [WORK] [CXX]}
G=${2:?usage: wide.sh ROOT DESC_GEN [WORK] [CXX]}
W=${3:-/tmp/desc-gen-wide}
CXX=${4:-g++}
R=$(cd "$R" && pwd)
G=$(cd "$(dirname "$G")" && pwd)/$(basename "$G")
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
rm -rf "$W" && mkdir -p "$W" && cd "$W" || exit 1
CASE='dimension case     rank=7 : 1=nom 2=acc 3=gen 4=dat 5=abl 6=voc 7=loc'
grep -qx "$CASE" "$R/res/desc/features.dims" ||
    { echo "wide: features.dims's case is not '$CASE'"; exit 1; }
# a copy whose case runs to TOP, French using its highest: made, or refused
made() { rm -rf "t$1" && mkdir "t$1" || exit 1
         for d in res inc/djinterp/c/desc inc/djinterp/cpp/desc \
                  src/djinterp/c/desc; do
             mkdir -p "t$1/$(dirname $d)" && cp -a "$R/$d" "t$1/$d" || exit 1
         done
         more=$(seq 8 "$1" | sed 's/.*/&=k&/' | tr '\n' ' ')
         sed -i "s|^$CASE\$|$CASE $more|" "t$1/res/desc/features.dims"
         sed -i "s|case=nom,acc shape|case=nom,acc,k$1 shape|" \
             "t$1/res/desc/fr/language.def"
         "$G" --root "t$1" --update > "made$1.txt" 2>&1; }
# the test: French's answers for acc, the code below the top, and the top
ask() { cat > "ask$1.cpp" <<EOF
#include "desc_layout.hpp"
#include <cstdio>
int main()
{
    typedef djinterp::desc::language_traits<djinterp::desc::lang::french> fr;
    std::printf("%d %d %d\n", (int)fr::uses(D_DESC_DIMENSION_CASE, 2u),
                (int)fr::uses(D_DESC_DIMENSION_CASE, $1u - 1u),
                (int)fr::uses(D_DESC_DIMENSION_CASE, $1u));
    return 0;
}
EOF
        for std in c++98 c++11 c++17; do
            "$CXX" -std=$std -Wall -Wextra -pedantic \
                -I "t$1/inc/djinterp/cpp/desc" -I "$R/inc/djinterp/c/desc" \
                -I "$R/inc/djinterp/cpp/desc" "ask$1.cpp" -o "ask$1" \
                > "ask$1_$std.txt" 2>&1 ||
                { echo "wide: $1 did not build at $std"; exit 1; }
            [ ! -s "ask$1_$std.txt" ] ||
                { echo "wide: $1 warned at $std"; exit 1; }
            [ "$(./ask$1)" = "1 0 1" ] ||
                { echo "wide: $1 at $std answered $(./ask$1)"; exit 1; }
        done; }
# each table's type, as the made file says it
typed() { grep -c "static const $2 used\[" \
              "t$1/inc/djinterp/cpp/desc/desc_layout.hpp"; }
made 9 || { echo "wide: 9 was not made"; exit 1; }
[ "$(typed 9 uint16_t)" = 1 ] ||
    { echo "wide: 9 is not in a uint16_t"; exit 1; }
ask 9
made 40 || { echo "wide: 40 was not made"; exit 1; }
[ "$(typed 40 uint64_t)" = 1 ] ||
    { echo "wide: 40 is not in a uint64_t"; exit 1; }
ask 40
made 64 && { echo "wide: 64 was made, not refused"; exit 1; }
grep -q "a code of 64, past the 63" made64.txt ||
    { echo "wide: 64 refused otherwise: $(tail -1 made64.txt)"; exit 1; }
echo "wide: 9 in a uint16_t and 40 in a uint64_t, at c++98, c++11 and" \
     "c++17; 64 refused"
