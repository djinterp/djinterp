#!/usr/bin/env python3
# =============================================================================
# djinterp [test]  -  scripts/dtest/dtest_fakes.py
#
#   Writes fakes (modules/test/c/test_fake.h) of the functions a C header
# declares, for a test program to link in place of the unit that defines
# them, or, with --wrap, in front of it: NAME_fakes.h declares each fake and
# its record, name_fake, for the tests to include, and NAME_fakes.c defines
# them. A test then sets a fake's results and reads its record, or tells it
# beforehand which calls to expect (test_mock.h), as for a fake written by
# hand. CMake's dtest_fakes (build/cmake/djinterp/dtest_fakes.cmake) runs it
# as the program builds.
#   The header is read as the compiler reads it, through its preprocessor
# (--cc, with -I, -D and -U as the program's sources take them), and only
# its own declarations are taken: a function's return type and each
# parameter's type, its name dropped. A parameter of a function pointer's
# type is given a typedef first, name_fake_argN_t, as the fakes' macros take
# a type whole; an array parameter is the pointer it is. Left out, and said
# so, are what a fake cannot be: a variadic function, one of more than ten
# parameters, one that does not return, a static or inline one, and one
# whose declaration this reads no type of; a function named with --function
# that cannot be faked fails the run.
#   With --wrap, each fake is the wrapper the link puts in front of the real
# function (GNU ld's and lld's --wrap): __wrap_name, its record name_fake
# still, and __real_name the real function, for a fake to call through
# (D_TEST_FAKE_REAL); NAME_fakes.wrap gives the linker each call's --wrap, a
# line a call, to read as a response file.
#
#   usage:   python3 scripts/dtest/dtest_fakes.py [options] HEADER
#   options: --out-dir=DIR    where the files go (default: the current folder)
#            --name=NAME      their names' stem (default: the header's)
#            --function=NAME  fake this function; with none named, every one
#                             the header declares that can be faked
#            --except=NAME    leave this function out
#            --wrap           write the link's wrappers, and NAME_fakes.wrap
#            --include=TEXT   how the files include the header, as #include
#                             takes it ("uart.h" or <uart.h>); default its
#                             path
#            --also=HEADER    take this header's declarations too
#            --cc=CC          the compiler whose preprocessor reads the
#                             header (default $CC, else cc)
#            --cc-style=STYLE gnu (the default) or msvc: how CC is told to
#                             preprocess; msvc for cl and clang-cl
#            -I DIR, -D NAME[=VALUE], -U NAME
#                             for the preprocessor, as the program's sources
#                             take them; -IDIR and -DNAME too
#            --cflag=FLAG     another flag for the preprocessor
#            --ignore=WORD    a word to drop wherever it stands, as a macro
#                             the preprocessor would have expanded to nothing
#            --no-preprocess  read the header as it is written: no
#                             directive, macro or include followed
#            --list           write nothing: name each function it would
#                             fake, a line each
#   exit:    0; 1 for a header that cannot be read or preprocessed, or a
#            function named that it does not declare or cannot fake; 2 for a
#            bad argument.
#
#
# requires:  Python 3.8 <--> 3.14
# path:      /scripts/dtest/dtest_fakes.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
#                                                            revised: 2026.12.28
# =============================================================================

import os
import re
import shutil
import subprocess
import sys
import tempfile

# the most parameters a fake takes (D_TEST_FAKE_PARAMETERS_MAX)
PARAMETERS_MAX = 10

# C's keywords that name a type, or part of one
TYPE_KEYWORDS = {
    'void', 'char', 'short', 'int', 'long', 'float', 'double', 'signed',
    'unsigned', '_Bool', 'bool', '_Complex', '_Imaginary', '__int128',
    '_Float16', '_Float32', '_Float64', '_Float128', '__signed', '__signed__',
    '__unsigned', '_Decimal32', '_Decimal64', '_Decimal128',
}

# the keywords that start a tagged type: the identifier after one is its tag
TAG_KEYWORDS = {'struct', 'union', 'enum'}

