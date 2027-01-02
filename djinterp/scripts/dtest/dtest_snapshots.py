#!/usr/bin/env python3
# =============================================================================
# djinterp [test]  -  scripts/dtest/dtest_snapshots.py
#
#   Reviews the snapshots a run left pending (modules/test/c/test_snapshot.h):
# each NAME.new a run in the pending mode wrote beside the snapshot NAME it
# differs from, or where NAME is missing, and each transcript NAME.t.new
# beside its transcript (test_transcript.h). For each, the script shows how the
# new text differs from the snapshot, a unified diff, and asks what to do:
#
#   a   accept: NAME.new becomes NAME
#   d   drop: NAME.new is removed, NAME left as it was
#   s   skip: both left for later
#   q   quit: this one and the rest left for later
#
#   --list names the pending snapshots and changes nothing; --accept-all and
# --drop-all settle every one without asking; --diff shows every diff and
# changes nothing. The folders searched are those given, by default the
# current one, and every folder beneath them; a snapshot is any file whose
# name ends in .new beside a file of the same name without it, or alone in
# a folder named snapshots, as the default template writes them. --suffix
# names the snapshots' own ending, by default .snap and .t, so that
# NAME.snap.new and NAME.t.new are pending and other .new files are not.
#
#   usage:   python3 scripts/dtest/dtest_snapshots.py [options] [folder ...]
#   options: --list         name them; change nothing
#            --diff         show every diff; change nothing
#            --accept-all   accept every one
#            --drop-all     drop every one
#            --suffix=S     the snapshots' ending (default .snap and .t;
#                           "" any)
#   exit:    0 when nothing is left pending (or for --list and --diff, when
#            nothing is pending), 1 when something is, 2 for a bad argument.
#
#
# requires:  Python 3.8 <--> 3.14
# path:      /scripts/dtest/dtest_snapshots.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.28
# =============================================================================

import difflib
import os
import sys


def pending_snapshots(folders, suffixes):
    """Every pending snapshot under the folders, as (new, snapshot) paths, in
    the order of their paths, a snapshot's name ending in one of the
    suffixes."""
    found = []

    for folder in folders:
        for root, dirs, files in os.walk(folder):
            dirs.sort()

            for name in sorted(files):
                if not any(name.endswith(suffix + '.new')
                           for suffix in suffixes):
                    continue

                snapshot = os.path.join(root, name[:-len('.new')])
                beside = os.path.exists(snapshot)

                if beside or (os.path.basename(root) == 'snapshots'):
                    found.append((os.path.join(root, name), snapshot))

    return found


def read_lines(path):
    """A file's lines, its line ends kept; none for a file that is not
    there."""
    if not os.path.exists(path):
        return []

    with open(path, 'r', encoding='utf-8', errors='replace',
              newline='') as file:
        return file.read().splitlines(keepends=True)


def show_diff(new, snapshot):
    """Writes how the new text differs from the snapshot."""
    old_lines = read_lines(snapshot)
    new_lines = read_lines(new)

    if not os.path.exists(snapshot):
        sys.stdout.write('new snapshot %s\n' % snapshot)

    for line in difflib.unified_diff(old_lines, new_lines,
                                     fromfile=snapshot, tofile=new):
        sys.stdout.write(line if line.endswith('\n') else line + '\n')


def accept(new, snapshot):
    """The new text becomes the snapshot."""
    os.replace(new, snapshot)


def drop(new):
    """The new text is removed."""
    os.remove(new)


def usage():
    """Writes the header's lines, as the help."""
    with open(__file__, encoding='utf-8') as file:
        for line in file:
            if line.startswith('#!'):
                continue

            if not line.startswith('#'):
                break

            sys.stdout.write(line[2:] if line.startswith('# ') else line[1:])


def main(argv):
    folders = []
    mode = 'ask'
    suffixes = ['.snap', '.t']

    for arg in argv:
        if arg in ('--list', '--diff', '--accept-all', '--drop-all'):
            mode = arg[2:]
        elif arg.startswith('--suffix='):
            suffixes = [arg[len('--suffix='):]]
        elif arg in ('-h', '--help'):
            usage()
            return 0
        elif arg.startswith('-'):
            sys.stderr.write('dtest_snapshots: unknown option %s\n' % arg)
            return 2
        else:
            folders.append(arg)

    found = pending_snapshots(folders or ['.'], suffixes)
    left = 0

    for new, snapshot in found:
        if mode == 'list':
            sys.stdout.write('%s\n' % new)
            left += 1
            continue

        if mode == 'diff':
            show_diff(new, snapshot)
            left += 1
            continue

        if mode == 'accept-all':
            accept(new, snapshot)
            continue

        if mode == 'drop-all':
            drop(new)
            continue

        show_diff(new, snapshot)
        answer = ''

        while answer not in ('a', 'd', 's', 'q'):
            try:
                answer = input('accept, drop, skip or quit [a/d/s/q]? ')
            except EOFError:
                answer = 'q'

            answer = answer.strip().lower()[:1]

        if answer == 'a':
            accept(new, snapshot)
        elif answer == 'd':
            drop(new)
        elif answer == 's':
            left += 1
        else:
            left += len(found) - found.index((new, snapshot))
            break

    sys.stdout.write('%d pending, %d left\n' % (len(found), left))

    return 1 if left else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
