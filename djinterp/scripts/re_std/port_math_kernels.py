#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                         port_math_kernels.py
#
# Writes re_std's elementary-function kernels, inc/re_std/cpp/cmath/kernel_*.hpp
# from djinterp's math module, whose C core has each of them in pure
# arithmetic. re_std includes nothing of djinterp's, so it takes a copy; made
# by a script, the copy is made again when a kernel there changes, and is not
# edited here.
#   What is taken is what twenty-four functions need, from sin to pow: each
# one's pure body, and every function and struct that body reaches. The math
# module writes a family's text once for float, double and long double, so its
# float text becomes a template here, after a check that the long double text
# is the same; the kernels in long double alone stay plain functions.
#   What is left behind: the fused multiply-adds, which no constant
# expression takes and re_std calls the kernels in nothing else; and the
# double family's own faster paths, whose results the shared kernels give too.
#
#   usage:   python3 -I scripts/re_std/port_math_kernels.py [options]
#   options: --tree DIR   the tree (default: the one this script is in)
#            --out DIR    where the headers go (default: the tree's cmath/)
#            --check      write nothing; fail if a header would change
#            --date DATE  the date the banners carry (default: today)
#   exit:    0 when done; 1 when --check finds a difference; 2 when the math
#            module's text is not as this script expects
#
#
# path:      /scripts/re_std/port_math_kernels.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************
import argparse
import datetime
import importlib.util
import os
import re
import sys
import textwrap

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = 'inc/djinterp/modules/math/c/'
TARGET = 'inc/re_std/cpp/cmath/'

# the functions whose pure bodies are taken
ROOTS = ('sin cos tan asin acos atan atan2 sinh cosh tanh asinh acosh atanh '
         'exp exp2 expm1 log log2 log10 log1p cbrt pow hypot sqrt').split()

# the headers written: a name, the math module's files it is made from, what
# it includes of the others, and what its banner says it holds
PARTS = [
    ('kernel_exact.hpp',
     ['core/float_order.h', 'core/exact_arithmetic.h', 'core/sqrt.h'], [],
     'exact sums and products, one rounding at the end, and the square root'),
    ('kernel_exponential.hpp',
     ['real/exponential/exponential_kernels.h',
      'real/exponential/exponential_f.h'], ['kernel_exact.hpp'],
     'the exponentials and the logarithms'),
    ('kernel_power.hpp',
     ['real/power_kernels.h', 'real/power_f.h'],
     ['kernel_exact.hpp', 'kernel_exponential.hpp'],
     'the cube root, the power and the length of a vector'),
    ('kernel_trigonometric.hpp',
     ['real/trigonometric/trigonometric_kernels.h',
      'real/trigonometric/sin_cos.h', 'real/trigonometric/asin_acos.h',
      'real/trigonometric/tangent.h'], ['kernel_exact.hpp'],
     'the circular functions and their inverses'),
    ('kernel_hyperbolic.hpp',
     ['real/hyperbolic.h'],
     ['kernel_exact.hpp', 'kernel_exponential.hpp',
      'kernel_trigonometric.hpp'],
     'the hyperbolic functions and their inverses')]

# what an #include of one says it is for
HOLDS = {'kernel_exact.hpp': 'exact arithmetic, one rounding',
         'kernel_exponential.hpp': 'exp and log, as pairs',
         'kernel_trigonometric.hpp': 'ratio'}

# what needs no type of its own, though the math module tags it with one
PLAIN = ('wide_less', 'wide_shift', 'wide_square')
# whose texts differ, by the long double's having no range to leave
DIFFER = ('round_pair',)
# structs, renamed where the short name would mislead
STRUCTS = {'digits': 'digit_number'}
# the structs that hold a value of the family's type
FAMILY_STRUCTS = ('binade', 'digits')
# the limits, as numeric_limits has them, inside a template
LIMITS = {'MAX': '(limits::max)()', 'MIN': '(limits::min)()',
          'EPSILON': 'limits::epsilon()', 'MANT_DIG': 'limits::digits',
          'MAX_EXP': 'limits::max_exponent',
          'MIN_EXP': 'limits::min_exponent'}