# qualifiers, which a fake's record cannot keep at the top of a type
QUALIFIERS = {
    'const', 'volatile', 'restrict', '__restrict', '__restrict__',
    '_Atomic', '__const', '__volatile__', '__volatile',
}

# the words that are no type: storage, function specifiers and the like
OTHER_KEYWORDS = {
    'extern', 'static', 'auto', 'register', 'inline', '__inline',
    '__inline__', '_Noreturn', 'noreturn', '_Thread_local', 'thread_local',
    'typedef', 'sizeof', '_Alignas', 'alignas', 'constexpr', '__extension__',
    '__cdecl', '_cdecl', '__stdcall', '__fastcall', '__vectorcall',
    '__thiscall', '__clrcall', 'if', 'else', 'for', 'while', 'do', 'return',
    'switch', 'case', 'default', 'break', 'continue', 'goto',
}

# the calling conventions a fake keeps no record of: their functions are
# left out, but for cdecl, the default
CONVENTIONS = {'__stdcall', '__fastcall', '__vectorcall', '__thiscall',
               '__clrcall'}

# words that introduce a part of a declaration this drops whole: an
# attribute, a declspec, an asm label
DROPPED_CALLS = {
    '__attribute__', '__attribute', '__declspec', '__asm__', '__asm', 'asm',
    '_Alignas', 'alignas',
}

# a token of C
TOKEN = re.compile(r'''
    (?P<space>\s+)
  | (?P<string>"(?:[^"\\\n]|\\.)*")
  | (?P<char>'(?:[^'\\\n]|\\.)*')
  | (?P<ident>[A-Za-z_$][A-Za-z_0-9$]*)
  | (?P<number>\.?[0-9](?:[eEpP][+-]|[A-Za-z_0-9.])*)
  | (?P<punct>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=
              |\[\[|\]\]|::|\#\#|[\[\](){};,.*&+\-~!/%<>^|?:=\#])
  | (?P<other>.)
''', re.VERBOSE | re.DOTALL)

# a line marker of a preprocessor's output: GNU's and MSVC's
MARKER = re.compile(r'^\s*#\s*(?:line\s+)?(\d+)\s+"((?:[^"\\]|\\.)*)"')


class Refused(Exception):
    """A header that cannot be read, or a function named that cannot be
    faked."""


def unescape(path):
    """A line marker's path, its backslash escapes read."""
    return re.sub(r'\\(.)', r'\1', path)


def same_file(a, b):
    """Whether two paths name the same file."""
    try:
        return os.path.samefile(a, b)
    except OSError:
        return (os.path.normcase(os.path.realpath(a)) ==
                os.path.normcase(os.path.realpath(b)))


def strip_comments(text):
    """C's text with its comments made spaces, strings and characters kept
    whole."""
    out = []
    i = 0
    n = len(text)

    while i < n:
        c = text[i]

        if c in '"\'':
            j = i + 1

            while (j < n) and (text[j] != c) and (text[j] != '\n'):
                j += 2 if text[j] == '\\' else 1

            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(' ' + '\n' * text.count('\n', i, j))
            i = j
        elif text.startswith('//', i):
            j = text.find('\n', i)
            i = n if j < 0 else j
            out.append(' ')
        else:
            out.append(c)
            i += 1

    return ''.join(out)


def written_text(path):
    """The header as it is written, its comments, directives and line
    joins gone: what --no-preprocess reads."""
    with open(path, 'r', encoding='utf-8', errors='replace') as f:
        text = f.read()

    text = strip_comments(text.replace('\\\r\n', '').replace('\\\n', ''))

    return '\n'.join(line for line in text.splitlines()
                     if not line.lstrip().startswith('#'))


