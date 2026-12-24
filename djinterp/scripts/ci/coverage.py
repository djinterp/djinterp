#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                      coverage.py
#
# What a build's tests ran of the library, a module and a language at a time:
# lines, functions and branches.
#   The build is GCC's with --coverage, its tests already run. Each object's
# notes (.gcno), with the counts its programs left beside them (.gcda), go
# through gcov, and a line that several objects hold, a header's or a source
# that many tests compile, counts once, as run where any of them ran it. An
# object nothing ran counts its lines as not run. A source in no object, and a
# header whose templates nothing instantiates, has no lines at all to gcov, so
# each is counted beside the table: a module can read as covered because the
# rest of it was never compiled.
#   A branch that only an exception takes is left out.
#
#   usage:   python3 scripts/ci/coverage.py BUILD [--tree DIR] [--gcov GCOV]
#                [--markdown] [--json FILE] [--floor MODULE=PERCENT]...
#   BUILD    the build's folder.
#   options: --tree DIR     the tree (default: the one this script is in)
#            --gcov GCOV    gcov, of the version of the GCC that built it
#                           (default: gcov)
#            --markdown     the table in Markdown, for a job's summary
#            --json FILE    each file's counts, and the lines not run, too
#            --floor MODULE=PERCENT   the lines of a module, both languages
#                           together, that must have run; `core` is the roots,
#                           env, memory, container, functional, option and util
#   exit:    0, or 1 when a module is below its floor or the build has no notes
#
#
# path:      /scripts/ci/coverage.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************
import argparse
import collections
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tempfile

TREE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                     '..', '..'))
CORE = ('(root)', 'env', 'memory', 'container', 'functional', 'option', 'util')
KINDS = ('lines', 'functions', 'branches')


def notes(build):
    """Every object's notes in a build."""
    for folder, folders, files in os.walk(build):
        folders.sort()
        for name in sorted(files):
            if name.endswith('.gcno'):
                yield os.path.join(folder, name)


def inside(tree, path):
    """A path from the tree's top, or None for one that is not the library's:
    outside inc/ and src/, or a program's of its own (tools/, ui/)."""
    path = os.path.normpath(os.path.join(tree, path))
    if not path.startswith(tree + os.sep):
        return None
    path = os.path.relpath(path, tree).replace(os.sep, '/')
    if not re.match(r'(inc|src)/(djinterp|re_std)/', path) or \
            '/tools/' in path or '/test/t_' in path:
        return None
    return path


def counts(job):
    """One object's lines, functions and branches, by gcov."""
    gcov, tree, note = job
    data = note[:-len('.gcno')] + '.gcda'
    ran = os.path.exists(data)
    out = subprocess.run([gcov, '--json-format', '--stdout',
                          '--branch-probabilities', data if ran else note],
                         capture_output=True, cwd=tempfile.gettempdir(),
                         check=False).stdout
    files = []
    for text in out.decode('utf-8', 'replace').splitlines():
        try:
            found = json.loads(text)
        except ValueError:
            continue
        for each in found.get('files', []):
            path = inside(tree, os.path.join(
                found.get('current_working_directory', ''), each['file']))
            if path is None:
                continue
            lines = {}
            branches = {}
            for line in each['lines']:
                number = line['line_number']
                lines[number] = lines.get(number, 0) + line['count']
                taken = [branch['count'] for branch in line.get('branches', [])
                         if not branch.get('throw')]
                if taken:
                    branches[number] = taken
            functions = {}
            for function in each['functions']:
                number = function['start_line']
                functions[number] = (functions.get(number, 0) +
                                     function['execution_count'])
            files.append((path, lines, functions, branches))
    return files


def merge(kept, new):
    """Adds one object's counts of a file to what the others gave."""
    lines, functions, branches = kept
    for number, count in new[0].items():
        lines[number] = lines.get(number, 0) + count
    for number, count in new[1].items():
        functions[number] = functions.get(number, 0) + count
    for number, taken in new[2].items():
        old = branches.get(number)
        if old is not None and len(old) == len(taken):
            branches[number] = [a + b for a, b in zip(old, taken)]
        elif old is None or sum(map(bool, taken)) > sum(map(bool, old)):
            # two instantiations of a line can have different branches
            branches[number] = taken


