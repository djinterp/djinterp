#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                    tree_rules.py
#
# What the checks beside this file have to know of the tree they check and of
# no other: its name, its folders and its version's header; how a file's place
# gives its banner's tag and its include guard; for the ladder, its units and
# their groups, the folders a compile looks in, and the knobs of its strict
# rung; and what one program cannot hold beside the rest.
#   check_style.py, blank_lines.py, bool_operators.py, include_summaries.py,
# toc_symbols.py, ladder.py, check_one_program.py, check_hyphens.py,
# check_lane_names.py, check_version.py and check_file_kinds.py load it from
# their own folder, and know nothing of the tree themselves. re_std's
# repository, which was a part of this one, holds the same files byte for byte,
# and a tree_rules.py of its own: a rule of the guides is changed in one of the
# two and copied, and both stay under one style.
#
#
# path:      /scripts/ci/tree_rules.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************
import os
import re

# =============================================================================
# 1.  THE TREE
# =============================================================================

# the first word of a banner's title, and of what a check calls its lists
NAME = 'djinterp'
# the folders a whole run of the style reads: every one that holds C or C++
ROOTS = ('build', 'inc', 'res', 'scripts', 'src', 'tests')
# the library's headers, which owe a user more than a test's header does
HEADERS = 'inc'
# where the rules on empty lines, operators and contents lists hold
CODE = ('inc', 'src', 'tests', 'build/cmake/config/testing')
# the tests: a file under tests/, or a runner
TESTS = ('tests/', 'build/cmake/config/testing/')
# the framework's roots, whose includes say so
ROOT_HEADERS = ('djinterp.h', 'djinterp.hpp')
# the pair a header's variadic macros stand between
QUIET = ('D_ENV_PP_VARIADIC_QUIET_BEGIN', 'D_ENV_PP_VARIADIC_QUIET_END')
# an options type's name, and a knob's, as the guides have the tree name them
OPTIONS_TYPE = r'dj_\w*_options(?:_(?:flt|dbl|ldbl))?|D\w*Options'
KNOB = r'\bD_CFG_\w+|\bRE_STD_CFG_\w+'
EXTENSIONS = ('.h', '.hpp', '.c', '.cpp', '.inl', '.tpp')
# the header that states the version, and what its macros' names begin with
VERSION = ('inc/djinterp/c/dversion.h', 'D_VERSION')
# folders whose every file is a test's data: dawk's checker and fixer read
# them, and compare what they print, lines and columns, byte for byte
DATA_ROOTS = ('tests/dawk/',)


def is_umbrella(path):
    """Whether a path is one of re_std's headers with no extension, each of
    which stands in for the standard's header of its name."""
    return (path.startswith('inc/re_std/') and
            '.' not in os.path.basename(path))


def is_code(path):
    """Whether a path is a file the style is checked in."""
    return path.endswith(EXTENSIONS)


def is_header(path):
    """Whether a path is a header."""
    return path.endswith(('.h', '.hpp'))


# =============================================================================
# 2.  BANNERS AND GUARDS
# =============================================================================

# A tag: [<module>], the first folder under the c or cpp folder without
# modules/ or core/, util/ as utility, or, in a nested module's folder, the
# nested module (rulings 51 and 52: a folder below modules/ declared by its
# manifest under build/cmake/djinterp/modules/, [net.http.http3]); env, tools/
# (every tool, and inc/ui) and config/'s own files their own module; a file
# directly in a language folder, the framework's root among them, [core], and
# re_std [re_std]; tests and runners as their subject's path.
#   A guard, with every segment kept: djinterp's headers, DJINTERP_, then C_
# for the C tree and nothing for the C++ tree, CONFIG_ and C_ or CPP_ for
# config/, the folders without modules/, the stem, _H or _HPP; the roots
# DJINTERP and DJINTERP_CPP; re_std's, RE_STD_, C_ for its C tree, its path
# with the extension; inc/ui's, DJINTERP_UI_ and its path (ruled 2026.11.17).
#   A file in a module's folder (modules/<module>/c/, cpp/, env/ or config/,
# under each root, since the module move of 2026.12.03) derives its tag and
# its guard from the place it had before the move (c/modules/<module>/,
# env/<module>/, ...), so that neither changed: [net], DJINTERP_C_NET_HTTP_H.
_NESTED = {}


def declared_modules(tree):
    """The nested modules the tree declares (rulings 51 and 52): one
    manifest each under build/cmake/djinterp/modules/, named by its path
    (net/http/http3.cmake declares net.http.http3)."""
    if tree not in _NESTED:
        names = set()
        root = os.path.join(tree, 'build', 'cmake', 'djinterp', 'modules')
        for folder, _, files in os.walk(root):
            for name in files:
                if name.endswith('.cmake'):
                    path = os.path.relpath(os.path.join(folder, name), root)
                    names.add(path[:-len('.cmake')].replace(os.sep, '.'))
        _NESTED[tree] = names
    return _NESTED[tree]