def preprocessed_text(header, also, cc, style, flags):
    """The header's own text and the other headers', as the compiler's
    preprocessor gives them: what lies in those files alone, by its line
    markers."""
    work = tempfile.mkdtemp(prefix='dtest_fakes_')

    try:
        source = os.path.join(work, 'dtest_fakes_reads.c')

        with open(source, 'w', encoding='utf-8') as f:
            for path in [header] + also:
                f.write('#include "%s"\n'
                        % os.path.abspath(path).replace('\\', '/'))

        if style == 'msvc':
            command = [cc, '/nologo', '/E', '/TC'] + flags + [source]
        else:
            command = [cc, '-E', '-x', 'c'] + flags + [source]

        try:
            done = subprocess.run(command, stdout=subprocess.PIPE,
                                  stderr=subprocess.PIPE)
        except OSError as problem:
            raise Refused('%s cannot be run: %s' % (cc, problem))

        if done.returncode != 0:
            raise Refused('%s could not preprocess %s:\n%s'
                          % (cc, header,
                             done.stderr.decode('utf-8', 'replace')))
    finally:
        shutil.rmtree(work, ignore_errors=True)

    wanted = [header] + also
    kept = []
    taking = False

    for line in done.stdout.decode('utf-8', 'replace').splitlines():
        marker = MARKER.match(line)

        if marker:
            path = unescape(marker.group(2))
            taking = any(os.path.exists(path) and same_file(path, w)
                         for w in wanted)
            continue

        # another directive the preprocessor left, a pragma
        if line.lstrip().startswith('#'):
            continue

        if taking:
            kept.append(line)

    return '\n'.join(kept)


def tokens_of(text):
    """C's tokens of the text, spaces dropped."""
    out = []

    for match in TOKEN.finditer(text):
        kind = match.lastgroup

        if kind != 'space':
            out.append(match.group(kind))

    return out


def matching(tokens, i):
    """The index of the bracket that closes the one at `i`."""
    opening = tokens[i]
    closing = {'(': ')', '[': ']', '{': '}', '[[': ']]'}[opening]
    depth = 0

    for j in range(i, len(tokens)):
        if tokens[j] == opening:
            depth += 1
        elif tokens[j] == closing:
            depth -= 1

            if depth == 0:
                return j

    raise Refused('a %r with no %r' % (opening, closing))


def top_declarations(tokens):
    """The declarations at file scope: each one's tokens, and whether a body
    followed it, as a function's definition. An extern "C" block's braces
    are passed through; another body's tokens are one, '{...}'."""
    out = []
    current = []
    i = 0

    while i < len(tokens):
        t = tokens[i]

        if t == ';':
            out.append((current, False))
            current = []
        elif t == '{':
            # extern "C" { ... }: its declarations are the file's
            if ( (len(current) >= 2) and
                 (current[-2] == 'extern') and
                 current[-1].startswith('"') ):
                current = current[:-2]
                i += 1
                continue

            end = matching(tokens, i)

            # a function's definition: its body ends it
            if current and (current[-1] == ')') and ('=' not in current):
                out.append((current, True))
                current = []
            else:
                current.append('{...}')

            i = end
        elif t == '}':
            # the end of an extern "C" block
            pass
        else:
            current.append(t)

        i += 1

    return out


def without_dropped(tokens, ignored):
    """The tokens without attributes, declspecs, asm labels and the words
    ignored; and whether an attribute said the function does not return."""
    out = []
    no_return = False
    i = 0

    while i < len(tokens):
        t = tokens[i]

        if t in ignored:
            i += 1
            continue

        if ( (t in DROPPED_CALLS) and
             (i + 1 < len(tokens)) and
             (tokens[i + 1] == '(') ):
            end = matching(tokens, i + 1)
            inside = tokens[i + 2:end]

            if any(w in ('noreturn', '__noreturn__') for w in inside):
                no_return = True

            i = end + 1
            continue

        if t == '[[':
            end = matching(tokens, i)

            if any(w in ('noreturn', '_Noreturn') for w in tokens[i:end]):
                no_return = True

            i = end + 1
            continue

        if t in ('__extension__',):
            i += 1
            continue

        out.append(t)
        i += 1

    return out, no_return


def is_word(token):
    """Whether a token is an identifier or a keyword."""
    return bool(re.match(r'^[A-Za-z_$][A-Za-z_0-9$]*$', token))


