#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                     check_eol.py
#
# The repository keeps every text file LF, as core.autocrlf makes it; a
# Windows checkout holds them CRLF and git turns them back on add (ruled
# 2026.11.05, .gitattributes). A clone without core.autocrlf adds a CRLF file
# as it is, carriage returns and all, and git keeps it so from then on: a
# later add with core.autocrlf set leaves a file alone whose blob already
# holds them. This check reads the blobs themselves and lists each text file
# whose blob holds a carriage return. A file .gitattributes marks -text keeps
# its bytes as they are, so its carriage returns are its own (dawk's
# text_bad.c and its two crlf.h test them); a file git takes for binary is
# not a text file.
#   By default it reads HEAD's tree. With --cached it reads the index, as a
# commit about to be made would keep it; with --since REV, only the files
# changed between REV and the revision read.
#   The fix for a blob already kept with carriage returns is to add it
# again, renormalized:
#     git -c core.autocrlf=true add --renormalize .
#
#   usage:   python3 scripts/ci/check_eol.py [options]
#   options: --rev REV   the revision whose tree is read (default HEAD)
#            --cached    read the index instead of a revision's tree
#            --since REV only the files changed from REV to the revision (or
#                        to the index, with --cached)
#            --tree DIR  the tree to check (default: the one this script is
#                        in); only its files are read
#   exit:    0 when no text file's blob holds a carriage return; 1 when one
#            does; 2 when git cannot read the tree
#
#
# path:      /scripts/ci/check_eol.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.24
#*******************************************************************************
import argparse
import os
import subprocess
import sys


TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))


def git(arguments, cwd, data=None):
    """Runs git in a folder; returns its output, or None when it fails."""
    result = subprocess.run(['git'] + arguments, cwd=cwd, input=data,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode != 0:
        return None
    return result.stdout


def is_binary(data):
    """Whether git would take these bytes for binary: a NUL in the first
    8000 bytes, as its own test reads them."""
    return b'\0' in data[:8000]


def candidates(top, prefix, options):
    """The paths, from the repository's top, of the files whose blobs may
    hold a carriage return; None when git cannot read the revisions."""
    if options.since:
        arguments = ['diff', '--name-only', '-z', '--diff-filter=AMR']
        if options.cached:
            arguments += ['--cached', options.since]
        else:
            arguments += [options.since, options.rev]
        listed = git(arguments + ['--', prefix], top)
        if listed is None:
            return None
        return [name for name in listed.decode('utf-8').split('\0') if name]
    if options.cached:
        listed = git(['grep', '--cached', '-I', '-l', '-z', '\r', '--',
                      prefix], top)
    else:
        listed = git(['grep', '-I', '-l', '-z', '\r', options.rev, '--',
                      prefix], top)
    if listed is None:
        # git grep fails when nothing matches as when it cannot read
        return []
    names = [name for name in listed.decode('utf-8').split('\0') if name]
    if not options.cached:
        names = [name.split(':', 1)[1] for name in names]
    return names


def text_unset(top, names):
    """The paths .gitattributes marks -text."""
    if not names:
        return set()
    out = git(['check-attr', '-z', 'text', '--stdin'], top,
              ''.join(name + '\0' for name in names).encode('utf-8'))
    if out is None:
        return set()
    fields = out.decode('utf-8').split('\0')
    return {fields[i] for i in range(0, len(fields) - 2, 3)
            if fields[i + 2] == 'unset'}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--rev', default='HEAD')
    parser.add_argument('--cached', action='store_true')
    parser.add_argument('--since', default=None)
    parser.add_argument('--tree', default=TREE)
    options = parser.parse_args()

    tree = os.path.abspath(options.tree)
    top = git(['rev-parse', '--show-toplevel'], tree)
    if top is None:
        print('check_eol: %s is not in a git work tree' % tree)
        return 2
    top = top.decode('utf-8').strip()
    prefix = os.path.relpath(tree, top).replace(os.sep, '/')
    prefix = '.' if prefix == '.' else prefix + '/'
    names = candidates(top, prefix, options)
    if names is None:
        print('check_eol: git cannot read %s' % (options.since or options.rev))
        return 2

    own = text_unset(top, names)
    found = []
    for name in names:
        if name in own:
            continue
        spec = ':' + name if options.cached else options.rev + ':' + name
        data = git(['cat-file', 'blob', spec], top)
        if not data or is_binary(data) or b'\r' not in data:
            continue
        found.append((name, data.count(b'\r'), data.count(b'\n')))

    for name, returns, lines in found:
        print('%s: %d carriage returns in %d lines' % (name, returns, lines))
    where = 'the index' if options.cached else options.rev
    if found:
        print('check_eol: %d text files hold carriage returns in %s; add them '
              'again with: git -c core.autocrlf=true add --renormalize .'
              % (len(found), where))
        return 1
    print('check_eol: no text file holds a carriage return in %s' % where)
    return 0


if __name__ == '__main__':
    sys.exit(main())
