#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                  check_dcheck.py
#
# dawk's checker, dcheck, over the library with the C sheet: its warnings and
# errors, not its advice, held to a list of counts, one per file and finding.
# The sheet reports what the style guides say a token can show, and some of
# what it reports in other lanes' files is still to be swept, so a file the
# list has may keep its count; a count above it fails the run, as does a
# finding the list does not have, and a count below it is reported so that
# its line can come down. --write-known records a run's counts as the list.
#   dcheck is built from dawk's CMake leaf in a scratch folder, unless
# --dcheck names one; without CMake or a C compiler the run is a skip, not a
# failure. It reads inc/djinterp and src/djinterp, the roots the gates run
# every sheet over.
#
#   usage:   python3 scripts/ci/check_dcheck.py [options]
#   options: --known FILE         the list of counts a run is held to
#            --write-known FILE   write this run's counts as the list
#            --dcheck PATH        the dcheck to run (default: build one)
#            --sheet NAME         a sheet under res/sheets (default c_style;
#                                 more than one may be named)
#            --tree DIR           the tree to check (default: the one this
#                                 script is in)
#   exit:    0 when no count rose (or, without --known, there is no finding);
#            1 otherwise; 2 when dcheck could not be built or run
#
#
# path:      /scripts/ci/check_dcheck.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
#                                                            revised: 2026.12.22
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
LEAF = 'build/cmake/config/testing/djinterp/tools/dawk'
ROOTS = ('inc/djinterp', 'src/djinterp')
FINDING = re.compile(r'^([^:]+):\d+:\d+: (warn|error): (.*)$')


def build(tree, scratch):
    """Builds dcheck from dawk's CMake leaf in SCRATCH: its path, or None
    with the reason when it cannot be built."""
    cmake = shutil.which('cmake')
    if not cmake:
        return None, 'no cmake'
    out = os.path.join(scratch, 'leaf')
    for command in ([cmake, '-S', os.path.join(tree, LEAF), '-B', out],
                    [cmake, '--build', out, '--parallel', '--target',
                     'djinterp_dawk_dcheck']):
        result = subprocess.run(command, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT,
                                universal_newlines=True)
        if result.returncode != 0:
            return None, 'the leaf did not build: ' + \
                (result.stdout.strip().splitlines() or ['no output'])[-1]
    for directory, names, entries in os.walk(out):
        for entry in entries:
            if entry in ('dcheck', 'dcheck.exe'):
                return os.path.join(directory, entry), None
    return None, 'the leaf built no dcheck'


def findings(dcheck, tree, sheets):
    """Each sheet over each root: counts by (path, finding)."""
    counts = {}
    for sheet in sheets:
        for root in ROOTS:
            result = subprocess.run(
                [dcheck, '--source.files=all', '--report.findings=10000000',
                 os.path.join('res', 'sheets', sheet + '.dss'), root],
                cwd=tree, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                universal_newlines=True)
            if result.returncode not in (0, 1):
                raise RuntimeError('dcheck stopped on %s over %s: %s' % (
                    sheet, root, result.stderr.strip()[-200:]))
            for line in result.stdout.splitlines():
                match = FINDING.match(line)
                if match:
                    key = (match.group(1), match.group(3))
                    counts[key] = counts.get(key, 0) + 1
    return counts


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--known')
    parser.add_argument('--write-known')
    parser.add_argument('--dcheck')
    parser.add_argument('--sheet', action='append')
    parser.add_argument('--tree')
    options = parser.parse_args()

    tree = os.path.abspath(options.tree) if options.tree else TREE
    sheets = options.sheet or ['c_style']
    scratch = tempfile.mkdtemp(prefix='check_dcheck_')
    try:
        dcheck = options.dcheck
        if not dcheck:
            dcheck, why = build(tree, scratch)
            if not dcheck:
                skipped = why in ('no cmake',)
                print('%s check_dcheck: %s' % ('SKIP' if skipped else 'FAIL',
                                               why))
                return 0 if skipped else 2
        try:
            counts = findings(dcheck, tree, sheets)
        except (OSError, RuntimeError) as error:
            print('FAIL check_dcheck: %s' % error)
            return 2
    finally:
        shutil.rmtree(scratch, ignore_errors=True)

    known = {}
    if options.known:
        with open(options.known, encoding='utf-8') as handle:
            for line in handle:
                fields = line.rstrip('\r\n').split('\t')
                if len(fields) == 3 and not line.startswith('#'):
                    known[(fields[0], fields[1])] = int(fields[2])

    rose = 0
    for key in sorted(counts):
        allowed = known.get(key, 0)
        if counts[key] > allowed:
            rose += 1
            print('FAIL %s: %s: %d, the list has %d' % (key[0], key[1],
                                                       counts[key], allowed))
    for key in sorted(known):
        if counts.get(key, 0) < known[key] and \
                os.path.isfile(os.path.join(tree, key[0])):
            print('FIXED %s: %s: %d, the list has %d; lower it' % (
                key[0], key[1], counts.get(key, 0), known[key]))
    print('check_dcheck: %d findings in %d files, %d counts above the list'
          % (sum(counts.values()), len(set(path for path, _ in counts)),
             rose))

    if options.write_known:
        with open(options.write_known, 'w', encoding='utf-8',
                  newline='\n') as handle:
            handle.write('# djinterp: the C sheet\'s warnings and errors '
                         'still to be swept, file<TAB>finding<TAB>count,\n'
                         '# written by scripts/ci/check_dcheck.py '
                         '--write-known; a line comes down as its file is '
                         'swept\n')
            for key in sorted(counts):
                handle.write('%s\t%s\t%d\n' % (key[0], key[1], counts[key]))
    if options.known:
        return 1 if rose else 0
    return 1 if counts else 0


if __name__ == '__main__':
    sys.exit(main())