def is_name(token):
    """Whether a token is an identifier that is no keyword."""
    return ( is_word(token) and
             (token not in TYPE_KEYWORDS) and
             (token not in TAG_KEYWORDS) and
             (token not in QUALIFIERS) and
             (token not in OTHER_KEYWORDS) )


def names_a_type(tokens):
    """Whether the tokens hold a type's specifier: a type's keyword, a tagged
    type, or a typedef's name."""
    for i, t in enumerate(tokens):
        if (t in TYPE_KEYWORDS) or (t in TAG_KEYWORDS):
            return True

        if is_name(t) and not ( (i > 0) and (tokens[i - 1] in TAG_KEYWORDS) ):
            return True

    return False


def split_commas(tokens):
    """The tokens split at their commas outside brackets."""
    parts = [[]]
    depth = 0

    for t in tokens:
        if t in ('(', '[', '{', '[['):
            depth += 1
        elif t in (')', ']', '}', ']]'):
            depth -= 1

        if (t == ',') and (depth == 0):
            parts.append([])
        else:
            parts[-1].append(t)

    return parts


def unqualified(tokens):
    """A type's tokens without the qualifiers at its top: all of them for a
    type with no pointer, those after its last '*' for one with."""
    if '*' not in tokens:
        return [t for t in tokens if t not in QUALIFIERS]

    last = len(tokens) - 1 - tokens[::-1].index('*')

    return tokens[:last + 1] + [t for t in tokens[last + 1:]
                                if t not in QUALIFIERS]


def spelled(tokens):
    """A type's tokens as C is written: "const char*", "void (*f)(int, int)",
    "int (*p)[4]"."""
    out = ''
    prev = None
    before = None

    for t in tokens:
        if prev is None:
            out = t
        elif t == ',':
            out += ','
        elif prev == ',':
            out += ' ' + t
        elif t in ('*', ')', ']', '['):
            out += t
        elif prev in ('(', '['):
            out += t
        elif t == '(':
            out += ' (' if is_word(prev) else '('
        elif prev == '*':
            out += t if before in ('(', '*') else ' ' + t
        elif prev == ')':
            out += t if t == '(' else ' ' + t
        else:
            out += ' ' + t

        before = prev
        prev = t

    return out


class Function:
    """A function a fake can be made of: its name, its result's type (None
    for void), each parameter's type, and the typedefs those need."""

    def __init__(self, name, result, params, typedefs):
        self.name = name
        self.result = result
        self.params = params
        self.typedefs = typedefs


def parameter(tokens, function, index):
    """A parameter's type, its name dropped: (type, typedef or None). A
    function pointer's type is given a typedef; an array is its pointer."""
    tokens = [t for t in tokens if t != 'register']

    if not tokens:
        raise Refused('a parameter with no type')

    typedef_name = '%s_fake_arg%d_t' % (function, index)

    # a function pointer, or a function, which is passed as its pointer
    if '(' in tokens:
        i = tokens.index('(')

        # T (* name)(...), T (*)(...), with qualifiers after the '*'
        if (i + 1 < len(tokens)) and (tokens[i + 1] == '*'):
            end = matching(tokens, i)
            inner = tokens[i + 1:end]
            inner = [t for t in inner if not is_name(t)]
            made = tokens[:i] + ['('] + inner + [typedef_name] + tokens[end:]
        # T name(...): a function's type
        elif (i > 0) and is_name(tokens[i - 1]) and names_a_type(tokens[:i - 1]):
            made = (tokens[:i - 1] + ['(', '*', typedef_name, ')'] +
                    tokens[i:])
        else:
            raise Refused('a parameter whose type this reads no type of')

        return typedef_name, 'typedef ' + spelled(made) + ';'

    dims = []

    # an array: its first bound's brackets make it a pointer
    if '[' in tokens:
        i = tokens.index('[')
        rest = tokens[i:]
        tokens = tokens[:i]

        while rest and (rest[0] == '['):
            end = matching(rest, 0)
            dims.append(rest[:end + 1])
            rest = rest[end + 1:]

        if rest:
            raise Refused('a parameter whose type this reads no type of')

    # its name, where one follows the type
    if ( (len(tokens) >= 2) and
         is_name(tokens[-1]) and
         (tokens[-2] not in TAG_KEYWORDS) and
         names_a_type(tokens[:-1]) ):
        tokens = tokens[:-1]

    if not names_a_type(tokens):
        raise Refused('a parameter whose type this reads no type of')

    # one bound: a pointer; more: a pointer to an array, by a typedef
    if len(dims) == 1:
        return spelled(unqualified(tokens + ['*'])), None

    if len(dims) > 1:
        made = tokens + ['(', '*', typedef_name, ')']

        for dim in dims[1:]:
            made += dim

        return typedef_name, 'typedef ' + spelled(made) + ';'

    return spelled(unqualified(tokens)), None