# what re_std has already, by the math module's name: the call that takes its
# place, with %s for the type
OURS = {'infinity': 'numeric_limits<%s>::infinity',
        'nan': 'numeric_limits<%s>::quiet_NaN',
        'negative': 'internal::constant_signbit',
        'pow2': 'kernel::pow2<%s>',
        'next_up': 'kernel::next_up', 'next_down': 'kernel::next_down',
        'veltkamp': 'kernel::veltkamp<%s>',
        'precision': 'kernel::precision<%s>', 'limb_bits': 'kernel::limb_bits'}

HEADING = re.compile(r'^// \d+\.\d+ +(.+)\n//-+\n((?://.*\n)*)', re.M)
STRUCT = re.compile(r'^((?://.*\n)+)struct dj_internal_math_(\w+)\n\{\n'
                    r'((?:.*\n)*?)\};\n', re.M)
FUNCTION = re.compile(r'^((?://.*\n)*)D_CONSTEXPR_CPP14_INLINE (.+)\n'
                      r'(d_\w+)\((?:void|\n((?: .*\n)*?))\)\n'
                      r'\{\n((?:.*\n)*?)\}\n',
                      re.M)
NAME = re.compile(r'\bd_(?:internal_)?math_(\w+?)_(f|ldbl)\b')


class Unexpected(Exception):
    """The math module's text is not as this script expects."""


def fixer(tree, name):
    """One of the house's fixers, scripts/ci/NAME.py, as a module."""
    path = os.path.join(tree, 'scripts', 'ci', name + '.py')
    found = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(found)
    found.loader.exec_module(module)

    return module


def bare(name):
    """A function's name without its prefix, and its family's tag."""
    found = NAME.fullmatch(name)
    if not found:
        raise Unexpected('a function named ' + name)

    return found.group(1), found.group(2)


def drop_fused(text):
    """A body without its fused multiply-add, whose #if holds no #else."""
    return re.sub(r'(?m)^#if D_MATH_\w+_FMA\n(?:.*\n)*?#endif.*\n\n?', '',
                  text)


def read_items(path):
    """A header's headings, structs and functions, in order."""
    with open(path, encoding='utf-8') as handle:
        text = handle.read().replace('\r\n', '\n')
    items = [(found.start(), 'heading', found) for found in
             HEADING.finditer(text)]
    items += [(found.start(), 'struct', found) for found in
              STRUCT.finditer(text)]
    items += [(found.start(), 'function', found) for found in
              FUNCTION.finditer(text)]

    return [item[1:] for item in sorted(items, key=lambda item: item[0])]


def neutral(text):
    """A function's text with its family taken out, to compare two."""
    text = re.sub(r'_(?:f|ldbl)\b', '_T', drop_fused(text))
    text = re.sub(r'\b(?:FLT|LDBL)_', 'T_', text)
    text = re.sub(r'\b(?:long double|float)\b', 'T', text)

    return re.sub(r'\s+', '', text)


def reached(functions):
    """The names, without tags, of all that the roots call, themselves
    included."""
    found, waiting = set(), [root + '_pure' for root in ROOTS]
    while waiting:
        name = waiting.pop()
        if name in found or name in OURS:
            continue
        texts = functions.get(name)
        if not texts:
            raise Unexpected('no function ' + name)
        found.add(name)
        body = texts.get('f') or texts['ldbl']
        waiting += [called for called, _ in NAME.findall(body.group(5))
                    if called != name]

    return found