def place(path):
    """A file's module and language: ('container', 'C++')."""
    parts = path.split('/')
    if parts[1] == 're_std':
        return 're_std', 'C' if parts[2] == 'c' else 'C++'
    parts = parts[2:]
    language = 'C++' if path.endswith(('.hpp', '.cpp')) else 'C'
    if parts[0] in ('c', 'cpp'):
        return parts[1] if len(parts) > 2 else '(root)', language
    if parts[0] == 'modules':
        return parts[1], language
    return parts[0], language


def bodies(text):
    """Whether a header's text defines a function of its own."""
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*|^\s*#(?:[^\n]*\\\n)*[^\n]*', ' ', text, flags=re.M)
    text = re.sub(r'\brequires\b[^;{]*\{', ' ', text)
    return bool(re.search(r'\)\s*(?:const|noexcept|D_NOEXCEPT|\s)*\{', text))


def unseen(tree, seen):
    """The sources no object was made of, and the C++ headers with code that
    nothing instantiates, by module and language."""
    found = collections.Counter()
    for top in ('src', 'inc'):
        for folder, folders, files in os.walk(os.path.join(tree, top)):
            folders.sort()
            for name in files:
                path = inside(tree, os.path.join(folder, name))
                if path is None or path in seen:
                    continue
                if top == 'src' and not name.endswith(('.c', '.cpp')) or \
                        top == 'inc' and not name.endswith('.hpp'):
                    continue
                with open(os.path.join(folder, name), encoding='utf-8',
                          errors='replace') as file:
                    if bodies(file.read()):
                        found[place(path)] += 1
    return found


def share(hit, total):
    """A percentage, or a dash where there is nothing to have run."""
    return '%.1f' % (100.0 * hit / total) if total else '-'


def main():
    """Reads the build's counts and prints them by module."""
    parser = argparse.ArgumentParser(description='coverage by module')
    parser.add_argument('build')
    parser.add_argument('--tree', default=TREE)
    parser.add_argument('--gcov', default='gcov')
    parser.add_argument('--markdown', action='store_true')
    parser.add_argument('--json')
    parser.add_argument('--floor', action='append', default=[])
    options = parser.parse_args()
    tree = os.path.abspath(options.tree)

    kept = {}
    jobs = [(options.gcov, tree, note)
            for note in notes(os.path.abspath(options.build))]
    with concurrent.futures.ProcessPoolExecutor() as pool:
        for files in pool.map(counts, jobs, chunksize=8):
            for path, *new in files:
                merge(kept.setdefault(path, ({}, {}, {})), new)
    if not kept:
        print('coverage: no notes under %s: build it with --coverage'
              % options.build)
        return 1

    table = collections.defaultdict(collections.Counter)
    listed = {}
    for path, (lines, functions, branches) in sorted(kept.items()):
        taken = [count for each in branches.values() for count in each]
        row = {}
        for kind, of in zip(KINDS, (list(lines.values()),
                                    list(functions.values()), taken)):
            row[kind] = len(of)
            row[kind + '_run'] = sum(map(bool, of))
        table[place(path)].update(row)
        listed[path] = dict(row, not_run=sorted(
            number for number, count in lines.items() if not count))
    if options.json:
        with open(options.json, 'w', encoding='utf-8') as file:
            json.dump(listed, file, indent=0, sort_keys=True)

    absent = unseen(tree, kept)
    total = collections.Counter()
    for row in table.values():
        total.update(row)
    rows = [place_ + (table[place_], absent[place_])
            for place_ in sorted(set(table) | set(absent))]
    rows.append(('all', '', total, sum(absent.values())))
    head = ('module', 'language', 'lines', 'run %', 'functions %',
            'branches %', 'files not compiled')
    form = '| %s | %s | %s | %s | %s | %s | %s |' if options.markdown else \
        '%-12s %-9s %8s %7s %12s %11s %19s'
    print(form % head)
    if options.markdown:
        print('|---|---|--:|--:|--:|--:|--:|')
    for module, language, row, missing in rows:
        print(form % ((module, language, row['lines']) + tuple(
            share(row[kind + '_run'], row[kind]) for kind in KINDS) +
            (missing,)))

    below = 0
    for floor in options.floor:
        name, percent = floor.split('=')
        of = collections.Counter()
        for (module, _), row in table.items():
            if module == name or name == 'core' and module in CORE:
                of.update(row)
        reached = 100.0 * of['lines_run'] / max(1, of['lines'])
        if reached < float(percent):
            below += 1
            print('coverage: %s ran %.1f%% of its lines, below its floor, %s%%'
                  % (name, reached, percent))
    return 1 if below else 0


if __name__ == '__main__':
    sys.exit(main())