def function_of(tokens, ignored):
    """A declaration's function, or None for a declaration of no function;
    a function that cannot be faked raises Refused, saying why, with its
    name."""
    tokens, no_return = without_dropped(tokens, ignored)

    if (not tokens) or (tokens[0] == 'typedef') or ('{...}' in tokens):
        return None

    if '(' not in tokens:
        return None

    i = tokens.index('(')

    # no name before its parameters: a pointer, or a function's pointer
    if (i == 0) or (not is_name(tokens[i - 1])):
        if '*' in tokens[i:i + 3]:
            # int (*f(void))(int), a function returning one, has a name
            # inside; int (*p)(int) is a pointer, no function
            end = matching(tokens, i)
            inner = tokens[i + 1:end]

            if '(' in inner:
                j = inner.index('(')
                name = inner[j - 1] if j > 0 else '?'
                raise Refused('%s: it returns a function pointer, which '
                              'this does not fake' % name)

        return None

    name = tokens[i - 1]
    end = matching(tokens, i)
    after = tokens[end + 1:]
    specifiers = tokens[:i - 1]

    # an initializer, or a declarator this does not read
    if after:
        if after[0] in ('=', '['):
            return None

        raise Refused('%s: its declaration goes on past its parameters'
                      % name)

    if 'static' in specifiers:
        raise Refused('%s: it is static, the unit\'s own' % name)

    if ( ('inline' in specifiers) or
         ('__inline' in specifiers) or
         ('__inline__' in specifiers) ):
        raise Refused('%s: it is inline' % name)

    if ( no_return or
         ('_Noreturn' in specifiers) or
         ('noreturn' in specifiers) ):
        raise Refused('%s: it does not return' % name)

    if any(t in CONVENTIONS for t in specifiers):
        raise Refused('%s: its calling convention is not the default'
                      % name)

    result = [t for t in specifiers
              if t not in ('extern', '__cdecl', '_cdecl', 'thread_local',
                           '_Thread_local')]

    if not names_a_type(result):
        raise Refused('%s: this reads no type of its result' % name)

    result = unqualified(result)
    inside = tokens[i + 1:end]
    params = []
    typedefs = []

    if ( (not inside) or
         (inside == ['void']) ):
        parts = []
    else:
        parts = split_commas(inside)

    if any(p == ['...'] for p in parts):
        raise Refused('%s: it is variadic' % name)

    if len(parts) > PARAMETERS_MAX:
        raise Refused('%s: it has %d parameters, past a fake\'s %d'
                      % (name, len(parts), PARAMETERS_MAX))

    for index, part in enumerate(parts):
        try:
            kind, typedef = parameter(part, name, index)
        except Refused as problem:
            raise Refused('%s: its parameter %d: %s' % (name, index,
                                                         problem))

        params.append(kind)

        if typedef:
            typedefs.append(typedef)

    return Function(name,
                    None if result == ['void'] else spelled(result),
                    params,
                    typedefs)