class Writer:
    """Rewrites one function's or struct's text into re_std's."""

    def __init__(self, functions):
        self.families = set(
            name for name, texts in functions.items()
            if 'f' in texts and 'ldbl' in texts and name not in PLAIN)

    def token(self, found, family):
        """The replacement of one token of the source."""
        text = found.group(0)
        own = 'Float' if family else 'long double'
        called = NAME.fullmatch(text)
        if called:
            name, tag = called.groups()
            of = own if tag == 'f' else 'long double'
            if name in OURS:
                return OURS[name].replace('%s', of)
            name = 'kernel::' + re.sub(r'_pure$', '', name)

            return name + ('<%s>' % of if called.group(1) in self.families
                           else '')
        held = re.fullmatch(r'(?:struct )?dj_internal_math_(\w+)_(f|ldbl)',
                            text)
        if held:
            name, tag = held.groups()
            of = own if tag == 'f' else 'long double'
            # the pair is of either: the prelude has both names
            if name == 'pair':
                return 'float_pair<Float>' if of == 'Float' else 'long_pair'

            return STRUCTS.get(name, name) + \
                ('<%s>' % of if name in FAMILY_STRUCTS else '')
        if text == 'dj_math_umax':
            return 'widest_unsigned'
        if text == 'float':
            return 'Float'
        limit = re.fullmatch(r'(FLT|LDBL)_(\w+)', text)
        if limit and limit.group(2) in LIMITS:
            return LIMITS[limit.group(2)].replace(
                'limits', 'limits' if limit.group(1) == 'FLT'
                else 'long_limits')

        return text

    def rewrite(self, text, family):
        """A body's text, its tokens replaced and its continuation lines
        moved with the parentheses they are aligned to."""
        tokens = re.compile(r'(?:struct )?dj_internal_math_\w+|dj_math_umax|'
                            r'\bd_(?:internal_)?math_\w+|\bfloat\b|'
                            r'\b(?:FLT|LDBL)_[A-Z_]+\b')
        lines, opened, asked = [], [], ()
        for line in text.split('\n'):
            indent = len(line) - len(line.lstrip(' '))
            shift = 0
            # the innermost parenthesis this line stands inside of
            for old, new in reversed(opened):
                if old < indent:
                    shift = new - old
                    break
            # a : stands under its ?, which the source has within a column
            # or two of it
            if line.lstrip(' ').startswith(':') and asked and \
                    abs(indent - asked[0]) < 4:
                shift = asked[1] - indent
            pieces, places, last, moved = [], [], 0, shift
            code = line.split('//')[0]
            for found in tokens.finditer(code):
                put = self.token(found, family)
                pieces += [line[last:found.start()], put]
                places.append((found.end(), len(put) - len(found.group(0))))
                last = found.end()
            pieces.append(line[last:])
            fresh = ''.join(pieces)
            fresh = ' ' * (indent + shift) + fresh.lstrip(' ') \
                if fresh.strip() else ''
            # where each parenthesis of the line now is
            for column, mark in enumerate(code):
                if mark == '?':
                    asked = (column, column + shift +
                             sum(size for end, size in places
                                 if end <= column))
                elif mark in '({[':
                    moved = shift + sum(size for end, size in places
                                        if end <= column)
                    opened.append((column, column + moved))
                elif mark in ')}]' and opened:
                    opened.pop()
            lines.append(fresh)

        return '\n'.join(lines)

    def comment(self, text):
        """A comment's text, its names without prefixes and tags."""
        text = NAME.sub(lambda found: re.sub(r'_pure$', '', found.group(1)),
                        text)
        text = re.sub(r'\bdj_internal_math_(\w+?)_(?:f|ldbl)\b',
                      lambda found: 'pair' if found.group(1) == 'pair'
                      else STRUCTS.get(found.group(1), found.group(1)), text)

        text = re.sub(r'\b(?:FLT|LDBL)_(\w+)', lambda found:
                      LIMITS.get(found.group(1), found.group(0))
                      .replace('limits::', '').replace('(max)', 'max')
                      .replace('(min)', 'min'), text)

        return text.replace('dj_math_umax', 'widest_unsigned')


