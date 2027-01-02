#!/usr/bin/env python3
# =============================================================================
# djinterp [test]  -  scripts/dtest/dtest_state_merge.py
#
#   Folds the state files of a split run's shards into one (test_suite.h,
# 3.16 and 3.18), for the next run to read: so a run shared out by time
# (--shard-by=time) goes by each test's latest time, and --failed-first and
# --rerun-failed by its latest result. Each shard reads the same state file
# as it starts, writes its own tests' results into its copy as it ends, and
# leaves every other line as it was.
#   With the file the shards started from (--base=PATH), a test's line is the
# one a shard changed, or added: the shard that ran it; a test no shard ran
# keeps the base's line. With no base, every line of every file is kept, a
# later file's over an earlier one's for the same test. The files are read
# as the program reads them: a first line, "djinterp-test-state 2" (or the
# first version's, 1), then a line a test, its result, its time in
# nanoseconds and its path. The merged file is version 2, a line a test in
# the order of their paths, written to --output=PATH, through a file beside
# it, or to the standard output.
#
#   usage:   python3 scripts/dtest/dtest_state_merge.py [--base=PATH]
#                [--output=PATH] SHARD ...
#   exit:    0, 1 for a file that cannot be read or is not a state file, 2
#            for a bad argument.
#
#
# requires:  Python 3.8 <--> 3.14
# path:      /scripts/dtest/dtest_state_merge.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
#                                                            revised: 2026.12.26
# =============================================================================

import os
import sys

# the first lines the program reads, and the one this writes
HEADERS = ('djinterp-test-state 1', 'djinterp-test-state 2')
HEADER = 'djinterp-test-state 2'

# a test's results, as the program writes them
RESULTS = ('passed', 'failed', 'skipped', 'flaky')


class Refused(Exception):
    """A file that cannot be read, or is not a state file."""


def read_state(path):
    """A state file's lines, by each test's path as the file writes it."""
    try:
        with open(path, 'rb') as f:
            text = f.read().decode('utf-8')
    except (OSError, UnicodeDecodeError) as problem:
        raise Refused('%s: cannot be read: %s' % (path, problem))

    lines = text.split('\n')

    if lines[0].rstrip('\r') not in HEADERS:
        raise Refused('%s: not a state file (its first line is not '
                      '"%s")' % (path, HEADER))

    tests = {}

    for number, line in enumerate(lines[1:], 2):
        line = line.rstrip('\r')

        # the end, or a blank line
        if not line:
            continue

        parts = line.split(' ', 2)

        if ( (len(parts) != 3) or (parts[0] not in RESULTS) or
             (not parts[1].isdigit()) or (not parts[2]) ):
            raise Refused('%s:%d: not a test\'s line: %s'
                          % (path, number, line))

        tests[parts[2]] = line

    return tests


def merge(base, shards):
    """The shards' lines over the base's: a test's line is a shard's where
    it differs from the base's, or the base has none; with no base, the last
    file's that has it."""
    merged = dict(base) if base is not None else {}

    for shard in shards:
        for path, line in shard.items():
            if (base is None) or (base.get(path) != line):
                merged[path] = line

    return merged


def write_state(tests, output):
    """The merged file: its first line, then a line a test, by path."""
    text = HEADER + '\n' + ''.join(tests[path] + '\n'
                                   for path in sorted(tests))

    if not output:
        sys.stdout.write(text)

        return

    # beside it first, then over it, so a merge that stops leaves it whole
    temp = output + '.tmp'

    with open(temp, 'wb') as f:
        f.write(text.encode('utf-8'))

    os.replace(temp, output)


def usage(problem):
    """Says what was wrong, and how the script is used; gives the exit code
    for a bad argument."""
    sys.stderr.write('dtest_state_merge: %s\n'
                     'usage: python3 scripts/dtest/dtest_state_merge.py '
                     '[--base=PATH] [--output=PATH] SHARD ...\n' % problem)

    return 2


def main(argv):
    base_path = None
    output = None
    shard_paths = []

    for arg in argv:
        if arg.startswith('--base='):
            base_path = arg[len('--base='):]
        elif arg.startswith('--output='):
            output = arg[len('--output='):]
        elif arg.startswith('--'):
            return usage('unknown option ' + arg)
        else:
            shard_paths.append(arg)

    if not shard_paths:
        return usage('no shard\'s state file to merge')

    if (base_path == '') or (output == ''):
        return usage('--base= and --output= each name a file')

    try:
        base = read_state(base_path) if base_path else None
        shards = [read_state(path) for path in shard_paths]
        write_state(merge(base, shards), output)
    except Refused as problem:
        sys.stderr.write('dtest_state_merge: %s\n' % problem)

        return 1
    except OSError as problem:
        sys.stderr.write('dtest_state_merge: %s: cannot be written: %s\n'
                         % (output, problem))

        return 1

    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
