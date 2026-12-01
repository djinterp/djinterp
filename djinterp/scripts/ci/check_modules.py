#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                 check_modules.py
#
# The nested modules' manifests (rulings 51 and 52 of 2026.11.18; where they
# live, 85, built as recommended on 2026.11.30): each file under
# build/cmake/djinterp/modules/ is one module's manifest, holding one call,
# djinterp_module(<name> ...), as build/cmake/djinterp/manifest.cmake
# describes. This holds every manifest to the rules the configure holds it
# to, so that a push learns of a broken one before a build does:
#   - every file in the folder is a manifest (.cmake), and holds one call
#     and nothing else but comments;
#   - its name is its path, its parts joined by dots (net/http/http3.cmake
#     declares net.http.http3), each part lower case, 2 to 4 parts deep;
#     the first part a module under c/modules/ or cpp/modules/;
#   - PARENT is the name without its last part, and a nested parent is
#     declared too; TIER is stable or preview;
#   - LIBRARY comes with API, and only for a module that REQUIRES an outside
#     library (ruling 52); no two manifests name one library;
#   - DEPENDS names modules, top-level, core or declared;
#   - one of its folders (c/modules/<path> or cpp/modules/<path>) is in
#     inc/, src/, tests/ or the testing tree, and its CONFIG and DOC, where
#     given, are in the tree;
#   - KNOBS, where given, is a prefix D_CFG_..._, and NAMESPACE is in
#     djinterp::.
#   With no manifest, there is nothing to check, and it passes.
#
#   usage:   python3 scripts/ci/check_modules.py [--tree DIR]
#   exit:    0 when every manifest keeps the rules; 1 when one does not;
#            2 when the run could not start
#
#
# path:      /scripts/ci/check_modules.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
#                                                            revised: 2026.11.30
#*******************************************************************************
import argparse
import os
import re
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
MANIFESTS = 'build/cmake/djinterp/modules'
SINGLE = ('PARENT', 'TIER', 'LIBRARY', 'API', 'KNOBS', 'CONFIG', 'NAMESPACE',
          'DOC')
MULTIPLE = ('DEPENDS', 'REQUIRES')
NAME = re.compile(r'^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)+$')
TOKEN = re.compile(r'"((?:[^"\\]|\\.)*)"|([()])|([^\s()"#]+)|(#[^\n]*)')


def tokens(text):
    """A CMake file's words, parentheses and quoted arguments, comments
    left out."""
    found = []
    for match in TOKEN.finditer(text):
        quoted, paren, word, comment = match.groups()
        if comment is not None:
            continue
        if quoted is not None:
            found.append(('word', quoted))
        elif paren is not None:
            found.append((paren, paren))
        else:
            found.append(('word', word))
    return found


def parse(text):
    """The one call a manifest holds: (name, {field: [values]}), or a
    problem's description."""
    words = tokens(text)
    if (len(words) < 3 or words[0] != ('word', 'djinterp_module') or
            words[1][0] != '(' or words[-1][0] != ')'):
        return 'it does not hold one djinterp_module(...) call alone'
    inner = words[2:-1]
    if any(kind != 'word' for kind, _ in inner):
        return 'its call holds a parenthesis'
    if not inner:
        return 'its call names no module'
    name = inner[0][1]
    fields = {}
    current = None
    unknown = []
    for _, word in inner[1:]:
        if word in SINGLE or word in MULTIPLE:
            if word in fields:
                return 'it gives %s twice' % word
            current = word
            fields[word] = []
        elif current is None:
            unknown.append(word)
        else:
            fields[current].append(word)
            # a field of one value takes the word after it, as CMake's
            # cmake_parse_arguments does
            if current in SINGLE:
                current = None
    if unknown:
        return 'fields it does not know: %s' % ' '.join(unknown)
    for field in SINGLE:
        if field in fields and len(fields[field]) != 1:
            return '%s takes one value' % field
    return name, fields


def is_top(tree, name):
    """Whether name is a module under c/modules/ or cpp/modules/."""
    return any(os.path.isdir(os.path.join(tree, 'inc', 'djinterp', language,
                                          'modules', name))
               for language in ('c', 'cpp'))


def is_core(tree, name):
    """Whether name is a core module, a folder of c/ or cpp/."""
    return any(os.path.isdir(os.path.join(tree, 'inc', 'djinterp', language,
                                          name))
               for language in ('c', 'cpp'))


