#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                            measure_re_std.py
#
# Measures re_std as it is built, so that its documents can say what is true
# rather than what was meant. It answers four questions:
#   headers     does every header compile alone, at every level? Every file
#               counts, the extensionless umbrellas too, which a search for
#               *.hpp does not see.
#   umbrellas   which of its module's headers does each umbrella bring in, at
#               each level, and which does it never bring in?
#   probes      do the facilities work once something uses them? Each line of
#               measure_probes.txt is compiled and run at every level, which
#               gives the first level it works at, and whether it still works
#               at the ones above.
#   includes    does anything under inc/re_std include a file outside it?
#   A header that compiles can still hold a template that no use of it can
# instantiate, so the probes are the part that finds most of what is wrong.
# --against-std runs the same probes on the compiler's own standard library,
# which is how a wrong probe is told from a wrong facility.
#
#   usage:   python3 -I scripts/re_std/measure_re_std.py [options]
#   options: --only LIST          headers,umbrellas,probes,includes (default
#                                 all four)
#            --cxx LIST           compilers (default g++,clang++)
#            --levels LIST        levels (default c++98s to c++23; c++98s is
#                                 C++98 with RE_STD_CFG_ISO_STRICT)
#            --against-std        run the probes on std, at the last level
#            --json FILE          write every result
#            --jobs N             parallel compiles (default: processors)
#            --tree DIR           the tree to measure (default: the one this
#                                 script is in)
#   exit:    0 when every header compiles and no include leaves re_std;
#            1 otherwise; 2 when the run could not start. A probe that fails
#            is reported and does not change the exit code: some are for
#            facilities re_std does not have yet.
#
#
# path:      /scripts/re_std/measure_re_std.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
#                                                            revised: 2026.12.27
#*******************************************************************************
import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
LEVELS = ['c++98s', 'c++98', 'c++11', 'c++14', 'c++17', 'c++20', 'c++23']
PARTS = ['headers', 'umbrellas', 'probes', 'includes']
FLAGS = ['-Wall', '-Wextra', '-pedantic-errors', '-Werror=undef']
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
MARKER = re.compile(r'^# \d+ "([^"]+)"', re.M)

# the umbrellas that are not named for their module, and the modules whose
# file of the module's name is one facility's header, not an umbrella
UMBRELLAS = {'array': 'array_umbrella', 'expected': 'expected_umbrella',
             'new': 'new_umbrella', 'variant': 'variant_umbrella',
             'functional': 'functional.hpp', 'memory': 'memory.hpp',
             'numeric': 'numeric.hpp', 'stdexception': 'stdexcept',
             'type_traits': 'type_traits.hpp',
             'utility': 'utility.hpp'}

# what every probe may use: a check, and a few types and function objects
PRELUDE = r'''
#include <cstdio>
#include <cstdlib>
#include <list>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>
#if __cplusplus >= 202002L
#include <algorithm>
#include <ranges>
#endif
#define OK(...) do { if (!(__VA_ARGS__)) { std::printf("%s\n", #__VA_ARGS__); \
    std::exit(3); } } while (0)
struct pos { bool operator()(int i) const { return i > 0; } };
struct ord { typedef void is_transparent; template<class T, class U>
             bool operator()(const T& t, const U& u) const { return t < u; } };
struct inc { void operator()(int& i) const { ++i; } };
struct dbl { typedef int result_type;
             int operator()(int i) const { return 2 * i; } };
struct tolong { template<class T> long operator()(T t) const
                { return (long)t; } };
struct two { template<class T, class U> int operator()(T, U) const
             { return 4; } };
struct big { int v[40]; explicit big(int i) { v[0] = i; } };
struct pt { int x;
#if __cplusplus >= 201103L
    constexpr pt(int i) : x(i) {} pt() = default;
#endif
};
struct po { virtual ~po() {} };
struct po2 : po {};
enum gen_e { gen_v };
inline int gen() { return 5; }
inline int twice(int i) { return 2 * i; }
struct urbg { typedef unsigned result_type; unsigned s; urbg() : s(7) {}
    unsigned operator()() { return s = s * 1664525u + 1013904223u; }
#if __cplusplus >= 201103L
    static constexpr unsigned min() { return 0; }
    static constexpr unsigned max() { return 0xffffffffu; }
#else
    static unsigned min() { return 0; }
    static unsigned max() { return 0xffffffffu; }
#endif
};
'''


def level_flags(level):
    """A level's flags: c++98s is C++98 in re_std's ISO strict mode."""
    if level == 'c++98s':
        return ['-std=c++98', '-DRE_STD_CFG_ISO_STRICT=1']

    return ['-std=' + level]


def all_files(root):
    """Every file under inc/re_std's C++ tree, and its two config headers."""
    found = [os.path.join(root, 'config.h'), os.path.join(root, 'config.hpp')]
    for folder, _, names in os.walk(os.path.join(root, 'cpp')):
        found.extend(os.path.join(folder, name) for name in names)

    return sorted(found)


