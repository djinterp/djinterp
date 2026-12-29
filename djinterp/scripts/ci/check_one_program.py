#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                             check_one_program.py
#
# Every public header in one program. The ladder compiles each header alone, so
# it never sees two of them give one name to different things: a program that
# includes both does not compile, and nobody learns of it before its author.
# This includes them all in one C++ unit, and the C headers in one C unit, at
# each level it is given, and lists what the compiler refuses, once for each
# place.
#   It leaves out what is not meant to be there with the rest, as tree_rules.py
# lists it: in djinterp's tree the programs' own headers (tools/), the
# configuration, which each header brings itself, DTest's doubles of the
# archive and compress facades, and the wasm module's C library, which stands
# in for the platform's.
#
#   With --names it asks for more: that each header stands where another
# system's headers were included first. Windows' define near, far, small, min
# and max as macros, the BSDs' minor and roundup, <complex.h> complex and I, and
# a local or a function of such a name does not compile there. The names are
# defined after the system headers this program takes, and ahead of the tree's.
#
#   usage:   python3 scripts/ci/check_one_program.py [options] [LEVEL...]
#   options: --cxx CXX    the compiler (default: clang++; g++ does as well),
#                         which takes the C unit too, by -x c
#            --first H    a system header to include ahead of them all; may be
#                         given again
#            --names      define what other systems' headers define, first
#            --flag F     hand the compiler F too, as --flag=-fno-exceptions
#                         does; may be given again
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
#                                                            revised: 2026.12.28
#*******************************************************************************
import argparse
import os
import re
import subprocess
import sys

# the scripts beside this one, whose folder python -I leaves out
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tree_rules

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
LEVELS = ('c99', 'c17', 'c++98', 'c++11', 'c++17', 'c++20')
# what a POSIX unit defines before its first header, as the ladder does
MACROS = ('-D_XOPEN_SOURCE=700', '-D_DEFAULT_SOURCE')
# what other systems' headers define, as they define it: windows.h's, those of
# the BSDs' and macOS's <sys/types.h> and <sys/param.h>, <termios.h>'s and the
# C <complex.h>'s, which a C++ compiler does not take from it
NAMES = """
#define near
#define far
#define NEAR
#define FAR
#define small char
#define hyper __int64
#define interface struct
#define cdecl
#define pascal
#define IN
#define OUT
#define OPTIONAL
#define ERROR 0
#define NO_ERROR 0L
#define DELETE (0x00010000L)
#define STRICT 1
#define ABSOLUTE 1
#define RELATIVE 2
#define TRANSPARENT 1
#define OPAQUE 2
#define ALTERNATE 1
#define WINDING 2
#define DIFFERENCE 11
#define IGNORE 0
#define INFINITE 0xFFFFFFFF
#define VOID void
#define CONST const
#define TRUE 1
#define FALSE 0
#define DOMAIN 1
#define SING 2
#define OVERFLOW 3
#define UNDERFLOW 4
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define major(x) ((int)(((unsigned)(x) >> 8) & 0xff))
#define minor(x) ((int)((x) & 0xffff00ff))
#define makedev(x, y) (((x) << 8) | (y))
#define howmany(x, y) (((x) + ((y) - 1)) / (y))
#define roundup(x, y) ((((x) + ((y) - 1)) / (y)) * (y))
#define rounddown(x, y) (((x) / (y)) * (y))
#define powerof2(x) ((((x) - 1) & (x)) == 0)
#define setbit(a, i) ((a)[(i) / 8] |= 1 << ((i) % 8))
#define clrbit(a, i) ((a)[(i) / 8] &= ~(1 << ((i) % 8)))
#define isset(a, i) ((a)[(i) / 8] & (1 << ((i) % 8)))
#define isclr(a, i) (((a)[(i) / 8] & (1 << ((i) % 8))) == 0)
#define NBBY 8
#define ECHO 0x00000008
#define CTRL(x) ((x) & 037)
#define B0 0
#define NL0 0
#define CR0 0
#define TAB0 0
#define BS0 0
#define VT0 0
#define FF0 0
#define unix 1
#define linux 1
#ifndef __cplusplus
    #define complex _Complex
    #define I 1.0fi
#endif
"""
REFUSED = re.compile(r'^(.+?):(\d+)(?::\d+)?: (?:fatal )?error: (.*)$', re.M)


