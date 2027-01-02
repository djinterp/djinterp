#!/usr/bin/env python3
# =============================================================================
# djinterp [test]  -  scripts/dtest/dtest_mocks.py
#
#   Writes mock classes (modules/test/cpp/test_mock.hpp) of the interfaces a
# C++ header declares, read by libclang: for each class named (--class), or
# each class with a virtual method the header defines when none is,
# NAME_mocks.hpp holds a class of the prefix and its name, MockX, derived
# from it in its namespace, its constructors inherited, and a
# D_TEST_MOCK_METHOD of each virtual method it has or inherits, its result's
# and parameters' types as the header spells them, its specs (const,
# noexcept) and override. CMake's dtest_mocks (build/cmake/djinterp/
# dtest_mocks.cmake) runs it as a test program builds.
#   A type with a comma in it is given an alias in the mock class first, as
# the macro takes a type whole. Left out, and said so: a method that is
# final, a variadic one, one of more than ten parameters, one with a ref
# qualifier, and a class that is final or held by a class. A pure method
# left out, variadic or past ten parameters, is overridden by a stub that
# fails a call of it, so the mock class can still be made.
#   libclang is the clang package's Python bindings (clang.cindex) and the
# library they load: --libclang names the library, else $DTEST_LIBCLANG,
# else where the bindings find one, else the usual places. A library that
# comes without a compiler's own headers, as PyPI's libclang does, is given
# those of a Clang or a GCC that is installed. Where the bindings, a library
# or such headers are missing the script says so, writes nothing and ends
# with 3, which the helper reads to leave the mocks out.
#
#   usage:   python3 scripts/dtest/dtest_mocks.py [options] HEADER
#   options: --out-dir=DIR    where the file goes (default: the current
#                             folder)
#            --name=NAME      its name's stem (default: the header's)
#            --class=NAME     mock this class, by its name or its qualified
#                             name; with none named, each class with a
#                             virtual method the header defines
#            --prefix=TEXT    the mock class's name before the class's
#                             (default: Mock)
#            --include=TEXT   how the file includes the header, as #include
#                             takes it; default its path
#            --std=STD        the language libclang reads (default: c++17)
#            -I DIR, -D NAME[=VALUE], -U NAME, --cflag=FLAG
#                             for libclang, as the program's sources take
#                             them
#            --libclang=PATH  the library libclang's bindings load
#            --check          write nothing: end with 0 where libclang can
#                             be loaded, 3 where it cannot
#            --list           write nothing: name each class it would mock
#                             and each method, a line each
#   exit:    0; 1 for a header libclang cannot read, or a class named that
#            it does not define or cannot mock; 2 for a bad argument; 3 for
#            no libclang.
#
#
# requires:  Python 3.8 <--> 3.14, and libclang's bindings
# path:      /scripts/dtest/dtest_mocks.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
#                                                            revised: 2027.01.01
# =============================================================================

import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

# the most parameters a mock method takes
PARAMETERS_MAX = 10

# where a libclang library is looked for, the newest first
LIBRARY_GLOBS = (
    '/usr/lib/llvm-*/lib/libclang.so*',
    '/usr/lib/llvm-*/lib/libclang-*.so*',
    '/usr/lib/x86_64-linux-gnu/libclang-*.so*',
    '/usr/lib/aarch64-linux-gnu/libclang-*.so*',
    '/usr/lib64/libclang.so*',
    '/usr/local/lib/libclang.so*',
    '/usr/local/opt/llvm/lib/libclang.dylib',
    '/opt/homebrew/opt/llvm/lib/libclang.dylib',
    '/Library/Developer/CommandLineTools/usr/lib/libclang.dylib',
    'C:/Program Files/LLVM/bin/libclang.dll',
)

# where a Clang keeps the headers a compiler brings itself, <stddef.h> among
# them, the newest first: for a libclang that comes without, as the library
# PyPI's libclang package has does
RESOURCE_GLOBS = (
    '/usr/lib/llvm-*/lib/clang/*',
    '/usr/lib/clang/*',
    '/usr/lib64/clang/*',
    '/opt/homebrew/opt/llvm/lib/clang/*',
    '/usr/local/opt/llvm/lib/clang/*',
    '/Library/Developer/CommandLineTools/usr/lib/clang/*',
    '/Applications/Xcode.app/Contents/Developer/Toolchains/'
    'XcodeDefault.xctoolchain/usr/lib/clang/*',
    'C:/Program Files/LLVM/lib/clang/*',
)

