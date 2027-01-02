#!/bin/sh
# build.sh DJINTERP_ROOT [CC] [STD]: builds tally, desc's minimum working
# example, into the current folder, from a djinterp tree with desc in it
# (../probe/overlay.sh lays it over a checkout). It needs desc's C units
# and the djinterp units they use, as ../probe/units.sh lists them, nothing
# else. gcc and c99 by default.
set -e
R=${1:?usage: build.sh DJINTERP_ROOT [CC] [STD]}
# re_std's headers, which djinterp's include: the checkout RE_STD_ROOT names,
# or the pinned copy
RE_STD_ROOT=$(python3 -I "$R/scripts/ci/re_std_root.py") || exit 2
export RE_STD_ROOT CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
CC=${2:-gcc}
STD=${3:-c99}
HERE=$(cd "$(dirname "$0")" && pwd)
$CC -std=$STD -pedantic -Wall -Wextra -O1 -I"$R/inc" "$HERE/tally.c" \
    $("$HERE/../probe/units.sh" "$R") -o tally
echo "built tally"
