#!/bin/sh
# dtest_units.sh ROOT: the C units DTest's C face is, and the units it calls,
# one a line, from the lists djinterp keeps beside DTest's, filesys's and the
# runtime forms' libraries (build/cmake/djinterp/*_sources.cmake), read as
# djinterp's own scripts read them. build.sh and cxx_ladder.sh link them with
# desc's units, each unit once.
R=${1:?usage: dtest_units.sh ROOT}
L="$R/build/cmake/djinterp"
for f in test_sources.cmake runtime_forms_sources.cmake filesys_sources.cmake
do
    sed -n 's#^ *"\${[A-Za-z_]*}/\(djinterp/[^"]*\.c\)".*#\1#p' "$L/$f"
done | while IFS= read -r u; do echo "$R/src/$u"; done
