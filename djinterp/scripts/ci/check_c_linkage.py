#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                               check_c_linkage.py
#
# Every C function a header declares has C linkage. A C++ program that includes
# a C header asks the linker for the name the header gives it: outside
# extern "C" that is the C++ name, which no C object has, so the program
# compiles and does not link. Nothing in the C build shows it.
#   It reads each .h under inc/ but re_std's and the programs' own under
# inc/djinterp/tools/, and lists each function declared at file scope that
# stands neither between D_EXTERN_C_BEGIN and D_EXTERN_C_END (or in an
# extern "C" block) nor behind D_EXTERN_C. A function the header defines, an
# inline or a static one, one whose error attribute stops the build, a typedef
# and a macro's use are none of its business: the linker is never asked for
# them. Nor is one inside a namespace, which is C++'s own.
#
#   usage:   python3 scripts/ci/check_c_linkage.py [--tree DIR] [PATH...]
#   options: --tree DIR   the tree (default: the one this script is in)
#   PATH     headers to read in place of all of them.
#   exit:    0 when every declaration has C linkage; 1 when one does not
#
#
# path:      /scripts/ci/check_c_linkage.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************
import argparse
import os
import re
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
# a comment, a string or a character, whichever comes first
SKIPPED = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"|'
                     r"'(?:[^'\\\n]|\\.)*'", re.S)
OPENS_C = re.compile(r'extern\s*"C"')
TOKEN = re.compile(r'[A-Za-z_]\w*|\S')
# a declaration that starts with one of these never reaches the linker
LOCAL = re.compile(r'(typedef|static|using|template|friend|inline|D_STATIC|'
                   r'D_(\w+_)?INLINE|D_(\w+_)?CONSTEXPR(_CPP\d+)?|'
                   r'D_CONSTEXPR_REQ)$')


def blank(match):
    """What a comment or a literal leaves: its lines, and a string's mark."""
    text = match.group(0)
    if text[0] == '/':
        return ' ' + '\n' * text.count('\n')
    return '""'


def tokens(text):
    """The header's tokens and their lines, its comments, literals and
    directives left out, and extern "C" as one token."""
    text = OPENS_C.sub('D_EXTERN_C', text)
    text = SKIPPED.sub(blank, text)
    lines = text.split('\n')
    continued = False
    for number, line in enumerate(lines, 1):
        directive = continued or line.lstrip().startswith('#')
        continued = directive and line.rstrip().endswith('\\')
        if directive:
            continue
        for match in TOKEN.finditer(line):
            yield match.group(0), number


def function_of(statement):
    """The function a statement at file scope declares, or None."""
    words = [word for word, _ in statement]
    if '(' not in words or any(LOCAL.match(word) for word in words):
        return None
    # a function that is there to be refused has no object
    if '__attribute__' in words and 'error' in words:
        return None
    place = words.index('(')
    if place < 2 or not re.match(r'[A-Za-z_]\w*$', words[place - 1]):
        return None
    # an attribute's parentheses, or a macro used as a statement
    name = words[place - 1]
    if name.isupper() or name.startswith('__'):
        return None
    # an initializer's call is not a declaration
    if '=' in words[:place]:
        return None
    return name


def unlinked(text):
    """Each function a header declares without C linkage: (line, name)."""
    found = []
    scopes = []          # what each open brace is: 'C', 'namespace' or 'body'
    statement = []
    linked = False       # between the pair
    for word, number in tokens(text):
        if word == 'D_EXTERN_C_BEGIN':
            linked, statement = True, []
        elif word == 'D_EXTERN_C_END':
            linked, statement = False, []
        elif word == '{':
            words = [w for w, _ in statement]
            if words == ['D_EXTERN_C']:
                scopes.append('C')
                statement = []
            elif 'namespace' in words or any(w.startswith('NS_')
                                             for w in words):
                scopes.append('namespace')
                statement = []
            else:
                scopes.append('body')
        elif word == '}':
            kind = scopes.pop() if scopes else 'body'
            if kind != 'body' or 'body' not in scopes:
                # a body ends its definition, unless a declarator follows it
                words = [w for w, _ in statement]
                if kind != 'body' or '(' in words:
                    statement = []
        elif 'body' in scopes:
            continue
        elif word == ';':
            name = function_of(statement)
            words = [w for w, _ in statement]
            if (name and not linked and 'D_EXTERN_C' not in words and
                    'C' not in scopes and 'namespace' not in scopes):
                found.append((statement[0][1], name))
            statement = []
        elif word.startswith('NS_') and word.isupper():
            # the root's namespace macros open and close without a brace
            if word == 'NS_END':
                if 'namespace' in scopes:
                    scopes.pop()
            else:
                scopes.append('namespace')
            statement = []
        else:
            statement.append((word, number))
    return found


def headers(tree):
    """Every .h under inc/ but re_std's, which has no object files, and the
    programs' own."""
    root = os.path.join(tree, 'inc')
    left_out = (os.path.join(root, 're_std'),
                os.path.join(root, 'djinterp', 'tools'))
    for folder, folders, files in os.walk(root):
        folders[:] = sorted(name for name in folders
                            if os.path.join(folder, name) not in left_out)
        for name in sorted(files):
            if name.endswith('.h'):
                yield os.path.join(folder, name)


def main():
    """Reads the headers and prints what is wrong with them."""
    parser = argparse.ArgumentParser(description='C linkage of C headers')
    parser.add_argument('--tree', default=TREE)
    parser.add_argument('paths', nargs='*')
    options = parser.parse_args()
    paths = options.paths or list(headers(options.tree))
    count = wrong = 0
    for path in paths:
        with open(path, encoding='utf-8') as handle:
            found = unlinked(handle.read())
        wrong += bool(found)
        count += len(found)
        for number, name in found:
            print('%s:%d: %s() is declared without C linkage' % (
                os.path.relpath(path, options.tree).replace(os.sep, '/'),
                number, name))
    print('check_c_linkage: %d headers, %d functions without C linkage in %d'
          % (len(paths), count, wrong))
    return 1 if count else 0


if __name__ == '__main__':
    sys.exit(main())