def functions_of(text, ignored):
    """Each function the text declares that a fake can be made of, in the
    order they come, and each left out, by name, with why."""
    found = []
    refused = []
    seen = set()

    for tokens, body in top_declarations(tokens_of(text)):
        # a definition in the header, a static or inline function's
        if body:
            kept, _ = without_dropped(tokens, ignored)

            if '(' in kept:
                i = kept.index('(')
                name = kept[i - 1] if i > 0 else '?'

                if is_name(name) and (name not in seen):
                    seen.add(name)
                    refused.append((name, '%s: the header defines it, so '
                                    'each unit has its own' % name))

            continue

        try:
            function = function_of(tokens, ignored)
        except Refused as problem:
            name = str(problem).split(':', 1)[0]

            if name not in seen:
                seen.add(name)
                refused.append((name, str(problem)))

            continue

        if function and (function.name not in seen):
            seen.add(function.name)
            found.append(function)

    return found, refused


def macro_args(function):
    """A fake's macro's arguments: its result's type for a value fake, its
    name, and its parameters' types."""
    args = [function.name] + function.params

    if function.result is not None:
        args = [function.result] + args

    return ', '.join(args)


def prototype(function, name):
    """A function's prototype under another name, as the wrappers take
    them."""
    return '%s %s(%s);' % (function.result or 'void', name,
                           ', '.join(function.params) or 'void')


def guard_of(name):
    """An include guard of the stem."""
    return 'DTEST_FAKES_%s_H' % re.sub(r'[^A-Za-z0-9]', '_', name).upper()


def header_text(name, header, include, functions, refused, wrap):
    """NAME_fakes.h: the header included, each fake declared."""
    out = ['/* %s_fakes.h: fakes of the functions %s declares, written by'
           % (name, os.path.basename(header)),
           '   scripts/dtest/dtest_fakes.py as the program builds. */',
           '#ifndef %s' % guard_of(name),
           '#define %s 1' % guard_of(name),
           '',
           '#include %s' % include,
           '#include "djinterp/modules/test/c/test_fake.h"',
           '#include "djinterp/modules/test/c/test_mock.h"',
           '',
           '#ifdef __cplusplus',
           'extern "C" {',
           '#endif',
           '']
    typedefs = [t for f in functions for t in f.typedefs]

    if typedefs:
        out.append('/* the types of parameters a fake\'s macro takes whole '
                   '*/')
        out.extend(typedefs)
        out.append('')

    for f in functions:
        form = 'VOID' if f.result is None else 'VALUE'
        out.append('D_TEST_FAKE_%s_DECLARE(%s)' % (form, macro_args(f)))

    if wrap and functions:
        out.append('')
        out.append('/* the link\'s wrappers, and the real functions behind '
                   'them */')

        for f in functions:
            out.append(prototype(f, '__wrap_' + f.name))
            out.append(prototype(f, '__real_' + f.name))

    if refused:
        out.append('')
        out.append('/* not faked:')

        for _, why in refused:
            out.append('   %s' % why.replace('*/', '* /'))

        out.append('*/')

    out += ['',
            '#ifdef __cplusplus',
            '}',
            '#endif',
            '',
            '#endif  /* %s */' % guard_of(name),
            '']

    return '\n'.join(out)


def source_text(name, functions, wrap):
    """NAME_fakes.c: each fake defined, or each wrapper."""
    form = '_WRAP_DEFINE' if wrap else '_DEFINE'
    out = ['/* %s_fakes.c: the fakes %s_fakes.h declares, written by'
           % (name, name),
           '   scripts/dtest/dtest_fakes.py as the program builds. */',
           '#include "%s_fakes.h"' % name,
           '']

    for f in functions:
        kind = 'VOID' if f.result is None else 'VALUE'
        out.append('D_TEST_FAKE_%s%s(%s)' % (kind, form, macro_args(f)))

    out.append('')

    return '\n'.join(out)


def wrap_text(functions):
    """NAME_fakes.wrap: the linker's --wrap of each call, a line each."""
    return ''.join('--wrap=%s\n' % f.name for f in functions)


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
    sys.stderr.write('dtest_fakes: %s\nusage: python3 scripts/dtest/'
                     'dtest_fakes.py [options] HEADER\n' % problem)

    return 2