def nested_module(tree, parts):
    """The deepest declared module a folder below modules/ lies in, its
    parts the folders from its top-level module down; the top-level
    module where none is declared."""
    name = parts[0]
    declared = declared_modules(tree)
    for part in parts[1:4]:
        if name + '.' + part not in declared:
            break
        name += '.' + part
    return name


# the module move (2026.12.03): a module's folder under each root, now and
# before it, so that a moved file derives the tag and guard it had
_MODULE_ROOTS = ('inc/djinterp', 'src/djinterp', 'tests/djinterp',
                 'docs/djinterp', 'build/cmake/config/testing/djinterp')
_MODULE_FORMS = (('modules/%s/c/', 'c/modules/%s/'),
                 ('modules/%s/cpp/', 'cpp/modules/%s/'),
                 ('modules/%s/config/c/', 'config/c/modules/%s/'),
                 ('modules/%s/config/cpp/', 'config/cpp/modules/%s/'),
                 ('modules/%s/config/env/', 'config/env/%s/'),
                 ('modules/%s/env/', 'env/%s/'))
_DEFAULTS = ('inc/djinterp/modules/test/config/cpp/defaults/',
             'inc/djinterp/config/cpp/defaults/test/')


def unmoved(path):
    """A path in a module's folder as it was before the module move, and
    any other path as it is."""
    if path.startswith(_DEFAULTS[0]):
        return _DEFAULTS[1] + path[len(_DEFAULTS[0]):]
    for root in _MODULE_ROOTS:
        head = root + '/modules/'
        if not path.startswith(head):
            continue
        module = path[len(head):].split('/', 1)[0]
        for now, then in _MODULE_FORMS:
            now = root + '/' + now % module
            if path.startswith(now):
                return root + '/' + then % module + path[len(now):]
    return path


def path_guard(path):
    """The include guard a header's path derives with every segment kept, or
    None where the path is outside the trees the guides cover."""
    parts = unmoved(path).split('/')
    stem, extension = os.path.splitext(parts[-1])

    if parts[:2] == ['inc', 're_std']:
        folders = parts[2:-1]
        out = ['RE_STD']
        if folders and folders[0] in ('c', 'cpp'):
            if folders[0] == 'c':
                out.append('C')
            folders = folders[1:]
        guard = '_'.join(out + folders + [parts[-1]])
        return re.sub(r'[^A-Za-z0-9]+', '_', guard).upper()
    if parts[:2] == ['inc', 'ui']:
        # the tools' interface tree (ruled 2026.11.17): DJINTERP_UI_, then
        # its path, as a tool's own headers under inc/djinterp/tools/ are
        guard = '_'.join(['DJINTERP'] + parts[1:-1] +
                         [stem, extension[1:]])
        return re.sub(r'[^A-Za-z0-9]+', '_', guard).upper()
    if parts[:2] != ['inc', 'djinterp']:
        return None
    if parts[2:] == ['c', 'djinterp.h']:
        return 'DJINTERP'
    if parts[2:] == ['cpp', 'djinterp.hpp']:
        return 'DJINTERP_CPP'

    folders = parts[2:-1]
    out = ['DJINTERP']
    if folders and folders[0] == 'config':
        out.append('CONFIG')
        folders = folders[1:]
    if folders and folders[0] in ('c', 'cpp'):
        if folders[0] == 'c' or out[-1] == 'CONFIG':
            out.append(folders[0].upper())
        folders = folders[1:]
        # the structural folder right under a language tree adds nothing
        if folders and folders[0] in ('modules', 'core'):
            folders = folders[1:]
    suffix = extension[1:].upper()
    guard = '_'.join(out + folders + [stem, suffix])
    return re.sub(r'[^A-Za-z0-9]+', '_', guard).upper()


def derive_tag(tree, path):
    """The banner tag a file's path derives (ruled 2026.11.17; decision 102
    of 2026.12.11 dropped its language), or None where the path is outside
    the folders the rule covers."""
    parts = unmoved(path).split('/')
    if not is_code(path):
        return None
    folders = parts[:-1]
    if folders[:4] == ['build', 'cmake', 'config', 'testing']:
        folders = folders[4:]
    elif folders[:1] in (['inc'], ['src'], ['tests']):
        folders = folders[1:]
    else:
        return None
    # tests outside djinterp/ that mirror a subject's path
    if folders[:1] in (['unintegrated'], ['bench']):
        folders = folders[1:]
    if not folders:
        return None
    top = folders[0]
    if top == 're_std':
        return '[re_std]'
    if top in ('ui', 'dawk'):
        return '[tools]'
    if top == 'parse':
        return '[parse]'
    if top == 'util':
        return '[utility]'
    if top == 'djinterp':
        folders = folders[1:]
    elif top not in ('c', 'cpp'):
        return None
    if not folders:
        return '[core]'
    if folders[0] == 'config':
        folders = folders[1:]
        if not folders or folders[0] not in ('c', 'cpp', 'env', 'tools'):
            return '[config]'
    if folders[0] == 'tools':
        return '[tools]'
    if folders[0] == 'env':
        return '[env]'
    if folders[0] not in ('c', 'cpp'):
        return None
    rest = folders[1:]
    below_modules = rest[:1] == ['modules']
    while rest and rest[0] in ('modules', 'core'):
        rest = rest[1:]
    if not rest:
        return '[core]'
    module = 'utility' if rest[0] == 'util' else rest[0]
    if below_modules:
        module = nested_module(tree, rest)
    return '[%s]' % module