# what such headers are tried with: the two that any header may need, and the
# processor's, which only a Clang of the library's own version reads
PROBE = '#include <stddef.h>\n#include <stdarg.h>\n'
PROBE_PROCESSOR = ('#if defined(__x86_64__) || defined(__i386__)\n'
                   '#include <immintrin.h>\n'
                   '#endif\n')


class Refused(Exception):
    """A header libclang cannot read, or a class named that cannot be
    mocked."""


class NoLibclang(Exception):
    """No libclang: its bindings, or a library they load."""


def loaded(library):
    """clang.cindex, its library loaded: the one named, else $DTEST_LIBCLANG,
    else the bindings' own, else the newest of the usual places."""
    try:
        import clang.cindex as cindex
    except ImportError:
        raise NoLibclang('libclang\'s Python bindings (the clang package) '
                         'are not installed')

    tried = []
    named = library or os.environ.get('DTEST_LIBCLANG')

    if named:
        candidates = [named]
    else:
        candidates = [None]

        for pattern in LIBRARY_GLOBS:
            candidates += sorted(glob.glob(pattern), reverse=True)

    for candidate in candidates:
        try:
            if candidate is not None:
                cindex.Config.set_library_file(candidate)
                cindex.Config.loaded = False

            cindex.Index.create()

            return cindex
        except Exception as problem:
            tried.append('%s (%s)' % (candidate or 'the bindings\' own',
                                      problem))

            # set_library_file refuses once a library is loaded
            if cindex.Config.loaded:
                break

    raise NoLibclang('no libclang library could be loaded: ' +
                     '; '.join(tried[:4]))


def reads(cindex, text, flags):
    """Whether libclang reads a source of this text without an error."""
    probe = 'dtest_mocks_probe.cpp'

    try:
        unit = cindex.Index.create().parse(
            probe,
            args=['-x', 'c++'] + flags,
            unsaved_files=[(probe, text)])
    except cindex.TranslationUnitLoadError:
        return False

    return not any(d.severity >= cindex.Diagnostic.Error
                   for d in unit.diagnostics)


def own_headers(cindex, flags):
    """The flags that give libclang the headers a compiler brings itself:
    none where it has them, else an installed Clang's, else GCC's."""
    if reads(cindex, PROBE, flags):
        return []

    for pattern in RESOURCE_GLOBS:
        for folder in sorted(glob.glob(pattern), reverse=True):
            found = ['-resource-dir', folder]

            if reads(cindex, PROBE + PROBE_PROCESSOR, flags + found):
                return found

    for name in ('gcc', 'cc'):
        compiler = shutil.which(name)

        if not compiler:
            continue

        try:
            folder = subprocess.run([compiler, '-print-file-name=include'],
                                    stdout=subprocess.PIPE,
                                    stderr=subprocess.DEVNULL,
                                    universal_newlines=True,
                                    timeout=60).stdout.strip()
        except (OSError, subprocess.SubprocessError):
            continue

        found = ['-idirafter', folder]

        if os.path.isdir(folder) and reads(cindex, PROBE, flags + found):
            return found

    raise NoLibclang('libclang is here without the headers a compiler '
                     'brings, <stddef.h> among them, and no compiler here '
                     'has them for it')


def same_file(a, b):
    """Whether two paths name the same file."""
    try:
        return os.path.samefile(a, b)
    except OSError:
        return (os.path.normcase(os.path.realpath(a)) ==
                os.path.normcase(os.path.realpath(b)))


def parsed(cindex, header, std, flags):
    """The translation unit of a source that includes the header, and its
    errors."""
    work = tempfile.mkdtemp(prefix='dtest_mocks_')

    try:
        source = os.path.join(work, 'dtest_mocks_reads.cpp')

        with open(source, 'w', encoding='utf-8') as f:
            f.write('#include "%s"\n'
                    % os.path.abspath(header).replace('\\', '/'))

        try:
            unit = cindex.Index.create().parse(
                source,
                args=['-x', 'c++', '-std=' + std] + flags)
        except cindex.TranslationUnitLoadError as problem:
            raise Refused('libclang could not read %s: %s'
                          % (header, problem))
    finally:
        shutil.rmtree(work, ignore_errors=True)

    errors = [d for d in unit.diagnostics
              if d.severity >= cindex.Diagnostic.Error]

    if errors:
        raise Refused('libclang could not read %s:\n%s'
                      % (header, '\n'.join('  %s' % d for d in errors[:10])))

    return unit