def fitted(body):
    """A body whose long lines, made so by longer names, are broken again: an
    initializer goes below its =, a comparison below its operator."""
    lines = body.split('\n')
    for at in range(len(lines)):
        if len(lines[at]) <= 80:
            continue
        test = re.match(r'( +if \()(.*? (?:<|<=|>|>=|==))( )', lines[at])
        if test:
            lines[at] = '%s%s\n%s%s' % (
                test.group(1), test.group(2), ' ' * len(test.group(1)),
                lines[at][test.end():])
            continue
        # up to the line the declaration starts on
        first = at
        while first >= 0 and not re.match(r' +[\w:<>][\w:<> ]* = ',
                                          lines[first]):
            first -= 1
            if first < 0 or lines[first].endswith((';', '{', '}')):
                raise Unexpected('a line past 80 columns: ' + lines[at])
        start = re.match(r'( +)[\w:<>][\w:<> ]*? += ', lines[first])
        indent = ' ' * (len(start.group(1)) + 4)
        back = start.end() - len(indent)
        last = first
        while not lines[last].endswith(';'):
            last += 1
            lines[last] = lines[last][min(
                back, len(lines[last]) - len(lines[last].lstrip(' '))):]
        lines[first] = '%s =\n%s%s' % (
            re.sub(r' +', ' ', lines[first][len(start.group(1)):start.end()])
            .rstrip(' =').join((start.group(1), '')),
            indent, lines[first][start.end():])
    body = '\n'.join(lines)
    if any(len(line) > 80 for line in body.split('\n')):
        raise Unexpected('a line past 80 columns')

    return body


def refill(comment, indent=''):
    """A comment's paragraphs, filled again to 80 columns: // name first,
    then its text, the first line indented."""
    lines = [line[2:] for line in comment.rstrip('\n').split('\n')]
    out = []
    if lines and re.fullmatch(r' [a-z]\w*', lines[0]):
        out.append(indent + '//' + lines.pop(0))
    text = ' '.join(line.strip() for line in lines).strip()
    if text:
        filled = textwrap.wrap(('  ' if out else '') + text,
                               77 - len(indent), break_on_hyphens=False,
                               break_long_words=False)
        out += [indent + '// ' + line for line in filled]

    return '\n'.join(out) + '\n' if out else ''


def write_function(writer, found, name, family):
    """One function in re_std's shape."""
    comment, result, _, parameters, body = found.groups()
    comment = writer.comment(comment)
    short = re.sub(r'_pure$', '', name)
    if not comment:
        comment = '// %s\n//   %s, by the kernels above.\n' % (
            short, 'its value in a constant expression'
            if name.endswith('_pure') else 'as its name says')
    body = drop_fused(body)
    if name == 'sqrt_unit':
        # a test of the precision, which a template cannot give #if
        body, count = re.subn(
            r'#if \(FLT_MANT_DIG < 64\)\n    (return .*;)\n#else\n',
            r'    if (d_internal_math_precision_f() < 64)\n    {\n        \1\n'
            r'    }\n\n', body)
        body = re.sub(r'#endif  // FLT_MANT_DIG < 64\n', '', body)
        if count != 1:
            raise Unexpected('sqrt_unit without its test of the precision')
        # its reason goes with it: precision() is a function for that
        body, count = re.subn(
            r'The precision is\n    // tested by the preprocessor(?:.*\n)*?'
            r'.*\(C4127\)\.\n', 'The\n    // precision is asked of a '
            'function, since MSVC warns of a constant\n    // condition '
            '(C4127).\n', body)
        if count != 1:
            raise Unexpected('sqrt_unit without its reason for the #if')
    if '#' in re.sub(r'//.*|"[^"\n]*"', '', body):
        raise Unexpected('a conditional inside ' + name)
    body = fitted(writer.rewrite(body, family))
    if re.search(r'\blimits::', body):
        body = '    typedef numeric_limits<Float> limits;\n\n' + body
    head = 'template<typename Float>\nRE_STD_CONSTEXPR_CPP14\n' if family \
        else 'RE_STD_CONSTEXPR_CPP14 inline\n'

    listed = '\n' + writer.rewrite(parameters, family) if parameters else ''

    return '%s%s%s\n%s(%s)\n{\n%s}\n' % (
        refill(comment), head, writer.rewrite(result, family), short, listed,
        body)


