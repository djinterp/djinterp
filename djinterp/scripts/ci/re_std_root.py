#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                   re_std_root.py
#
# Where re_std is, for the checks and scripts that compile without CMake. It is
# a package of its own, https://github.com/djinterp/re_std, and every compile of
# djinterp's needs its include folder:
#     a checkout, where RE_STD_ROOT names one in the environment;
#     or a copy of the tag or commit that build/cmake/djinterp/re_std.cmake
#       pins, fetched once with git and kept in the user's cache folder.
#   A shell script sources re_std_env.sh, beside this file, which puts that
# folder where every compiler looks, CPATH, so that no command has to name it.
#
#   usage:   python3 -I scripts/ci/re_std_root.py [options]
#   options: --include    print its include folder, and not its root
#            --ref        print the tag or commit that is pinned, and fetch
#                         nothing
#   env:     RE_STD_ROOT     a checkout to use as it is
#            XDG_CACHE_HOME  the cache folder (default: ~/.cache)
#   exit:    0 with one line printed; 1 when there is none to be had
#
#
# path:      /scripts/ci/re_std_root.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
PINNED = os.path.join('build', 'cmake', 'djinterp', 're_std.cmake')
URL = 'https://github.com/djinterp/re_std.git'
# what a checkout of re_std has, and nothing else does
MARK = os.path.join('include', 're_std', 'version.h')


def pinned(tree=TREE):
    """The tag or commit the tree is built with."""
    with open(os.path.join(tree, PINNED), encoding='utf-8') as handle:
        found = re.search(r'^set\(DJINTERP_RE_STD_REF "([^"]+)"\)$',
                          handle.read(), re.M)
    if not found:
        raise SystemExit('re_std_root: %s pins no re_std' % PINNED)
    return found.group(1)


def fetch(ref, where):
    """A copy of re_std at a tag or a commit, put at a place in one step, so
    that two runs at once can't leave half of one."""
    os.makedirs(os.path.dirname(where), exist_ok=True)
    fresh = tempfile.mkdtemp(prefix='.fetch_', dir=os.path.dirname(where))
    try:
        for command in (['init', '-q'],
                        ['fetch', '-q', '--depth', '1', URL, ref],
                        ['checkout', '-q', 'FETCH_HEAD']):
            done = subprocess.run(['git', '-C', fresh] + command,
                                  stdout=subprocess.DEVNULL,
                                  stderr=subprocess.PIPE,
                                  universal_newlines=True)
            if done.returncode:
                raise SystemExit('re_std_root: git %s: %s' % (
                    command[0], done.stderr.strip()))
        try:
            os.rename(fresh, where)
        except OSError:
            # another run was first, and its copy is the same
            if not os.path.isfile(os.path.join(where, MARK)):
                raise
    finally:
        shutil.rmtree(fresh, ignore_errors=True)


def root(tree=TREE):
    """re_std's root: the checkout named, or the copy that is kept."""
    named = os.environ.get('RE_STD_ROOT', '')
    if named:
        if not os.path.isfile(os.path.join(named, MARK)):
            raise SystemExit('re_std_root: RE_STD_ROOT is %s, and that is no '
                             'checkout of re_std' % named)
        return os.path.abspath(named)
    ref = pinned(tree)
    cache = os.environ.get('XDG_CACHE_HOME') or os.path.join(
        os.path.expanduser('~'), '.cache')
    where = os.path.join(cache, 'djinterp', 're_std',
                         re.sub(r'[^\w.-]', '_', ref))
    if not os.path.isfile(os.path.join(where, MARK)):
        fetch(ref, where)
    return where


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--include', action='store_true')
    parser.add_argument('--ref', action='store_true')
    options = parser.parse_args()
    if options.ref:
        print(pinned())
    else:
        where = root()
        print(os.path.join(where, 'include') if options.include else where)
    return 0


if __name__ == '__main__':
    sys.exit(main())
