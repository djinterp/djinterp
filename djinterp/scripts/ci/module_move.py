#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                   module_move.py
#
# The module move (ruled 2026.11.24, landed 2026.12.03): each module's
# folders, under every root, move from <language>/modules/<module>/ to
# modules/<module>/<language>/, so that a module is one folder a root:
#
#     inc/djinterp/c/modules/net/http/      inc/djinterp/modules/net/c/http/
#     inc/djinterp/cpp/modules/net/         inc/djinterp/modules/net/cpp/
#     inc/djinterp/config/c/modules/net/    inc/djinterp/modules/net/config/c/
#     inc/djinterp/config/env/net/          inc/djinterp/modules/net/config/env/
#     inc/djinterp/env/net/                 inc/djinterp/modules/net/env/
#
# under inc/djinterp, src/djinterp, tests/djinterp, docs/djinterp and the
# testing tree (build/cmake/config/testing/djinterp), with DTest's defaults
# header (config/cpp/defaults/test/) going with the test module. The core,
# the loose headers, the umbrellas, the platform's env/ and config/, the
# tools and re_std keep their paths.
#   The text of a file follows the paths: a quoted include that finds its
# header from the including file's folder is worked out again from both
# files' new places; every other path that names a module's folder, in an
# include, a CMake list, a script, a punch list or a document, is rewritten
# by the map. A header's guard and a banner's tag stay as they were: the
# gates derive both from the module's place as before the move.
#   A zip cut on a tree before the move is mapped the same way (--zip):
# each file to its new path, its text rewritten, so that merge_window.py
# lays it over the moved tree with the move's commit for its base.
#   usage:   python3 scripts/ci/module_move.py --plan OUT.tsv
#            python3 scripts/ci/module_move.py --move
#            python3 scripts/ci/module_move.py --rewrite
#            python3 scripts/ci/module_move.py --zip IN.zip OUT.zip
#                     [--deletions IN.txt OUT.txt]
#            [--tree DIR] (the tree, where this file is not in it)
#            (--plan, --move and --rewrite from a checkout of the tree;
#            --move renames the files on disk, --rewrite then rewrites their
#            text, each to be committed by itself; --zip from a checkout of
#            the moved tree, whose files it maps back to know the old ones)
#   exit:    0 done; 1 a problem, said; 2 the run could not start
#
#
# path:      /scripts/ci/module_move.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
#                                                            revised: 2026.12.02
#*******************************************************************************
import argparse
import os
import posixpath
import re
import subprocess
import sys
import zipfile

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
MODULES = ('db', 'interp', 'jit', 'math', 'net', 'parse', 'parsegen',
           'render', 'test', 'wasm')
ROOTS = ('inc/djinterp', 'src/djinterp', 'tests/djinterp', 'docs/djinterp',
         'build/cmake/config/testing/djinterp')
# files whose paths are a record of their day, and keep them: the decision
# records and roadmaps, the folder dumps under scripts/, and this file
KEEP = re.compile(r'(^|/)(djinterp_decisions\.html|decisions\.html|'
                  r'[^/]*roadmap[^/]*\.html)$|^scripts/[^/]+\.txt$|'
                  r'^scripts/ci/module_move\.py$')
# the module's folders under one root, now and then
FORMS = (('c/modules/%s/', 'modules/%s/c/'),
         ('cpp/modules/%s/', 'modules/%s/cpp/'),
         ('config/c/modules/%s/', 'modules/%s/config/c/'),
         ('config/cpp/modules/%s/', 'modules/%s/config/cpp/'),
         ('config/env/%s/', 'modules/%s/config/env/'),
         ('env/%s/', 'modules/%s/env/'))
SPECIAL = (('inc/djinterp/config/cpp/defaults/test/',
            'inc/djinterp/modules/test/config/cpp/defaults/'),)
PAIRS = [(root + '/' + now % m, root + '/' + then % m)
         for root in ROOTS for m in MODULES for now, then in FORMS]
PAIRS += list(SPECIAL)
# the longest first, so that config/c/modules/ is not read as c/modules/
FORWARD = sorted(PAIRS, key=lambda pair: len(pair[0]), reverse=True)
BACKWARD = sorted(((then, now) for now, then in PAIRS),
                  key=lambda pair: len(pair[0]), reverse=True)

CODE = ('.h', '.hpp', '.c', '.cpp', '.inl', '.ipp', '.tpp', '.inc', '.def',
        '.in')
INCLUDE = re.compile(r'^([ \t]*#[ \t]*include[ \t]*)"([^"\n]+)"([^\n]*)$',
                     re.M)
