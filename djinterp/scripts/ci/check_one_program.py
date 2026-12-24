#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                              check_one_program.py
#
# Every public header in one program. The ladder compiles each header alone, so
# it never sees two of them give one name to different things: a program that
# includes both does not compile, and nobody learns of it before its author.
# This includes them all in one C++ unit, and the C headers in one C unit, at
# each level it is given, and lists what the compiler refuses, once for each
# place.
#   It leaves out what is not meant to be there with the rest: the programs' own
# headers (tools/), the configuration, which each header brings itself, DTest's
# doubles of the archive and compress facades, and the wasm module's C library,
# which stands in for the platform's.
#
#   usage:   python3 scripts/ci/check_one_program.py [options] [LEVEL...]
#   options: --cxx CXX    the compiler (default: clang++; g++ does as well),
#                         which takes the C unit too, by -x c
#            --tree DIR   the tree (default: the one this script is in)
#   LEVEL    a level, as -std= takes it (default: c99, c17, c++98, c++11, c++17
#            and c++20)
#   exit:    0 when one program can hold them all at every level; 1 when it
#            cannot at one; 2 when the compiler could not be run
#
#
# path:      /scripts/ci/check_one_program.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************
import argparse
import os
import re
import subprocess
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
LEVELS = ('c99', 'c17', 'c++98', 'c++11', 'c++17', 'c++20')
LEFT_OUT = ('/djinterp/tools/', '/djinterp/config/', '/pack_facade/',
            '/modules/wasm/c/libc/')
# what a POSIX unit defines before its first header, as the ladder does
MACROS = ('-D_XOPEN_SOURCE=700', '-D_DEFAULT_SOURCE')
REFUSED = re.compile(r'^(.+?):(\d+)(?::\d+)?: (?:fatal )?error: (.*)$', re.M)


def headers(root, endings):
    """Every header the program includes, by its path under inc/."""
    found = []
    for folder, folders, files in os.walk(os.path.join(root, 'djinterp')):
        folders.sort()
        for name in sorted(files):
            path = os.path.join(folder, name).replace(os.sep, '/')
            if (name.endswith(endings) and
                    not any(part in path for part in LEFT_OUT)):
                found.append(os.path.relpath(path, root).replace(os.sep, '/'))
    return found


def refusals(compiler, level, root, source):
    """What the compiler refuses at a level: (place, message), once each."""
    language = 'c++' if '++' in level else 'c'
    command = [compiler, '-std=' + level, '-w', '-fsyntax-only', '-I', root]
    command += list(MACROS) + ['-x', language, '-']
    if 'clang' in os.path.basename(compiler):
        command.append('-ferror-limit=0')
    result = subprocess.run(command, input=source, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, universal_newlines=True)
    seen = {}
    for path, line, message in REFUSED.findall(result.stderr):
        place = os.path.relpath(path, root).replace(os.sep, '/')
        seen.setdefault((place, message), line)
    if result.returncode and not seen:
        seen[('the compiler', result.stderr.strip()[-400:])] = '0'
    return [('%s:%s' % (place, line), message)
            for (place, message), line in seen.items()]


def main():
    """Compiles the program at each level and prints what is refused."""
    parser = argparse.ArgumentParser(description='all headers, one program')
    parser.add_argument('--cxx', default='clang++')
    parser.add_argument('--tree', default=TREE)
    parser.add_argument('levels', nargs='*')
    options = parser.parse_args()
    root = os.path.join(options.tree, 'inc')
    failed = 0
    for level in options.levels or LEVELS:
        names = headers(root, ('.h', '.hpp') if '++' in level else ('.h',))
        source = ''.join('#include "%s"\n' % name for name in names)
        try:
            found = refusals(options.cxx, level, root, source)
        except OSError as error:
            print('check_one_program: %s: %s' % (options.cxx, error))
            return 2
        for place, message in found:
            print('%s: %s: %s' % (level, place, message))
        print('check_one_program: %s: %d headers, %d refusals' %
              (level, len(names), len(found)))
        failed += bool(found)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