def in_file(cursor, header):
    """Whether the cursor stands in the header."""
    where = cursor.location.file

    return (where is not None) and same_file(where.name, header)


def qualified(cursor):
    """A class's qualified name, its namespaces' and classes' names before
    its own."""
    parts = []
    at = cursor

    while (at is not None) and (at.kind.name != 'TRANSLATION_UNIT'):
        if at.spelling:
            parts.append(at.spelling)

        at = at.semantic_parent

    return '::'.join(reversed(parts))


def namespaces_of(cursor):
    """The namespaces a class stands in, outermost first; None where a class
    holds it, which a mock is not written of."""
    names = []
    at = cursor.semantic_parent

    while (at is not None) and (at.kind.name != 'TRANSLATION_UNIT'):
        if at.kind.name != 'NAMESPACE':
            return None

        names.append(at.spelling)
        at = at.semantic_parent

    return list(reversed(names))


class Method:
    """A virtual method a mock writes: its result's type, name, parameters'
    types and specs; a stub, for a pure method no mock method can be, that
    fails a call of it, so the mock class can be made."""

    def __init__(self, result, name, params, const, noexcept, stub=False,
                 variadic=False):
        self.result = result
        self.name = name
        self.params = params
        self.const = const
        self.noexcept = noexcept
        self.stub = stub
        self.variadic = variadic

    def key(self):
        """What an override of it shares: its name, parameters and const."""
        return (self.name, tuple(self.params), self.const)


def method_of(cursor):
    """A virtual method as a mock writes it; a method that cannot be mocked
    raises Refused, saying why."""
    name = cursor.spelling
    text = cursor.type.spelling

    if any(t.spelling == 'final' for t in cursor.get_tokens()):
        raise Refused('%s: it is final' % name)

    if cursor.type.is_function_variadic():
        raise Refused('%s: it is variadic' % name)

    # a ref qualifier: "(...) &" or "(...) &&" after the parameters
    if re.search(r'\)\s*(const\s*)?(volatile\s*)?&&?\s*(noexcept.*)?$', text):
        raise Refused('%s: it has a ref qualifier' % name)

    params = [a.type.spelling for a in cursor.get_arguments()]

    if len(params) > PARAMETERS_MAX:
        raise Refused('%s: it has %d parameters, past a mock\'s %d'
                      % (name, len(params), PARAMETERS_MAX))

    spec = cursor.exception_specification_kind.name

    return Method(cursor.result_type.spelling,
                  name,
                  params,
                  cursor.is_const_method(),
                  spec in ('BASIC_NOEXCEPT', 'COMPUTED_NOEXCEPT',
                           'DYNAMIC_NONE', 'NOTHROW'))


def stub_of(cursor, why, refused):
    """A pure method no mock method can be, variadic or past ten
    parameters: a stub, so the mock class can be made, which fails a call
    of it; else None. Either way, why it is not mocked is noted."""
    stubbed = ( cursor.is_pure_virtual_method() and
                ( why.endswith('it is variadic') or
                  ('parameters, past' in why) ) )

    refused.append(why + ('; its mock fails a call of it' if stubbed
                          else ''))

    if not stubbed:
        return None

    spec = cursor.exception_specification_kind.name

    return Method(cursor.result_type.spelling,
                  cursor.spelling,
                  [a.type.spelling for a in cursor.get_arguments()],
                  cursor.is_const_method(),
                  spec in ('BASIC_NOEXCEPT', 'COMPUTED_NOEXCEPT',
                           'DYNAMIC_NONE', 'NOTHROW'),
                  stub=True,
                  variadic=cursor.type.is_function_variadic())