LINK = re.compile(r'\b(href|src)="([^"#:?]+)([#?][^"]*)?"')
M = '(' + '|'.join(MODULES) + ')'
EDGE = r'(?![A-Za-z0-9_-])'
# the map as text: each form of a module's folder, wherever a path names it
# (the longer forms first; a form once rewritten matches none of them)
TEXT = [
    (re.compile(r'(?<![A-Za-z0-9_])config/(c|cpp)/modules/' + M + EDGE),
     r'modules/\2/config/\1'),
    (re.compile(r'(?<![A-Za-z0-9_])config/cpp/defaults/test' + EDGE),
     r'modules/test/config/cpp/defaults'),
    (re.compile(r'(?<![A-Za-z0-9_])djinterp/config/env/' + M + EDGE),
     r'djinterp/modules/\1/config/env'),
    (re.compile(r'(?<![A-Za-z0-9_])(c|cpp)/modules/' + M + EDGE),
     r'modules/\2/\1'),
    (re.compile(r'(?<![A-Za-z0-9_])djinterp/env/' + M + EDGE),
     r'djinterp/modules/\1/env'),
]


def run(*args):
    return subprocess.run(args, cwd=TREE, check=True, capture_output=True,
                          text=True).stdout


def git_top():
    return run('git', 'rev-parse', '--show-toplevel').strip()


def tree_files():
    """The tree's files, by their paths under the tree's root."""
    out = subprocess.run(['git', 'ls-files', '-z', '--', '.'], cwd=TREE,
                         check=True, capture_output=True).stdout
    return [f for f in out.decode('utf-8').split('\0') if f]


def outer_files():
    """The files beside the tree in its repository that name its paths (the
    workflows), by their paths under the repository's root."""
    top = git_top()
    if os.path.realpath(top) == os.path.realpath(TREE):
        return top, []
    out = subprocess.run(['git', 'ls-files', '-z', '--', '.github'], cwd=top,
                         check=True, capture_output=True).stdout
    return top, [f for f in out.decode('utf-8').split('\0') if f]


def forward(path):
    """A path's place after the move, or None where it does not move."""
    for now, then in FORWARD:
        if path.startswith(now):
            return then + path[len(now):]
    return None


def backward(path):
    """A path's place before the move, or None where it did not move."""
    for then, now in BACKWARD:
        if path.startswith(then):
            return now + path[len(then):]
    return None


def text_map(text):
    for pattern, repl in TEXT:
        text = pattern.sub(repl, text)
    return text


def include_map(old, new, text, old_files):
    """Each quoted include of a C or C++ file: one that finds its header from
    the file's folder, worked out again from both new places; any other, by
    the map. The comment after it keeps its column where it can."""
    here, there = posixpath.dirname(old), posixpath.dirname(new)

    def one(match):
        head, spec, tail = match.group(1), match.group(2), match.group(3)
        target = posixpath.normpath(posixpath.join(here, spec))
        if target in old_files:
            moved = forward(target) or target
            if moved == target and new == old:
                return match.group(0)
            spec2 = posixpath.relpath(moved, there)
            if spec.startswith('./') and not spec2.startswith('../'):
                spec2 = './' + spec2
        else:
            spec2 = text_map(spec)
        if spec2 == spec:
            return match.group(0)
        if tail.strip():
            pad = len(tail) - len(tail.lstrip(' '))
            pad = max(1, pad - (len(spec2) - len(spec)))
            tail = ' ' * pad + tail.lstrip(' ')
        return '%s"%s"%s' % (head, spec2, tail)

    return INCLUDE.sub(one, text)


def link_map(old, new, text, old_files, old_dirs):
    """Each relative link of a document that finds a file or folder of the
    tree, worked out again from both new places."""
    here, there = posixpath.dirname(old), posixpath.dirname(new)

    def one(match):
        attr, url, rest = match.group(1), match.group(2), match.group(3) or ''
        if url.startswith('/'):
            return match.group(0)
        target = posixpath.normpath(posixpath.join(here, url))
        if target not in old_files and target not in old_dirs:
            return match.group(0)
        moved = forward(target if target in old_files else target + '/')
        moved = (moved or target).rstrip('/')
        if moved == target and new == old:
            return match.group(0)
        url2 = posixpath.relpath(moved, there)
        if url.endswith('/') and not url2.endswith('/'):
            url2 += '/'
        return '%s="%s%s"' % (attr, url2, rest)

    return LINK.sub(one, text)


def folders_of(files):
    dirs = set()
    for f in files:
        d = posixpath.dirname(f)
        while d and d not in dirs:
            dirs.add(d)
            d = posixpath.dirname(d)
    return dirs


def rewrite(old, text, old_files, old_dirs):
    """A file's new path and its text, from its path and text before the
    move; the text is None where it is not rewritten."""
    new = forward(old) or old
    if KEEP.search(old):
        return new, None
    out = text
    if old.endswith(CODE):
        out = include_map(old, new, out, old_files)
    if old.endswith(('.html', '.htm')):
        out = link_map(old, new, out, old_files, old_dirs)
    out = text_map(out)
    return new, (out if out != text else None)


def read_text(data):
    """A file's bytes as text with its line endings, or None for bytes that
    are not UTF-8 text."""
    if b'\0' in data:
        return None
    try:
        return data.decode('utf-8')
    except UnicodeDecodeError:
        return None