def folders(tree, name):
    """The module's folders that are in one of the trees."""
    path = name.replace('.', '/')
    roots = ('inc/djinterp', 'src/djinterp', 'tests/djinterp',
             'build/cmake/config/testing/djinterp', 'docs/djinterp')
    found = []
    for language in ('c', 'cpp'):
        folder = '%s/modules/%s' % (language, path)
        if any(os.path.isdir(os.path.join(tree, root, folder))
               for root in roots):
            found.append(folder)
    return found


def check(tree):
    """Every manifest's problems, as (path, problem); and how many
    manifests there are."""
    root = os.path.join(tree, MANIFESTS)
    problems = []
    declared = {}
    for folder, _, files in os.walk(root):
        for file_name in sorted(files):
            full = os.path.join(folder, file_name)
            rel = os.path.relpath(full, tree).replace(os.sep, '/')
            if not file_name.endswith('.cmake'):
                problems.append((rel, 'not a manifest: the folder holds '
                                      'manifests (.cmake) alone'))
                continue
            with open(full, encoding='utf-8', errors='replace') as handle:
                parsed = parse(handle.read())
            if isinstance(parsed, str):
                problems.append((rel, parsed))
                continue
            stem = os.path.relpath(full, root)[:-len('.cmake')]
            declared[stem.replace(os.sep, '.')] = (rel, parsed)

    libraries = {}
    for expected, (rel, (name, fields)) in sorted(declared.items()):
        def problem(text):
            problems.append((rel, text))

        if name != expected:
            problem('it declares %s; its path names %s' % (name, expected))
            continue
        if not NAME.match(name):
            problem('%s is not a nested module\'s name (lower-case parts '
                    'joined by dots)' % name)
            continue
        parts = name.split('.')
        if len(parts) > 4:
            problem('%s is %d deep; a module nests to depth 4' %
                    (name, len(parts)))
        if not is_top(tree, parts[0]):
            problem('%s is not a module under c/modules/ or cpp/modules/' %
                    parts[0])
        parent = '.'.join(parts[:-1])
        given = fields.get('PARENT', [''])[0]
        if given != parent:
            problem('its PARENT is "%s"; %s\'s parent is %s' %
                    (given, name, parent))
        elif '.' in parent and parent not in declared:
            problem('its parent %s is not declared' % parent)
        tier = fields.get('TIER', [''])[0]
        if tier not in ('stable', 'preview'):
            problem('its TIER is "%s", not stable or preview' % tier)

        library = fields.get('LIBRARY', [None])[0]
        api = fields.get('API', [None])[0]
        if library and not api:
            problem('a LIBRARY needs its API name')
        if api and not library:
            problem('an API name without a LIBRARY')
        if library and not fields.get('REQUIRES'):
            problem('a library of its own is for a module that REQUIRES '
                    'what its parent doesn\'t (ruling 52)')
        if library and not library.startswith('djinterp_'):
            problem('its LIBRARY %s does not begin djinterp_' % library)
        if api and not re.match(r'^[A-Z][A-Z0-9_]*$', api):
            problem('its API %s is not an upper-case name' % api)
        if library:
            if library in libraries:
                problem('its LIBRARY %s is %s\'s too' %
                        (library, libraries[library]))
            libraries[library] = name

        for module in fields.get('DEPENDS', []):
            if not (is_top(tree, module) or is_core(tree, module) or
                    module in declared):
                problem('it DEPENDS on %s, which is neither a module nor '
                        'declared' % module)
        if not folders(tree, name):
            path = name.replace('.', '/')
            problem('%s has no folder: none of c/modules/%s or '
                    'cpp/modules/%s is under inc/, src/, tests/ or the '
                    'testing tree' % (name, path, path))
        for field in ('CONFIG', 'DOC'):
            for value in fields.get(field, []):
                if not os.path.isfile(os.path.join(tree, value)):
                    problem('its %s %s is not in the tree' % (field, value))
        for value in fields.get('KNOBS', []):
            if not re.match(r'^D_CFG_[A-Z0-9_]*_$', value):
                problem('its KNOBS %s is not a prefix D_CFG_..._' % value)
        for value in fields.get('NAMESPACE', []):
            if not re.match(r'^djinterp(::[a-z][a-z0-9_]*)+$', value):
                problem('its NAMESPACE %s is not in djinterp::' % value)
    return problems, len(declared)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--tree')
    options = parser.parse_args()
    tree = os.path.abspath(options.tree) if options.tree else TREE
    if not os.path.isdir(os.path.join(tree, 'build', 'cmake')):
        print('check_modules.py: %s holds no build/cmake/' % tree,
              file=sys.stderr)
        return 2
    problems, count = check(tree)
    for rel, text in problems:
        print('FAIL %s: %s' % (rel, text))
    print('check_modules: %d manifests, %d problems' % (count,
                                                        len(problems)))
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