def run(command, text=None, seconds=120):
    """Runs a command; gives its exit code, its output and its errors."""
    try:
        done = subprocess.run(command, input=text, capture_output=True,
                              text=True, timeout=seconds, check=False)
    except subprocess.TimeoutExpired:
        return 124, '', 'timed out'

    return done.returncode, done.stdout, done.stderr


def first_error(errors):
    """The first line of a compiler's output that is an error."""
    lines = [line for line in errors.splitlines() if 'error' in line]

    return lines[0].strip() if lines else ''


def measure_headers(root, options, pool):
    """Compiles each file alone at each level with each compiler."""
    def one(job):
        compiler, level, path = job
        code, _, errors = run([compiler] + level_flags(level) + FLAGS +
                              ['-fsyntax-only', '-x', 'c++', '-'],
                              '#include "%s"\n' % path)

        return {'compiler': compiler, 'level': level,
                'file': os.path.relpath(path, root).replace(os.sep, '/'),
                'ok': code == 0, 'warnings': errors.count('warning:'),
                'error': first_error(errors) if code else ''}

    files = all_files(root)
    jobs = [(compiler, level, path) for compiler in options.cxx
            for level in options.levels for path in files]
    results = list(pool.map(one, jobs))
    failed = {}
    for result in results:
        if not result['ok']:
            failed.setdefault(result['file'], result['error'])
    print('headers: %d files, %d compiles, %d files fail, %d warnings'
          % (len(files), len(jobs), len(failed),
             sum(result['warnings'] for result in results)))
    for name in sorted(failed):
        print('  FAIL %s: %s' % (name, failed[name]))

    return results, len(failed)


def measure_umbrellas(root, options, pool):
    """Reads which of a module's headers its umbrella brings in."""
    tree = os.path.join(root, 'cpp')

    def one(job):
        module, umbrella, level = job
        code, output, _ = run([options.cxx[0]] + level_flags(level) +
                              ['-E', '-x', 'c++', '-'],
                              '#include "%s"\n' % umbrella)
        folder = os.path.join(tree, module)
        seen = set(os.path.normpath(name) for name in MARKER.findall(output))

        return (module, level, code == 0,
                set(os.path.basename(name) for name in seen
                    if os.path.dirname(name) == folder))

    modules = sorted(os.listdir(tree))
    jobs, bare = [], []
    for module in modules:
        name = UMBRELLAS.get(module, module)
        umbrella = os.path.join(tree, module, name)
        if os.path.isfile(umbrella):
            jobs.extend((module, umbrella, level) for level in options.levels)
        else:
            bare.append(module)

    reached = {}
    for module, level, works, names in pool.map(one, jobs):
        reached.setdefault(module, {})[level] = names if works else None

    results = {}
    for module in sorted(reached):
        own = set(os.listdir(os.path.join(tree, module)))
        own.discard(UMBRELLAS.get(module, module))
        ever = set().union(*[names or set()
                             for names in reached[module].values()])
        broken = not any(names is not None
                         for names in reached[module].values())
        results[module] = {
            'umbrella': UMBRELLAS.get(module, module),
            'headers': len(own), 'compiles': not broken,
            'never': [] if broken else sorted(own - ever),
            'reached': {level: None if names is None else len(names & own)
                        for level, names in reached[module].items()}}
    print('umbrellas: %d modules have one, %d have none (%s)'
          % (len(results), len(bare), ', '.join(bare)))
    for module, result in results.items():
        if not result['compiles']:
            print('  %-16s does not compile' % module)
        elif result['never'] or 0 in result['reached'].values():
            print('  %-16s %s of %d; never: %s'
                  % (module, '/'.join('-' if count is None else str(count)
                                      for count in
                                      result['reached'].values()),
                     result['headers'], ' '.join(result['never']) or 'none'))

    return {'modules': results, 'none': bare}


def read_probes():
    """The probe table: a list of (module, title, statements)."""
    with open(os.path.join(HERE, 'measure_probes.txt'),
              encoding='utf-8') as handle:
        lines = [line.rstrip('\n') for line in handle]

    return [tuple(line.split('|', 2)) for line in lines
            if line and not line.startswith('#')]