def methods_of(cursor, seen, refused):
    """A class's virtual methods, its bases' first, each overridden one
    once."""
    found = []

    for child in cursor.get_children():
        if child.kind.name == 'CXX_BASE_SPECIFIER':
            base = child.referenced

            if (base is not None) and (base.get_definition() is not None):
                found += methods_of(base.get_definition(), seen, refused)

    for child in cursor.get_children():
        if ( (child.kind.name != 'CXX_METHOD') or
             (not child.is_virtual_method()) ):
            continue

        try:
            method = method_of(child)
        except Refused as problem:
            method = stub_of(child, str(problem), refused)

            if method is None:
                continue

        if method.key() not in seen:
            seen.add(method.key())
            found.append(method)
        else:
            # an override: it stands where the first was
            found = [m for m in found if m.key() != method.key()] + [method]

    return found


def classes_of(cindex, unit, header, wanted):
    """The classes the header defines to mock: (cursor, qualified name)
    each, those named or every one with a virtual method."""
    found = []

    def walk(cursor):
        for child in cursor.get_children():
            kind = child.kind.name

            if kind == 'NAMESPACE':
                walk(child)
            elif ( (kind in ('CLASS_DECL', 'STRUCT_DECL')) and
                   child.is_definition() and
                   in_file(child, header) ):
                found.append((child, qualified(child)))
                walk(child)

    walk(unit.cursor)

    return found


def alias_of(method, index, part):
    """The alias a type with a comma is given in the mock class."""
    return 'd_test_%s_%d_%s_t' % (method.name, index, part)


def mock_text(name, header, include, mocks, notes, prefix):
    """NAME_mocks.hpp: each mock class, in its class's namespaces."""
    guard = 'DTEST_MOCKS_%s_HPP' % re.sub(r'[^A-Za-z0-9]', '_',
                                          name).upper()
    out = ['/* %s_mocks.hpp: mock classes of the interfaces %s declares,'
           % (name, os.path.basename(header)),
           '   written by scripts/dtest/dtest_mocks.py as the program '
           'builds. */',
           '#ifndef %s' % guard,
           '#define %s 1' % guard,
           '',
           '#include %s' % include,
           '#include "djinterp/modules/test/cpp/test_mock.hpp"',
           '']

    for cursor, full, methods in mocks:
        spaces = namespaces_of(cursor)
        mock = prefix + cursor.spelling

        for space in spaces:
            out.append('namespace %s' % space)
            out.append('{')

        out.append('')
        out.append('// %s' % mock)
        out.append('//   class: a mock of %s.' % full)
        out.append('class %s : public %s' % (mock, cursor.spelling))
        out.append('{')
        out.append('public:')
        out.append('    using %s::%s;' % (cursor.spelling, cursor.spelling))

        for index, m in enumerate(methods):
            result = m.result
            params = list(m.params)

            if ',' in result:
                out.append('    using %s = %s;'
                           % (alias_of(m, index, 'result'), result))
                result = alias_of(m, index, 'result')

            for n, p in enumerate(params):
                if ',' in p:
                    out.append('    using %s = %s;'
                               % (alias_of(m, index, 'arg%d' % n), p))
                    params[n] = alias_of(m, index, 'arg%d' % n)

            specs = (['const'] if m.const else []) + \
                    (['noexcept'] if m.noexcept else []) + ['override']

            if m.stub:
                named = ['%s d_test_a%d' % (p, n)
                         for n, p in enumerate(params)]
                named += ['...'] if m.variadic else []
                out.append('    %s %s(%s) %s' % (result, m.name,
                                                 ', '.join(named),
                                                 ' '.join(specs)))
                out.append('    {')

                for n in range(len(params)):
                    out.append('        (void)d_test_a%d;' % n)

                out.append('        return ::djinterp::test::unmocked_call<'
                           '%s>("%s", __FILE__, __LINE__);'
                           % (result, m.name))
                out.append('    }')
                continue

            out.append('    D_TEST_MOCK_METHOD(%s, %s, (%s), (%s));'
                       % (result, m.name, ', '.join(params),
                          ', '.join(specs)))

        out.append('};')
        out.append('')

        for space in reversed(spaces):
            out.append('}  // namespace %s' % space)

        if spaces:
            out.append('')

    if notes:
        out.append('/* not mocked:')

        for note in notes:
            out.append('   %s' % note.replace('*/', '* /'))

        out.append('*/')
        out.append('')

    out.append('#endif  // %s' % guard)
    out.append('')

    return '\n'.join(out)