def write_struct(writer, found, name, family):
    """One struct in re_std's shape."""
    comment, _, body = found.groups()
    comment = writer.comment(comment)

    return '%s%sstruct %s\n{\n%s};\n' % (
        refill(comment),
        'template<typename Float>\n' if family else '',
        STRUCTS.get(name, name),
        writer.rewrite(body, family).replace(' limits::',
                                             ' numeric_limits<Float>::')
        .replace('(limits::', '(numeric_limits<Float>::'))


def banner(name, files, text, date):
    """A generated header's banner."""
    rule = '*' * 79
    title = '* djinterp [re_std]'
    lines = ['/' + rule, title + name.rjust(80 - len(title)), '*',
             "* cmath module, a kernel header:"]
    body = [
        text[0].upper() + text[1:] + ', in pure arithmetic, for constant '
        'expressions.',
        'GENERATED by scripts/re_std/port_math_kernels.py from djinterp\'s '
        'math module (' + ', '.join(files) + '): edit those and run the '
        'script, not this file.',
        'Each function is computed once, in long double, as a pair high + '
        'low whose sum is right to well past the last place, and round_pair '
        'rounds that sum once to the type asked for. So a float, a double '
        'and a long double come from one kernel, and each is the correctly '
        'rounded value but where the exact one lies within the kernel\'s '
        'error of a midpoint.',
        'What re_std calls these in is a constant expression and nothing '
        'else, where the C library cannot be called: at run time its '
        'functions are the library\'s. They compile at every level and are '
        'constexpr from C++14, whose rules a loop needs.']
    for paragraph in body:
        lines += ['* ' + line for line in textwrap.wrap(
            '  ' + paragraph, 78, break_on_hyphens=False,
            break_long_words=False)] + ['*']
    lines += ['* HOW TO USE', '* ----------',
              "*   Not included by a program: the module's headers include it.",
              '*', '* OPTIONS', '* -------',
              '*   None: nothing in this header is chosen at run time.',
              '*', '* CONFIGURATION', '* -------------',
              '*   None: no knob of its own changes it. The language level '
              'config.hpp finds', '* chooses what it declares.', '*', '*',
              '* requires:  C++98 <--> C++26',
              '* path:      /' + TARGET + name, '* link(s):   TBA']
    author = "* author(s): Samuel 'teer' Neal-Blim"
    lines += [author + ('created: ' + date).rjust(80 - len(author)),
              '*' + ('revised: ' + date).rjust(79), rule + '/']

    return '\n'.join(lines) + '\n'


PRELUDE = '''// widest_unsigned
//   type: the widest unsigned integer the build can spell.
#if RE_STD_HAS_LONG_LONG
    RE_STD_LONG_LONG_DIAG_PUSH

    typedef unsigned long long widest_unsigned;

    RE_STD_LONG_LONG_DIAG_POP
#else
    typedef unsigned long widest_unsigned;
#endif  // RE_STD_HAS_LONG_LONG

// limb_bits
//   function: the bits of widest_unsigned.
RE_STD_CONSTEXPR_CPP14 inline
int
limb_bits()
{
    return static_cast<int>(sizeof(widest_unsigned) * 8u);
}

// long_limits
//   type: the limits of the type the shared kernels compute in.
typedef numeric_limits<long double> long_limits;

// precision
//   function: the bits of a type's fraction.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
int
precision()
{
    return numeric_limits<Float>::digits;
}

// float_pair
//   struct: a value as an unevaluated sum, high + low, the low part below the
// high part's rounding.
template<typename Float>
struct float_pair
{
    Float high;
    Float low;
};

// long_pair
//   type: the pair the shared kernels compute in.
typedef float_pair<long double> long_pair;

// next_up, next_down
//   function: the value next above or below, for a value inside the range.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
next_up(
    Float _value
)
{
    return internal::constant_neighbour(_value,
                                        true);
}

template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
next_down(
    Float _value
)
{
    return internal::constant_neighbour(_value,
                                        false);
}

// pow2
//   function: 2 to a power, exactly.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
pow2(
    int _power
)
{
    return internal::constant_power_of_two<Float>(_power);
}

// veltkamp
//   function: Veltkamp's constant, 2 to half the type's precision, rounded up,
// plus one: it splits a value into halves whose products are exact.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
veltkamp()
{
    return kernel::pow2<Float>((numeric_limits<Float>::digits + 1) / 2) +
           static_cast<Float>(1);
}
'''


