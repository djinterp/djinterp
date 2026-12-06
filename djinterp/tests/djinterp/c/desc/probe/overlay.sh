#!/bin/sh
# overlay.sh DJINTERP DEST [LAYER]: a fresh copy of a djinterp checkout at
# DEST with desc's tree laid over it, the tree this script is in (or LAYER,
# another tree laid out as djinterp's: the prototype's baseline).
set -e
D=${1:?usage: overlay.sh DJINTERP DEST [LAYER]}
T=${2:?usage: overlay.sh DJINTERP DEST [LAYER]}
L=${3:-$(cd "$(dirname "$0")/../../../../.." && pwd)}
rm -rf "$T" && mkdir -p "$T"
cp -a "$D/." "$T/"
cp -a "$L/." "$T/"