# =============================================================================
# 3.  THE LADDER
# =============================================================================

# the groups of units, all of them run unless a run names some
GROUPS = ('c', 'cpp', 'env', 'config', 're_std', 'tools')
# each unit is compiled plain and as a test build compiles it
MODES = ('plain', 'testing')
TESTING = ['-DD_TESTING=1']
# the knobs that hold C++98 to the standard, for the strict rung
STRICT = ['-DD_CFG_ENV_ISO_STRICT=1', '-DRE_STD_CFG_ISO_STRICT=1']
# generated tables, and the wasm module's small C library: a wasm32 build's
# system headers and their sources, compiled for wasm32 alone
NO_UNITS = re.compile(r'/c/util/macro/\w*\d+\.h$|'
                      r'^(?:inc|src)/djinterp/modules/wasm/c/libc/')


def include_folders(tree):
    """The folders a unit's compile looks in."""
    return [os.path.join(tree, 'inc')]


def module_files(tree, walk, root, kind, extensions):
    """The files of every module's folder of one kind (c, cpp, env or
    config) under a root (inc or src): modules/<module>/<kind>/, since the
    module move of 2026.12.03."""
    found = []
    top = os.path.join(tree, root, 'djinterp', 'modules')
    if os.path.isdir(top):
        for module in sorted(os.listdir(top)):
            if os.path.isdir(os.path.join(top, module, kind)):
                found += walk('%s/djinterp/modules/%s/%s' % (root, module,
                                                             kind),
                              extensions)
    return found


def units(tree, walk, groups):
    """Every unit of the groups named, as (group, language, path); a C
    header comes twice. walk(folder, extensions) gives a folder's files."""
    out = []

    def files(root, kind, extensions):
        return module_files(tree, walk, root, kind, extensions)

    if 'c' in groups:
        for path in (walk('inc/djinterp/c', ('.h',)) +
                     walk('src/djinterp/c', ('.c', '.h')) +
                     files('inc', 'c', ('.h',)) +
                     files('src', 'c', ('.c', '.h'))):
            out.append(('c', 'c', path))
            if path.startswith('inc/') and path.endswith('.h'):
                out.append(('c', 'cpp', path))
    if 'cpp' in groups:
        for path in (walk('inc/djinterp/cpp', ('.hpp',)) +
                     walk('src/djinterp/cpp', ('.cpp', '.hpp')) +
                     files('inc', 'cpp', ('.hpp',)) +
                     files('src', 'cpp', ('.cpp', '.hpp'))):
            out.append(('cpp', 'cpp', path))
    if 'tools' in groups:
        for path in (walk('inc/djinterp/tools', ('.h', '.hpp')) +
                     walk('src/djinterp/tools', ('.c', '.h', '.cpp', '.hpp'))):
            language = 'c' if path.endswith(('.c', '.h')) else 'cpp'
            out.append(('tools', language, path))
            if path.startswith('inc/') and path.endswith('.h'):
                out.append(('tools', 'cpp', path))
    for group, top in (('env', 'inc/djinterp/env'),
                       ('config', 'inc/djinterp/config'),
                       ('re_std', 'inc/re_std')):
        if group in groups:
            mine = (files('inc', group, ('.h', '.hpp'))
                    if group != 're_std' else [])
            for path in walk(top, ('.h',)) + [p for p in mine
                                              if p.endswith('.h')]:
                out.append((group, 'c', path))
                out.append((group, 'cpp', path))
            for path in walk(top, ('.hpp',)) + [p for p in mine
                                                if p.endswith('.hpp')]:
                out.append((group, 'cpp', path))

    return out


def module_of(path):
    """The module a unit belongs to, for the ladder's summary."""
    parts = path.split('/')
    if parts[0] == 'inc' and parts[1] == 're_std':
        return 're_std'
    if len(parts) > 4 and parts[2] == 'tools':
        return 'tools/' + parts[3]
    if len(parts) > 5 and parts[2] == 'modules':
        return parts[4] + '/' + parts[3]
    if len(parts) > 3 and parts[2] in ('c', 'cpp'):
        if parts[3] == 'modules' and len(parts) > 5:
            return parts[2] + '/' + parts[4]
        if len(parts) > 4:
            return parts[2] + '/' + parts[3]
        return parts[2] + '/(root)'
    return parts[2] if len(parts) > 3 else path


# =============================================================================
# 4.  ONE PROGRAM
# =============================================================================

# the libraries under the headers' folder that one program holds together
LIBRARIES = ('djinterp', 're_std')
# what is not meant to be there with the rest: the programs' own headers, the
# configuration, which each header brings itself, DTest's doubles of two
# facades, and the wasm module's C library, which stands in for the platform's
NOT_TOGETHER = ('/djinterp/tools/', '/djinterp/config/', '/pack_facade/',
                '/modules/wasm/c/libc/')