def aligned(includes):
    """Some #include lines, their comments in one column."""
    halves = [line.split('  // ') for line in includes]
    wide = max(len(half[0]) for half in halves)

    return ['%s  // %s' % (half[0].ljust(wide), half[1]) for half in halves]


def write_part(part, items, wanted, writer, date):
    """One header's text."""
    name, files, others, text = part
    chosen = {}
    sections = []
    for source in files:
        for kind, found in items[source]:
            if kind == 'heading':
                sections.append((found.group(1), found.group(2), []))
                continue
            if kind == 'function':
                if not NAME.fullmatch(found.group(3)):
                    continue
                short, tag = bare(found.group(3))
                family = short in writer.families
                first = family or short in PLAIN
                if short not in wanted[kind] or \
                        tag != ('f' if first else 'ldbl'):
                    continue
                piece = write_function(writer, found, short, family)
            else:
                short, _, tag = found.group(2).rpartition('_')
                family = short in FAMILY_STRUCTS
                first = family or short == 'wide'
                if short == 'pair' or short not in wanted[kind] or \
                        tag != ('f' if first else 'ldbl'):
                    continue
                piece = write_struct(writer, found, short, family)
            if (kind, short) in chosen:
                continue
            chosen[(kind, short)] = True
            if not sections:
                sections.append(('Kernels', '', []))
            sections[-1][2].append(piece)
    sections = [section for section in sections if section[2]]
    titles = [section[0].upper() for section in sections]
    if name == 'kernel_exact.hpp':
        titles.insert(0, 'WHAT THE KERNELS STAND ON')
        sections.insert(0, ('', '', [PRELUDE]))
    body = []
    for number, (title, section) in enumerate(zip(titles, sections), 1):
        body.append('\n//%s\n// %d.  %s\n//%s\n' % ('=' * 78, number, title,
                                                    '=' * 78))
        if section[1]:
            body.append(refill(writer.comment(section[1])))
        body.append('\n'.join(section[2]))
    guard = 'RE_STD_CMATH_' + re.sub(r'\W', '_', name).upper()
    includes = ['#include "../../config.hpp"  // RE_STD_* configuration',
                '#include "./cmath_internal.hpp"  // constant_signbit, '
                'numeric_limits',
                '#include "./manipulation.hpp"    // constant_neighbour'] \
        if not others else \
        aligned(['#include "../../config.hpp"  // RE_STD_* configuration'] +
                ['#include "./%s"  // %s' % (other, HOLDS[other])
                 for other in others])
    table = '\n'.join('%d.  %s\n    %s' % (number, title, '-' * len(title))
                      for number, title in enumerate(titles, 1))

    return ('%s\n/*\nTABLE OF CONTENTS\n=================\n%s\n*/\n\n'
            '#ifndef %s\n#define %s 1\n\n// re_std\n%s\n\n\n'
            'namespace re_std\n{\n\nnamespace internal\n{\n\n// kernel\n'
            '//   namespace: the elementary functions in pure '
            'arithmetic.\nnamespace kernel\n{\n%s\n}  // kernel\n\n'
            '}  // internal\n\n}  // re_std\n\n\n#endif  // %s\n'
            % (banner(name, files, text, date), table, guard, guard,
               '\n'.join(includes), '\n'.join(body), guard))