def binary(path, attributes):
    return any(re.fullmatch(pattern, path) for pattern in attributes)


def unset_text():
    """The tree's paths git keeps as bytes (-text), as patterns."""
    patterns = []
    try:
        lines = open(os.path.join(TREE, '.gitattributes'),
                     encoding='utf-8').read().splitlines()
    except OSError:
        return patterns
    for line in lines:
        words = line.split()
        if len(words) > 1 and '-text' in words[1:]:
            pattern = re.escape(words[0]).replace(r'\*\*', '.*')
            pattern = pattern.replace(r'\*', '[^/]*')
            patterns.append(pattern)
            moved = forward(words[0].split('*')[0])
            if moved:
                patterns.append(re.escape(moved) + '.*')
    return patterns


def plan(out):
    files = tree_files()
    moves = [(f, forward(f)) for f in files if forward(f)]
    taken = set(files) - set(f for f, _ in moves)
    clash = [n for _, n in moves if n in taken]
    with open(out, 'w', encoding='utf-8', newline='\n') as handle:
        for old, new in moves:
            handle.write('%s\t%s\n' % (old, new))
    print('module_move: %d files move; %d clashes' % (len(moves), len(clash)))
    for name in clash:
        print('  clash: %s' % name)
    return 1 if clash else 0


def move():
    files = tree_files()
    moves = [(f, forward(f)) for f in files if forward(f)]
    if any(backward(f) for f in files if not forward(f)):
        print('module_move: the tree has moved already', file=sys.stderr)
        return 1
    for old, new in moves:
        os.renames(os.path.join(TREE, old), os.path.join(TREE, new))
    print('module_move: %d files moved' % len(moves))
    return 0


def rewrite_tree():
    files = tree_files()
    old_of = dict((f, backward(f) or f) for f in files)
    old_files = set(old_of.values())
    old_dirs = folders_of(old_files)
    attributes = unset_text()
    changed = 0
    for path in files:
        if binary(path, attributes):
            continue
        full = os.path.join(TREE, path)
        with open(full, 'rb') as handle:
            text = read_text(handle.read())
        if text is None:
            continue
        new, out = rewrite(old_of[path], text, old_files, old_dirs)
        if out is not None:
            with open(full, 'wb') as handle:
                handle.write(out.encode('utf-8'))
            changed += 1
    top, extra = outer_files()
    for path in extra:
        full = os.path.join(top, path)
        with open(full, 'rb') as handle:
            text = read_text(handle.read())
        if text is None:
            continue
        out = text_map(text)
        if out != text:
            with open(full, 'wb') as handle:
                handle.write(out.encode('utf-8'))
            changed += 1
    print('module_move: %d files rewritten' % changed)
    return 0


def map_zip(source, target, deletions):
    files = tree_files()
    with zipfile.ZipFile(source) as zin:
        names = [n for n in zin.namelist() if not n.endswith('/')]
        old_files = set(backward(f) or f for f in files) | set(names)
        old_dirs = folders_of(old_files)
        attributes = unset_text()
        moved = 0
        with zipfile.ZipFile(target, 'w', zipfile.ZIP_DEFLATED) as zout:
            for name in names:
                data = zin.read(name)
                new = forward(name) or name
                text = None if binary(name, attributes) else read_text(data)
                if text is not None:
                    _, out = rewrite(name, text, old_files, old_dirs)
                    if out is not None:
                        data = out.encode('utf-8')
                if new != name:
                    moved += 1
                info = zipfile.ZipInfo(new, zin.getinfo(name).date_time)
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = zin.getinfo(name).external_attr
                zout.writestr(info, data)
    print('module_move: %s: %d files, %d of them moved' %
          (os.path.basename(target), len(names), moved))
    if deletions:
        source_list, target_list = deletions
        lines = open(source_list, encoding='utf-8').read().splitlines()
        with open(target_list, 'w', encoding='utf-8', newline='\n') as handle:
            for line in lines:
                path = line.strip()
                if path and not path.startswith('#'):
                    line = forward(path) or path
                handle.write(line + '\n')
    return 0


def main():
    parser = argparse.ArgumentParser(add_help=True)
    parser.add_argument('--plan', metavar='OUT')
    parser.add_argument('--move', action='store_true')
    parser.add_argument('--rewrite', action='store_true')
    parser.add_argument('--zip', nargs=2, metavar=('IN', 'OUT'))
    parser.add_argument('--deletions', nargs=2, metavar=('IN', 'OUT'))
    parser.add_argument('--tree', metavar='DIR',
                        help='the tree, where this file is not in it')
    options = parser.parse_args()
    if options.tree:
        global TREE
        TREE = os.path.abspath(options.tree)
    if options.plan:
        return plan(options.plan)
    if options.move:
        return move()
    if options.rewrite:
        return rewrite_tree()
    if options.zip:
        return map_zip(options.zip[0], options.zip[1], options.deletions)
    parser.print_usage(sys.stderr)
    return 2


if __name__ == '__main__':
    sys.exit(main())
