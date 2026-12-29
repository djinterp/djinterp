#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                    re_std_env.sh
#
# Sourced, not run: puts re_std's include folder where every compiler looks,
# so that a script's own commands need not name it. RE_STD_ROOT is re_std, the
# checkout it named already or the copy that re_std_root.py keeps; and CPATH,
# which GCC, Clang and zig cc search after every -I, begins with its include
# folder.
#
#   usage:   source "<tree>/scripts/ci/re_std_env.sh"
#   env:     RE_STD_ROOT  a checkout to use (default: the pinned one, fetched)
#   exit:    ends the script that sources it, with 2, where there is no re_std
#
#
# path:      /scripts/ci/re_std_env.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************
RE_STD_ROOT="$(python3 -I "$(dirname "${BASH_SOURCE[0]}")/re_std_root.py")" ||
    exit 2
export RE_STD_ROOT
export CPATH="$RE_STD_ROOT/include${CPATH:+:$CPATH}"