def main():
    """Reads the math module and writes re_std's kernel headers."""
    parser = argparse.ArgumentParser(description='Port the math kernels.')
    parser.add_argument('--tree', default=os.path.join(HERE, '..', '..'))
    parser.add_argument('--out')
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--date',
                        default=datetime.date.today().strftime('%Y.%m.%d'))
    options = parser.parse_args()
    out = options.out or os.path.join(options.tree, TARGET)
    items, functions = {}, {}
    try:
        for part in PARTS:
            for source in part[1]:
                items[source] = read_items(os.path.join(options.tree, SOURCE,
                                                        source))
        # the long double texts, to compare the float ones with
        others = ['real/exponential/exponential_ldbl.h', 'real/power_ldbl.h']
        read = dict(items)
        for source in others:
            read[source] = read_items(os.path.join(options.tree, SOURCE,
                                                   source))
        for found in [item[1] for listed in read.values() for item in listed
                      if item[0] == 'function']:
            # the double's own, and the faces C++ overloads, are not taken
            if not NAME.fullmatch(found.group(3)):
                continue
            short, tag = bare(found.group(3))
            functions.setdefault(short, {})[tag] = found
        writer = Writer(functions)
        names = reached(functions)
        for name in sorted(names & writer.families):
            texts = functions[name]
            if name not in DIFFER and neutral(texts['f'].group(5)) != \
                    neutral(texts['ldbl'].group(5)):
                raise Unexpected('the float and long double texts of %s '
                                 'differ' % name)
        used = set()
        for name in names:
            text = functions[name].get('f') or functions[name]['ldbl']
            for group in (2, 4, 5):
                used.update(re.findall(r'\bdj_internal_math_(\w+?)_(?:f|ldbl)'
                                       r'\b', text.group(group) or ''))
        # a struct may hold others
        for listed in items.values():
            for kind, found in listed:
                if kind == 'struct' and \
                        found.group(2).rpartition('_')[0] in used:
                    used.update(re.findall(
                        r'\bdj_internal_math_(\w+?)_(?:f|ldbl)\b',
                        found.group(3)))
        wanted = {'function': names, 'struct': used}
        written = {part[0]: write_part(part, items, wanted, writer,
                                       options.date) for part in PARTS}
        # longer names move what && and || line up with
        operators = fixer(options.tree, 'bool_operators')
        blanks = fixer(options.tree, 'blank_lines')
        written = {name: blanks.fix(operators.align(text)[0])[0]
                   for name, text in written.items()}
        # the lines before the last #endif, which that fixer leaves to
        # whatever generates a header
        written = {name: re.sub(r'\n+(#endif  // \w+\n)\Z', r'\n\n\n\1', text)
                   for name, text in written.items()}
    except (OSError, Unexpected) as problem:
        print('port_math_kernels: %s' % problem, file=sys.stderr)

        return 2

    changed = 0
    for name, text in written.items():
        path = os.path.join(out, name)
        before = ''
        if os.path.exists(path):
            with open(path, encoding='utf-8') as handle:
                before = handle.read().replace('\r\n', '\n')
        # a new date alone is no change
        dates = re.compile(r'(created|revised): \d{4}\.\d\d\.\d\d')
        if dates.sub('', before) == dates.sub('', text):
            continue
        changed += 1
        if not options.check:
            with open(path, 'w', encoding='utf-8', newline='\n') as handle:
                handle.write(text)
    print('port_math_kernels: %d functions, %d headers, %d %s'
          % (len(names), len(written), changed,
             'differ' if options.check else 'written'))

    return 1 if options.check and changed else 0


if __name__ == '__main__':
    sys.exit(main())