def main(argv):
    out_dir = '.'
    name = None
    wanted = []
    excepted = set()
    wrap = False
    include = None
    also = []
    cc = os.environ.get('CC') or 'cc'
    style = 'gnu'
    flags = []
    ignored = set()
    preprocess = True
    listing = False
    headers = []
    takes = ('--out-dir', '--name', '--function', '--except', '--include',
             '--also', '--cc', '--cc-style', '--ignore', '--cflag')
    i = 0

    while i < len(argv):
        a = argv[i]
        i += 1

        # a flag of no value
        if a in ('--wrap', '--no-preprocess', '--list'):
            wrap = wrap or (a == '--wrap')
            preprocess = preprocess and (a != '--no-preprocess')
            listing = listing or (a == '--list')
            continue

        # the preprocessor's flags, given whole or with their value next
        if a in ('-I', '-D', '-U'):
            if i >= len(argv):
                return usage('%s takes a value' % a)

            flags.append(a + argv[i])
            i += 1
            continue

        if (a[:2] in ('-I', '-D', '-U')) and (len(a) > 2):
            flags.append(a)
            continue

        # an option and its value, as --opt=VALUE or --opt VALUE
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
            elif option == '--function':
                wanted.append(given)
            elif option == '--except':
                excepted.add(given)
            elif option == '--include':
                include = given
            elif option == '--also':
                also.append(given)
            elif option == '--cc':
                cc = given
            elif option == '--cc-style':
                if given not in ('gnu', 'msvc'):
                    return usage('--cc-style is gnu or msvc')

                style = given
            elif option == '--ignore':
                ignored.add(given)
            else:
                flags.append(given)

            continue

        if a.startswith('-'):
            return usage('no option %s' % a)

        headers.append(a)

    if len(headers) != 1:
        return usage('one header, please')

    header = headers[0]

    # MSVC's preprocessor takes /I, /D and /U
    if style == 'msvc':
        flags = [('/' + f[1:]) if f[:2] in ('-I', '-D', '-U') else f
                 for f in flags]

    for path in [header] + also:
        if not os.path.isfile(path):
            sys.stderr.write('dtest_fakes: %s: no such header\n' % path)

            return 1

    name = name or os.path.splitext(os.path.basename(header))[0]
    include = include or ('"%s"' % os.path.abspath(header).replace('\\',
                                                                   '/'))

    try:
        if preprocess:
            text = preprocessed_text(header, also, cc, style, flags)
        else:
            text = '\n'.join(written_text(p) for p in [header] + also)

        functions, refused = functions_of(text, ignored)
    except Refused as problem:
        sys.stderr.write('dtest_fakes: %s\n' % problem)

        return 1

    known = {f.name: f for f in functions}
    why = dict(refused)
    failed = False

    # the functions named, each one that can be faked; or every one
    if wanted:
        chosen = []

        for w in wanted:
            if w in known:
                chosen.append(known[w])
            elif w in why:
                sys.stderr.write('dtest_fakes: %s\n' % why[w])
                failed = True
            else:
                sys.stderr.write('dtest_fakes: %s declares no function %s\n'
                                 % (header, w))
                failed = True

        functions = chosen
        refused = []
    else:
        for _, reason in refused:
            sys.stderr.write('dtest_fakes: not faked: %s\n' % reason)

    functions = [f for f in functions if f.name not in excepted]

    if failed:
        return 1

    if listing:
        for f in functions:
            sys.stdout.write(f.name + '\n')

        return 0

    os.makedirs(out_dir, exist_ok=True)
    write_if_changed(os.path.join(out_dir, name + '_fakes.h'),
                     header_text(name, header, include, functions, refused,
                                 wrap))
    write_if_changed(os.path.join(out_dir, name + '_fakes.c'),
                     source_text(name, functions, wrap))

    if wrap:
        write_if_changed(os.path.join(out_dir, name + '_fakes.wrap'),
                         wrap_text(functions))

    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
