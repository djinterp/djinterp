#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                             check_re_std_copy.py
#
# Holds the copy of re_std under deps/re_std to the release it was taken from.
# re_std is a library of its own, https://github.com/snealbli/re_std, and the
# copy is a part of it, byte for byte: its headers, what CMake needs to find
# and install them, its licence, and the notices that go with three headers.
# Its tests and documents stay there. A change to re_std is made there too, and
# comes here with the next copy.
#   deps/re_std.txt says which commit the copy is of, and gives each of its
# files and folders with the id that git gives it. The ids are worked out from
# the files as they are on disk, with a carriage return at a line's end left
# out, so this needs neither git nor a network, and holds in a release's
# archive and in a Windows checkout. In re_std's repository,
#     git ls-tree <commit> include LICENSE
# prints the same ids.
#
#   usage:   python3 -I scripts/ci/check_re_std_copy.py [options]
#   options: --take REPOSITORY COMMIT  replaces the copy with the one that a
#                                      clone of re_std has at a commit or tag,
#                                      and writes deps/re_std.txt
#            --tagged                  asks GitHub too: the version's tag is at
#                                      the commit that the copy is of
#   exit:    0 when they agree; 1 when they don't, with each difference; 2
#            when a clone, or GitHub, can't be read
#
#
# path:      /scripts/ci/check_re_std_copy.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
#                                                            revised: 2026.12.31
#*******************************************************************************
import argparse
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
COPY = 'deps/re_std'
LIST = 'deps/re_std.txt'
URL = 'https://github.com/snealbli/re_std.git'
# what the copy is of, in the order of the list
PARTS = ('CMakeLists.txt', 'LICENSE', 'README.txt',
         'cmake/re_std-config.cmake', 'cmake/re_std.pc.in',
         'docs/freebsd_catrig_license.txt', 'docs/unicode_license_v3.txt',
         'include')
VERSION = re.compile(r'^#define RE_STD_VERSION_STRING +"([^"]+)"', re.M)

HEAD = '''\
What deps/re_std is a copy of: re_std %s, from
https://github.com/snealbli/re_std, at the commit below. Each line after it
is a file or a folder of the copy, with the id that git gives it there.
  scripts/ci/check_re_std_copy.py writes this file and holds the copy to it.
Change nothing under deps/re_std: change re_std, and take a new copy.

commit %s
'''


def object_id(kind, content):
    """The id git gives an object."""
    return hashlib.sha1(b'%s %d\0' % (kind, len(content)) +
                        content).hexdigest()


def id_of(path):
    """The id git gives a file, or a folder with all it holds."""
    if os.path.isfile(path):
        with open(path, 'rb') as handle:
            return object_id(b'blob', handle.read().replace(b'\r\n', b'\n'))
    entries = []
    for name in os.listdir(path):
        inner = os.path.join(path, name)
        folder = os.path.isdir(inner)
        entries.append((name.encode() + (b'/' if folder else b''),
                        b'40000 ' if folder else b'100644 ',
                        name.encode(),
                        id_of(inner)))
    # git sorts a folder as if its name ended with a slash
    return object_id(b'tree', b''.join(
        mode + name + b'\0' + bytes.fromhex(found)
        for _, mode, name, found in sorted(entries)))


def version(root):
    """The version that a re_std's header states."""
    with open(os.path.join(root, 'include', 're_std', 'version.h'),
              encoding='utf-8') as handle:
        return VERSION.search(handle.read()).group(1)


def listed(tree):
    """The commit and the ids that the list gives."""
    with open(os.path.join(tree, LIST), encoding='utf-8') as handle:
        text = handle.read()
    commit = re.search(r'^commit ([0-9a-f]{40})$', text, re.M)
    if not commit:
        raise SystemExit('check_re_std_copy: %s names no commit' % LIST)
    return commit.group(1), dict(
        (path, found) for found, path in
        re.findall(r'^([0-9a-f]{40})  (\S+)$', text, re.M))


def git(*command):
    """What a git command prints, or the end of this run."""
    done = subprocess.run(('git',) + command, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE)
    if done.returncode:
        print('check_re_std_copy: git: %s' % done.stderr.decode().strip(),
              file=sys.stderr)
        raise SystemExit(2)
    return done.stdout


def take(tree, repository, ref):
    """Replaces the copy, and the list."""
    commit = git('-C', repository, 'rev-parse', '--verify',
                 ref + '^{commit}').decode().strip()
    packed = git('-C', repository, '-c', 'core.autocrlf=false', 'archive',
                 '--format=tar', commit, '--', *PARTS)
    where = os.path.join(tree, COPY)
    shutil.rmtree(where, ignore_errors=True)
    with tarfile.open(fileobj=io.BytesIO(packed)) as archive:
        for entry in archive:
            place = os.path.join(where, *entry.name.split('/'))
            if entry.isdir():
                os.makedirs(place, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(place), exist_ok=True)
            with open(place, 'wb') as handle:
                handle.write(archive.extractfile(entry).read())
    with open(os.path.join(tree, LIST), 'w', encoding='utf-8',
              newline='\n') as handle:
        handle.write(HEAD % (version(where), commit))
        for part in PARTS:
            handle.write('%s  %s\n' % (id_of(os.path.join(where, part)),
                                       part))


def differences(tree):
    """Each way in which the copy is not what the list says."""
    where = os.path.join(tree, COPY)
    _, ids = listed(tree)
    out = []
    if sorted(ids) != sorted(PARTS):
        out.append('%s lists other parts than this script takes' % LIST)
    for part in sorted(ids):
        place = os.path.join(where, *part.split('/'))
        if not os.path.exists(place):
            out.append('%s/%s is missing' % (COPY, part))
        elif id_of(place) != ids[part]:
            out.append('%s/%s is not as re_std has it' % (COPY, part))
    for folder, _, files in os.walk(where):
        for name in files:
            path = os.path.relpath(os.path.join(folder, name),
                                   where).replace(os.sep, '/')
            if path not in ids and path.split('/')[0] not in ids:
                out.append('%s/%s is not of the copy' % (COPY, path))
    return out


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--take', nargs=2, metavar=('REPOSITORY', 'COMMIT'))
    parser.add_argument('--tagged', action='store_true')
    options = parser.parse_args()
    if options.take:
        take(TREE, *options.take)

    found = differences(TREE)
    commit, _ = listed(TREE)
    number = version(os.path.join(TREE, COPY))
    if options.tagged:
        tag = 'refs/tags/v%s' % number
        lines = git('ls-remote', URL, tag, tag + '^{}').decode().split('\n')
        there = [line.split('\t')[0] for line in lines if line]
        # an annotated tag has a second line, which is the commit's
        if not there:
            found.append('re_std has no tag v%s' % number)
        elif there[-1] != commit:
            found.append('re_std\'s v%s is at %s, and the copy is of %s' % (
                number, there[-1][:9], commit[:9]))
    for line in found:
        print('check_re_std_copy: ' + line)
    if not found:
        print('check_re_std_copy: deps/re_std is re_std %s, at %s' % (
            number, commit[:9]))
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main())
