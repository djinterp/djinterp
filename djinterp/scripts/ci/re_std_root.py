#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                   re_std_root.py
#
# Where re_std is, for the checks and scripts that compile without CMake. It is
# a library of its own, https://github.com/snealbli/re_std, and every compile
# of djinterp's needs its include folder:
#     a checkout, where RE_STD_ROOT names one in the environment;
#     or the copy that djinterp carries, deps/re_std.
#   A shell script sources re_std_env.sh, beside this file, which puts that
# folder where every compiler looks, CPATH, so that no command has to name it.
#
#   usage:   python3 -I scripts/ci/re_std_root.py [options]
#   options: --include    print its include folder, and not its root
#   env:     RE_STD_ROOT  a checkout to use as it is
#   exit:    0 with one line printed; 1 when there is none to be had
#
#
# path:      /scripts/ci/re_std_root.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.31
#*******************************************************************************
import argparse
import os
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
COPY = os.path.join('deps', 're_std')
# what a checkout of re_std has, and nothing else does
MARK = os.path.join('include', 're_std', 'version.h')


def root(tree=TREE):
    """re_std's root: the checkout named, or the tree's copy."""
    named = os.environ.get('RE_STD_ROOT', '')
    where = os.path.abspath(named) if named else os.path.join(tree, COPY)
    if not os.path.isfile(os.path.join(where, MARK)):
        raise SystemExit('re_std_root: %s is %s, and that is no re_std' % (
            'RE_STD_ROOT' if named else 'the copy', where))
    return where


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--include', action='store_true')
    options = parser.parse_args()
    where = root()
    print(os.path.join(where, 'include') if options.include else where)
    return 0


if __name__ == '__main__':
    sys.exit(main())
