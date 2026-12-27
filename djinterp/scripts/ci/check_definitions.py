#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                             check_definitions.py
#
# Every C function a header declares has a definition in the tree. A program
# that calls one without compiles and does not link, and nothing in the tree's
# own build shows it where the tree does not call it either.
#   It reads the headers check_c_linkage.py reads, by its parser, and lists each
# function declared at file scope that no source under src/, and no header,
# defines. Which build a source is in is not asked: a source for one platform,
# or for a library not every build has, defines what it defines.
#   A header may say in its banner that it is a preview, with a paragraph that
# starts "A preview:", which takes its functions out: they are declared ahead of
# their definitions, and it says so.
#   A C++ source is read for one thing: the functions it defines behind an
# extern "C" of their own, as one that puts C++ behind a C header has. The rest
# of C++ is not read. A class's members need a compiler to tell which are
# defined; the headers whose are not say "A preview:" too.
#   A function a header declares out of the stable set, as the ruling of
# 2026.12.22 marks them where they stand, is declared ahead of its definition
# too. --known holds a run to that list: each line names a header and one such
# function; a function on it may be undefined; one defined since is reported,
# so that its line can go.
#
#   usage:   python3 scripts/ci/check_definitions.py [options] [PATH...]
#   options: --tree DIR    the tree (default: the one this script is in)
#            --known FILE  the functions allowed undefined for now
#   PATH     headers to read in place of all of them.
#   exit:    0 when every function is defined, its header is a preview, or it
#            is on the known list; 1 when one is not
#
#
# path:      /scripts/ci/check_definitions.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.26
#*******************************************************************************
import argparse
import importlib.util
import os
import re
import sys

PREVIEW = re.compile(r'^\*\s+A preview:', re.M)


def load_linkage():
    """scripts/ci/check_c_linkage.py, loaded by path."""
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location(
        'check_c_linkage', os.path.join(here, 'check_c_linkage.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


LINKAGE = load_linkage()


def statements(text):
    """Each statement at file scope with what ends it: ';' for a declaration,
    '{' for a definition. A namespace and an extern "C" block are file scope."""
    depth = 0            # braces open inside a body
    scopes = 0           # braces open around file scope
    statement = []
    for word, number in LINKAGE.tokens(text):
        if depth:
            depth += {'{': 1, '}': -1}.get(word, 0)
            if not depth and '(' in [w for w, _ in statement]:
                statement = []
        elif word == '{':
            words = [w for w, _ in statement]
            if words == ['D_EXTERN_C'] or 'namespace' in words:
                scopes += 1
                statement = []
            else:
                yield statement, word
                depth = 1
        elif word == '}':
            scopes -= 1
            statement = []
        elif word == ';':
            yield statement, word
            statement = []
        elif word in ('D_EXTERN_C_BEGIN', 'D_EXTERN_C_END') or (
                word.startswith('NS_') and word.isupper()):
            statement = []
        else:
            statement.append((word, number))


def read(path):
    """A file's text."""
    with open(path, encoding='utf-8') as handle:
        return handle.read()


def without_macros(statement):
    """A definition without the macros and attributes ahead of it, an export's
    among them: what follows the last of them that takes arguments."""
    depth = start = 0
    called = None
    for place, (word, _) in enumerate(statement):
        if word == '(':
            if not depth and place:
                called = statement[place - 1][0]
            depth += 1
        elif word == ')':
            depth -= 1
            if not depth and called and (called.isupper() or
                                         called == '__attribute__'):
                start = place + 1
    return statement[start:]


def names(text, end):
    """The functions a file's statements that end so name: (line, name)."""
    for statement, how in statements(text):
        if how == end:
            if how == '{':
                statement = without_macros(statement)
            name = LINKAGE.function_of(statement)
            if name and name != '_Static_assert':
                yield statement[0][1], name


def linked(text):
    """The functions a C++ source defines, each behind an extern "C"."""
    for statement, how in statements(text):
        if how == '{' and statement and statement[0][0] == 'D_EXTERN_C':
            name = LINKAGE.function_of(without_macros(statement))
            if name:
                yield name


def defined(tree):
    """Every function a C source or a C header of the tree defines, and those
    a C++ source defines with C's linkage."""
    found = set()
    for top in ('src', 'inc'):
        for folder, folders, files in os.walk(os.path.join(tree, top)):
            folders.sort()
            for name in files:
                if name.endswith('.c') or (top == 'inc' and
                                           name.endswith('.h')):
                    text = read(os.path.join(folder, name))
                    found.update(name for _, name in names(text, '{'))
                elif top == 'src' and name.endswith('.cpp'):
                    found.update(linked(read(os.path.join(folder, name))))
    return found


def read_known(path):
    """The known list's pairs: a header's path and a function it declares."""
    found = set()
    with open(path, encoding='utf-8') as handle:
        for line in handle:
            line = line.rstrip('\r\n')
            if not line or line.startswith('#'):
                continue
            fields = line.split('\t')
            found.add((fields[0], fields[1]))
    return found


def main():
    """Reads the headers and prints what no source defines."""
    parser = argparse.ArgumentParser(description='definitions of C functions')
    parser.add_argument('--tree', default=LINKAGE.TREE)
    parser.add_argument('--known')
    parser.add_argument('paths', nargs='*')
    options = parser.parse_args()
    paths = options.paths or list(LINKAGE.headers(options.tree))
    known = defined(options.tree)
    allowed = read_known(options.known) if options.known else set()
    count = declared = previews = wrong = listed = 0
    seen = set()
    for path in paths:
        text = read(path)
        if PREVIEW.search(text.split('*/')[0]):
            previews += 1
            continue
        found = list(names(text, ';'))
        rel = os.path.relpath(path, options.tree).replace(os.sep, '/')
        missing = [item for item in found if item[1] not in known]
        for _, name in found:
            seen.add((rel, name))
        held = [item for item in missing if (rel, item[1]) in allowed]
        missing = [item for item in missing if (rel, item[1]) not in allowed]
        listed += len(held)
        declared += len(found)
        count += len(missing)
        wrong += bool(missing)
        for number, name in missing:
            print('%s:%d: %s() is declared and defined nowhere' % (
                rel, number, name))
    for rel, name in sorted(allowed):
        if (rel, name) in seen and name in known:
            print('%s: %s() is defined now: its line can go' % (rel, name))
    print('check_definitions: %d headers, %d functions, %d without a '
          'definition in %d; %d previews left out; %d on the known list'
          % (len(paths), declared, count, wrong, previews, listed))
    return 1 if count else 0


if __name__ == '__main__':
    sys.exit(main())