def headers(root, cpp):
    """Every header the program includes, by its path under the headers'
    folder: every one in C++, and in C those it takes."""
    found = []
    for library in tree_rules.LIBRARIES:
        for folder, folders, files in os.walk(os.path.join(root, library)):
            folders.sort()
            for name in sorted(files):
                path = os.path.relpath(os.path.join(folder, name),
                                       root).replace(os.sep, '/')
                wanted = (tree_rules.is_header(tree_rules.HEADERS + '/' + path)
                          if cpp else name.endswith('.h'))
                if wanted and not any(part in '/' + path
                                      for part in tree_rules.NOT_TOGETHER):
                    found.append(path)
    return found


def looks_in(folders):
    """The flags that have a compiler look in some folders."""
    return [word for folder in folders for word in ('-I', folder)]


def system_headers(compiler, level, folders, source):
    """The headers of the system that a header in one of the folders, the
    tree's and what it is built with, includes, as it spells them."""
    language = 'c++' if '++' in level else 'c'
    result = subprocess.run([compiler, '-std=' + level, '-w', '-E', '-dI'] +
                            looks_in(folders) + list(MACROS) +
                            ['-x', language, '-'], input=source,
                            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                            universal_newlines=True)
    ours = tuple(os.path.abspath(folder) for folder in folders)
    found = []
    inside = False  # whether the line is one of the folders'
    for path, name in re.findall(r'(?m)^# \d+ "([^"]*)"|^#include (<[^>]+>)',
                                 result.stdout):
        if path:
            inside = os.path.abspath(path).startswith(ours)
        elif ( inside and
               (name not in found) and
               (not any(os.path.isfile(os.path.join(folder, name[1:-1]))
                        for folder in ours)) ):
            found.append(name)
    return found


def refusals(compiler, level, folders, source, flags=()):
    """What the compiler refuses at a level: (place, message), once each."""
    language = 'c++' if '++' in level else 'c'
    command = ([compiler, '-std=' + level, '-w', '-fsyntax-only'] +
               looks_in(folders))
    command += list(MACROS) + list(flags) + ['-x', language, '-']
    if 'clang' in os.path.basename(compiler):
        command.append('-ferror-limit=0')
    result = subprocess.run(command, input=source, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, universal_newlines=True)
    seen = {}
    for path, line, message in REFUSED.findall(result.stderr):
        place = os.path.relpath(path, folders[0]).replace(os.sep, '/')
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
    parser.add_argument('--first', action='append', default=[],
                        metavar='HEADER',
                        help='a header to include ahead of them all; may be '
                             'given again')
    parser.add_argument('--flag', action='append', default=[],
                        help='a flag for the compiler; may be given again')
    parser.add_argument('--names', action='store_true',
                        help="define what other systems' headers define")
    parser.add_argument('levels', nargs='*')
    options = parser.parse_args()
    root = os.path.join(options.tree, tree_rules.HEADERS)
    # the tree's own headers first
    folders = tree_rules.include_folders(options.tree)
    failed = 0
    for level in options.levels or LEVELS:
        names = headers(root, '++' in level)
        source = ''.join('#include "%s"\n' % name for name in names)
        first = ''.join('#include <%s>\n' % name for name in options.first)
        try:
            if options.names:
                outside = system_headers(options.cxx, level, folders, source)
                first += ''.join('#include %s\n' % name for name in outside)
                first += re.sub(r'(?m)^#define (\w+)', r'#undef \1\n#define \1',
                                NAMES)
            source = first + source
            found = refusals(options.cxx, level, folders, source,
                             options.flag)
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