def write_if_changed(path, text):
    """Writes the file; one that holds the text already keeps its bytes and
    is only touched, so the build sees it newer than what it was written
    from, and what includes it is not changed."""
    try:
        with open(path, 'r', encoding='utf-8', newline='') as f:
            if f.read() == text:
                os.utime(path, None)

                return
    except OSError:
        pass

    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def usage(problem):
    sys.stderr.write('dtest_mocks: %s\nusage: python3 scripts/dtest/'
                     'dtest_mocks.py [options] HEADER\n' % problem)

    return 2


def main(argv):
    out_dir = '.'
    name = None
    wanted = []
    prefix = 'Mock'
    include = None
    std = 'c++17'
    flags = []
    library = None
    checking = False
    listing = False
    headers = []
    takes = ('--out-dir', '--name', '--class', '--prefix', '--include',
             '--std', '--cflag', '--libclang')
    i = 0

    while i < len(argv):
        a = argv[i]
        i += 1

        if a in ('--check', '--list'):
            checking = checking or (a == '--check')
            listing = listing or (a == '--list')
            continue

        if a in ('-I', '-D', '-U'):
            if i >= len(argv):
                return usage('%s takes a value' % a)

            flags.append(a + argv[i])
            i += 1
            continue

        if (a[:2] in ('-I', '-D', '-U')) and (len(a) > 2):
            flags.append(a)
            continue

        option, has, given = a.partition('=')

        if option in takes:
            if not has:
                if i >= len(argv):
                    return usage('%s takes a value' % option)

                given = argv[i]
                i += 1

            if option == '--out-dir':
                out_dir = given
            elif option == '--name':
                name = given
            elif option == '--class':
                wanted.append(given)
            elif option == '--prefix':
                prefix = given
            elif option == '--include':
                include = given
            elif option == '--std':
                std = given
            elif option == '--libclang':
                library = given
            else:
                flags.append(given)

            continue

        if a.startswith('-'):
            return usage('no option %s' % a)

        headers.append(a)

    try:
        cindex = loaded(library)
        flags += own_headers(cindex, flags)
    except NoLibclang as problem:
        sys.stderr.write('dtest_mocks: %s\n' % problem)

        return 3

    if checking:
        return 0

    if len(headers) != 1:
        return usage('one header, please')

    header = headers[0]

    if not os.path.isfile(header):
        sys.stderr.write('dtest_mocks: %s: no such header\n' % header)

        return 1

    name = name or os.path.splitext(os.path.basename(header))[0]
    include = include or ('"%s"' % os.path.abspath(header).replace('\\',
                                                                   '/'))

    try:
        unit = parsed(cindex, header, std, flags)
    except Refused as problem:
        sys.stderr.write('dtest_mocks: %s\n' % problem)

        return 1

    mocks = []
    notes = []
    failed = False

    for cursor, full in classes_of(cindex, unit, header, wanted):
        named = ( (full in wanted) or
                  (cursor.spelling in wanted) )

        if wanted and not named:
            continue

        refused = []
        methods = methods_of(cursor, set(), refused)
        why = None

        if any(t.spelling == 'final'
               for t in list(cursor.get_tokens())[:3 + len(full.split('::'))]):
            why = '%s: it is final' % full
        elif namespaces_of(cursor) is None:
            why = '%s: a class holds it' % full
        elif not methods:
            why = '%s: it has no virtual method' % full if named else None

        if why:
            if named:
                sys.stderr.write('dtest_mocks: %s\n' % why)
                failed = True
            elif methods:
                notes.append(why)

            continue

        if not methods:
            continue

        notes += ['%s::%s' % (full, r) for r in refused]
        mocks.append((cursor, full, methods))

    for w in wanted:
        if not any( (w == full) or (w == c.spelling) for c, full in
                    classes_of(cindex, unit, header, wanted) ):
            sys.stderr.write('dtest_mocks: %s defines no class %s\n'
                             % (header, w))
            failed = True

    for note in notes:
        sys.stderr.write('dtest_mocks: not mocked: %s\n' % note)

    if failed:
        return 1

    if listing:
        for cursor, full, methods in mocks:
            sys.stdout.write(full + '\n')

            for m in methods:
                sys.stdout.write('  %s\n' % m.name)

        return 0

    os.makedirs(out_dir, exist_ok=True)
    write_if_changed(os.path.join(out_dir, name + '_mocks.hpp'),
                     mock_text(name, header, include, mocks, notes, prefix))

    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