def measure_probes(root, options, pool):
    """Compiles and runs each probe at each level over one precompiled
    header, which holds every re_std header at once."""
    probes = read_probes()
    levels = [level for level in options.levels if level != 'c++98s']
    if options.against_std:
        levels = levels[-1:]
        body = '#include <bits/stdc++.h>\nnamespace S = std;\n'
    else:
        body = ''.join('#include "%s"\n' % path for path in all_files(root)
                       if path.endswith('.hpp')) + 'namespace S = re_std;\n'

    def one(job):
        compiler, level, folder, number = job
        module, title, statements = probes[number]
        end = '' if statements.rstrip().endswith('}') else ';'
        source = os.path.join(folder, 'p%d.cpp' % number)
        program = source[:-4]
        gnu = 'clang' not in os.path.basename(compiler)
        with open(source, 'w', encoding='utf-8') as handle:
            handle.write('%sint main()\n{\n%s%s\nreturn 0;\n}\n'
                         % ('#include "all.h"\n' if gnu else '',
                            statements, end))
        header = ['-I', folder] if gnu else \
            ['-include-pch', os.path.join(folder, 'all.pch')]
        code, _, errors = run([compiler, '-std=' + level, '-w'] + header +
                              [source, '-o', program])
        state, detail = 'refused', first_error(errors)
        if code == 0:
            code, output, _ = run([program], seconds=20)
            state = 'works' if code == 0 else 'wrong'
            detail = output.strip()
            os.remove(program)

        return {'compiler': compiler, 'level': level, 'module': module,
                'probe': title, 'state': state, 'detail': detail}

    results = []
    with tempfile.TemporaryDirectory() as scratch:
        for compiler in options.cxx:
            for level in levels:
                folder = os.path.join(scratch, os.path.basename(compiler) +
                                      level.replace('+', 'x'))
                os.mkdir(folder)
                header = os.path.join(folder, 'all.h')
                with open(header, 'w', encoding='utf-8') as handle:
                    handle.write(PRELUDE + body)
                target = header + '.gch' if 'clang' not in compiler else \
                    os.path.join(folder, 'all.pch')
                code, _, errors = run([compiler, '-std=' + level, '-w', '-x',
                                       'c++-header', header, '-o', target])
                if code:
                    sys.exit('measure_re_std: the headers do not compile '
                             'together with %s at %s: %s'
                             % (compiler, level, first_error(errors)))
                results.extend(pool.map(one, [
                    (compiler, level, folder, number)
                    for number in range(len(probes))]))

    marks = {'works': '+', 'wrong': 'X', 'refused': '.'}
    for compiler in options.cxx:
        rows = {}
        for result in results:
            if result['compiler'] == compiler:
                rows.setdefault((result['module'], result['probe']),
                                []).append(result)
        bad = {key: row for key, row in rows.items()
               if row[-1]['state'] != 'works'}
        print('probes: %s, %d probes, %d work at %s; levels %s'
              % (compiler, len(rows), len(rows) - len(bad), levels[-1],
                 ' '.join(levels)))
        for (module, title), row in sorted(rows.items()):
            shape = ''.join(marks[result['state']] for result in row)
            print('  %s %s: %s%s'
                  % (shape, module, title,
                     '  | ' + row[-1]['detail'][-150:]
                     if (module, title) in bad else ''))

    return results


def measure_includes(root):
    """Finds every quoted include that leaves re_std or names no file."""
    wrong = []
    for path in all_files(root):
        with open(path, encoding='utf-8', errors='replace') as handle:
            names = INCLUDE.findall(handle.read())
        for name in names:
            target = os.path.normpath(os.path.join(os.path.dirname(path),
                                                   name))
            outside = os.path.relpath(target, root).startswith('..')
            if outside or not os.path.isfile(target):
                wrong.append((os.path.relpath(path, root), name))
    print('includes: %d leave re_std or name no file' % len(wrong))
    for path, name in wrong:
        print('  FAIL %s: "%s"' % (path, name))

    return wrong


def main():
    """Reads the options, runs the parts asked for, and reports."""
    parser = argparse.ArgumentParser(description='Measure re_std as built.')
    parser.add_argument('--only', default=','.join(PARTS))
    parser.add_argument('--cxx', default='g++,clang++')
    parser.add_argument('--levels', default=','.join(LEVELS))
    parser.add_argument('--against-std', action='store_true')
    parser.add_argument('--json')
    parser.add_argument('--jobs', type=int, default=os.cpu_count() or 1)
    parser.add_argument('--tree', default=os.path.join(HERE, '..', '..'))
    options = parser.parse_args()
    parts = options.only.split(',')
    options.levels = options.levels.split(',')
    options.cxx = [name for name in options.cxx.split(',')
                   if shutil.which(name)]
    root = os.path.join(os.path.abspath(options.tree), 'inc', 're_std')

    if not options.cxx or not os.path.isdir(root) or set(parts) - set(PARTS):
        print('measure_re_std: no compiler, no inc/re_std, or an unknown '
              'part', file=sys.stderr)

        return 2

    found, failed = {}, 0
    with concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        if 'headers' in parts:
            found['headers'], failed = measure_headers(root, options, pool)
        if 'umbrellas' in parts:
            found['umbrellas'] = measure_umbrellas(root, options, pool)
        if 'probes' in parts:
            found['probes'] = measure_probes(root, options, pool)
    if 'includes' in parts:
        found['includes'] = measure_includes(root)
        failed += len(found['includes'])
    if options.json:
        with open(options.json, 'w', encoding='utf-8') as handle:
            json.dump(found, handle, indent=1)

    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
