#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                         port_math_kernels.py
#
# Writes re_std's elementary-function kernels, kernel_*.hpp in inc/re_std/cpp's
# cmath and complex, from djinterp's math module. re_std includes nothing of
# djinterp's, so it takes a copy; made by a script, the copy is made again when
# a kernel there changes, and is not edited here.
#   FOR <cmath>, the pure bodies, which a constant expression takes.
#   What is taken is what twenty-four functions need, from sin to pow: each
# one's pure body, and every function and struct that body reaches. The math
# module writes a family's text once for float, double and long double, so its
# float text becomes a template here, after a check that the long double text
# is the same; the kernels in long double alone stay plain functions.
#   What is left behind: the fused multiply-adds, which no constant
# expression takes and re_std calls the kernels in nothing else; and the
# double family's own faster paths, whose results the shared kernels give too.
#   FOR <complex>, both bodies. The math module has each kernel in four copies,
# one in pure arithmetic and one on the C library for each of three families;
# the script checks that they are one text and writes it once, as a template
# over the real functions it calls. Where that text is wrong it is mended on the
# way: COMPLEX_MENDS says how and why.
#
#   usage:   python3 -I scripts/re_std/port_math_kernels.py [options]
#   options: --tree DIR   the tree (default: the one this script is in)
#            --out DIR    where cmath's headers go, and complex's beside them
#                         (default: the tree's cmath/)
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
COMPLEX_TARGET = 'inc/re_std/cpp/complex/'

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
# names that windows.h defines as macros, and what they are here
MACROS = {'near': 'nearest', 'far': 'farther', 'small': 'lesser'}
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

# the complex numbers' text. The math module has each function's kernel four
# times over, one text with the real functions of its half: in pure arithmetic,
# in long double, and on the C library, once for each family. Here it is one
# template, told by its first parameter, Real, whose real functions it calls
COMPLEX_SOURCE = 'complex/'
COMPLEX_FILES = ('complex_arith.h', 'complex_kernels_pure.h',
                 'complex_kernels_pure_functions.h',
                 'complex_kernels_lib_f.h', 'complex_kernels_lib_dbl.h',
                 'complex_kernels_lib_ldbl.h')
COMPLEX_NAME = re.compile(r'\bd_(?:internal_)?complex_(\w+?)(_kernel)?'
                          r'(_pure|_lib)?_(f|dbl|ldbl)\b')
COMPLEX_FUNCTION = re.compile(
    r'^((?://.*\n)*)(?:D_CONSTEXPR_CPP14_INLINE|D_MATH_FN_KERNEL|D_INLINE) '
    r'(.+)\n(d_\w+)\((?:void|\n((?: .*\n)*?))\)\n\{\n((?:.*\n)*?)\}\n',
    re.M)
COMPLEX_STRUCT = re.compile(
    r'^((?://.*\n)+)struct dj_internal_complex_(\w+)_(f|ldbl)\n\{\n'
    r'((?:.*\n)*?)\};\n', re.M)
# the headers written: a name, what it holds, its sections - a title, how its
# functions are written, their names - and what it includes. 'part' is a
# helper, a template over Float; 'kernel' one over Real and Float; 'constant'
# a function in long double alone, for constant expressions
COMPLEX_PARTS = [
    ('kernel_parts.hpp', 'the two parts of a complex number, and what every '
     'kernel does with them',
     [('THE PARTS', 'part', ('make', 'is_inf', 'two_sum', 'finite')),
      ('SCALING', 'part', ('exponent', 'magnitude_exponent', 'scaled_by')),
      ('WHOLE OPERATIONS', 'part', ('neg', 'mul_real', 'turned', 'unturned',
                                    'swapped', 'unit_or_zero',
                                    'zero_if_nan'))],
     ['../cmath/cmath_internal.hpp', '../cmath/kernel_exact.hpp']),
    ('kernel_exponential.hpp', 'the exponential, the logarithm, the square '
     'root and the power',
     [('THE EXPONENTIAL AND THE LOGARITHM', 'kernel',
       ('exp_times', 'exp', 'log_modulus', 'log')),
      ('THE SQUARE ROOT', 'kernel', ('sqrt',)),
      ('THE POWER', 'kernel', ('cispi', 'turn', 'pow'))],
     ['complex_internal.hpp']),
    ('kernel_hyperbolic.hpp', 'the hyperbolic and the circular functions, and '
     'their inverses',
     [('THE HYPERBOLIC FUNCTIONS', 'kernel',
       ('cosh_sinh_times', 'sinh', 'cosh', 'tanh')),
      ('THEIR INVERSES', 'kernel',
       ('half_excess', 'hard_work', 'hard_work_of', 'log_large', 'asinh',
        'acos', 'acosh', 'one_less_squares', 'atanh')),
      ('THE CIRCULAR FUNCTIONS', 'kernel',
       ('sin', 'cos', 'tan', 'asin', 'atan'))],
     ['complex_internal.hpp', 'kernel_exponential.hpp']),
    ('kernel_constant.hpp', 'the power and the decimal logarithm of a constant '
     'expression, their parts carried as pairs',
     [('A PAIR INTO THE RANGE', 'constant',
       ('scale_pair', 'log_modulus_pair')),
      ('A POWER', 'constant', ('pow_general',)),
      ('A WHOLE POWER', 'constant',
       ('power', 'pair_dot', 'pair_negated', 'pair_over', 'power_times',
        'power_inverse', 'power_rescaled', 'pow_int_pairs', 'pow_int')),
      ('THE DECIMAL LOGARITHM', 'constant',
       ('times_pair', 'arg_pair', 'log_in', 'log10'))],
     ['complex_internal.hpp', 'real_functions.hpp', 'kernel_exponential.hpp',
      '../cmath/kernel_power.hpp', '../cmath/kernel_trigonometric.hpp'])]
# what those #includes say they are for
COMPLEX_HOLDS = {
    '../cmath/cmath_internal.hpp': 'libm, numeric_limits',
    '../cmath/kernel_exact.hpp': 'two_sum, product_exact, round_pair',
    '../cmath/kernel_power.hpp': 'the pairs of the logarithm',
    '../cmath/kernel_trigonometric.hpp': 'the pairs of the angle',
    'complex_internal.hpp': 'complex_parts, complex_divide',
    'real_functions.hpp': 'constant_real',
    'kernel_exponential.hpp': 'exp, log'}
# what complex_internal.hpp has, by the math module's names or a mend's
COMPLEX_OURS = {'mul': 'complex_multiply', 'div': 'complex_divide',
                'times': 'complex_times', 'stretched': 'complex_stretched'}
# what the kernels ask of Real, by the math module's names
REAL = ('acos asin atan atan2 atanh cos cosh exp floor hypot log log1p log10 '
        'log2 pow sin sinh sqrt tan tanh').split()
# structs whose short names would mislead
COMPLEX_STRUCTS = {'power': 'whole_power'}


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

    TOKENS = re.compile(r'(?:struct )?dj_internal_math_\w+|dj_math_umax|'
                        r'\bd_(?:internal_)?math_\w+|\bfloat\b|'
                        r'\b(?:near|far|small)\b|'
                        r'\b(?:FLT|LDBL)_[A-Z_]+\b')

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
        if text in MACROS:
            return MACROS[text]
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
            for found in self.TOKENS.finditer(code):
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


def complex_neutral(text):
    """A kernel's text with its family and its half taken out: what is left
    where the target keeps excess precision, long double's pairs, only the
    float and double families have."""
    text = re.sub(r'(?m)^#if D_MATH_\w+_EVAL_WIDE\n(?:.*\n)*?#else.*\n'
                  r'((?:.*\n)*?)#endif.*\n', r'\1', text)
    text = re.sub(r'//.*', '', text)
    text = re.sub(r'\bd_internal_complex_real_(\w+?)_ldbl\b', r'REAL_\1', text)
    text = re.sub(r'\bd_(?:internal_)?math_(%s)(?:_pure)?_(?:f|dbl|ldbl)\b'
                  % '|'.join(REAL), r'REAL_\1', text)
    text = re.sub(r'(?:_kernel)?(?:_pure|_lib)?_(?:f|dbl|ldbl)\b', '_T', text)
    text = re.sub(r'\b(?:FLT|DBL|LDBL)_', 'T_', text)
    text = re.sub(r'\b(?:long double|double|float)\b', 'T', text)

    return re.sub(r'\s+', '', text)


class ComplexWriter(Writer):
    """Rewrites the complex kernels, on the real ones already written."""

    TOKENS = re.compile(r'(?:struct )?dj_(?:internal_)?(?:math|complex)_\w+|'
                        r'dj_math_umax|\bd_(?:internal_)?(?:math|complex)_\w+|'
                        r'\bfloat\b|\b(?:near|far|small)\b|'
                        r'\b(?:FLT|LDBL)_[A-Z_]+\b')

    def __init__(self, functions):
        Writer.__init__(self, functions)
        self.kinds = {name: kind for part in COMPLEX_PARTS
                      for _, kind, names in part[2] for name in names}

    def token(self, found, family):
        """The replacement of one token of the source."""
        text = found.group(0)
        own = 'Float' if family else 'long double'
        real = 'Real' if family else 'constant_real'
        called = COMPLEX_NAME.fullmatch(text)
        if called:
            name, _, _, tag = called.groups()
            of = own if tag == 'f' else 'long double'
            if name.startswith('real_'):
                return real + '::' + name[5:]
            if name in ('pow_general', 'pow_int') and family:
                return real + '::' + name
            if name == 'product':
                return 'complex_kernel::product<%s>' % of
            if name in COMPLEX_OURS:
                return 'internal::%s<%s>' % (COMPLEX_OURS[name], of)
            # what the prelude has, each with a faster half for run time
            kind = 'part' if name in ('abs', 'copysign', 'scale') \
                else self.kinds.get(name)
            if not kind:
                raise Unexpected('no place for ' + text)

            return 'complex_kernel::' + name + (
                '<%s>' % {'part': of, 'kernel': real}[kind]
                if kind != 'constant' else '')
        held = re.fullmatch(r'(?:struct )?dj_(internal_)?complex_(?:(\w+)_)?'
                            r'(f|ldbl)', text)
        if held:
            name = held.group(2)
            of = own if held.group(3) == 'f' else 'long double'
            if not name:
                return 'complex_parts<Float>' if of == 'Float' else \
                    'long_parts'

            return COMPLEX_STRUCTS.get(name, name) + (
                '<%s>' % of if self.kinds[name] != 'constant' else '')
        called = NAME.fullmatch(text)
        if called:
            name, tag = called.groups()
            of = own if tag == 'f' else 'long double'
            name = re.sub(r'_pure$', '', name)
            if name in REAL:
                return real + '::' + name
            if name in ('pow2', 'abs'):
                return 'complex_kernel::%s<%s>' % (name, of)
        put = Writer.token(self, found, family)
        # the real kernels' own structs are in their namespace
        if text.startswith(('struct dj_internal_math', 'dj_internal_math')):
            put = 'kernel::' + put

        return put.replace('long_limits::', 'kernel::long_limits::')

    def comment(self, text):
        """A comment's text, its names without prefixes and tags."""
        text = COMPLEX_NAME.sub(
            lambda found: re.sub(r'^real_', '', found.group(1)), text)
        text = re.sub(r'\bdj_internal_complex_(\w+?)_(?:f|ldbl)\b',
                      lambda found: COMPLEX_STRUCTS.get(found.group(1),
                                                        found.group(1)), text)
        text = Writer.comment(self, text)
        # rulings, and sections of files re_std has not
        gap = r'(?:\s|//)+'
        number = gap + r'[\d.]+'
        part = r'(?:[a-z_]+\.h\'s' + gap + ')?section[s]?' + number + \
            '(?:' + gap + 'to' + number + ')?'

        return re.sub(gap + r'\((?:S\d+|' + part + r')\)', '', text)


def broken(line):
    """A long line in two or more: after the outermost comma or operator that
    leaves both halves short, the second below what it stands beside; or after
    the first parenthesis that does."""
    indent = len(line) - len(line.lstrip(' '))
    ends = re.compile(r'(?:,| [-+*/<>?]| &&| \|\|| [<>=]=)$')
    opened, places = [], []
    for column, mark in enumerate(line):
        if mark == '(':
            opened.append(column + 1)
            places.append((len(opened) + 20, column + 1, indent + 4))
        elif mark == ')':
            opened = opened[:-1]
        elif mark == ' ' and indent < column < len(line) - 1 and \
                ends.search(line[:column]):
            places.append((len(opened), column + 1,
                           opened[-1] if opened else indent + 4))
    for _, at, below in sorted(places, key=lambda place: (place[0],
                                                          -place[1])):
        halves = [line[:at].rstrip(' '), ' ' * below + line[at:].lstrip(' ')]
        if len(halves[0]) <= 80 and len(halves[1]) <= 80:
            return '\n'.join(halves)

    return None


def hung(lines, at):
    """The lines with the arguments line at stands among moved below their
    call's parenthesis, one step in from the call's own line."""
    column = len(lines[at]) - len(lines[at].lstrip(' '))
    first = at - 1
    while first >= 0 and lines[first][column - 1:column] != '(':
        first -= 1
    if first < 0:
        raise Unexpected('a line past 80 columns: ' + lines[at])
    call = lines[first]
    inner = len(call) - len(call.lstrip(' ')) + 4
    last = first + 1
    while last < len(lines) and lines[last] and \
            len(lines[last]) - len(lines[last].lstrip(' ')) >= column:
        last += 1

    return lines[:first] + [call[:column], ' ' * inner + call[column:]] + \
        [line[column - inner:] for line in lines[first + 1:last]] + lines[last:]


def fitted(body):
    """A body whose long lines, made so by longer names, are broken again: an
    initializer goes below its =, a comparison below its operator."""
    lines = body.split('\n')
    # each round leaves fewer long lines; the last check says if any is left
    for _ in range(4 * len(lines)):
        long = [at for at, line in enumerate(lines) if len(line) > 80]
        if not long:
            break
        at = long[0]
        test = re.match(r'( +if \()(.*? (?:<|<=|>|>=|==))( )', lines[at])
        if test:
            lines[at:at + 1] = [
                test.group(1) + test.group(2),
                ' ' * len(test.group(1)) + lines[at][test.end():]]
            continue
        # up to the line the declaration starts on
        first = at
        while first >= 0 and not re.match(r' +[\w:<>][\w:<> ]* = ',
                                          lines[first]):
            first -= 1
            if first < 0 or not lines[first] or \
                    lines[first].endswith((';', '{', '}', '=')):
                first = -1
        if first < 0:
            halves = broken(lines[at])
            lines = lines[:at] + halves.split('\n') + lines[at + 1:] \
                if halves else hung(lines, at)
            continue
        start = re.match(r'( +)[\w:<>][\w:<> ]*? += ', lines[first])
        indent = ' ' * (len(start.group(1)) + 4)
        back = start.end() - len(indent)
        last = first
        while not lines[last].endswith(';'):
            last += 1
            lines[last] = lines[last][min(
                back, len(lines[last]) - len(lines[last].lstrip(' '))):]
        lines[first:first + 1] = [
            start.group(1) + re.sub(
                r' +', ' ', lines[first][len(start.group(1)):start.end()])
            .rstrip(' =') + ' =', indent + lines[first][start.end():]]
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


def banner(name, files, text, date, module='cmath', target=TARGET):
    """A generated header's banner: text is what it holds, or the paragraphs
    themselves."""
    rule = '*' * 79
    title = '* djinterp [re_std]'
    lines = ['/' + rule, title + name.rjust(80 - len(title)), '*',
             "* %s module, a kernel header:" % module]
    body = text if files is None else [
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
              '* path:      /' + target + name, '* link(s):   TBA']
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


COMPLEX_PRELUDE = '''// complex_parts
//   struct: a complex number to the kernels, the real part first: the layout
// of Float[2].
template<typename Float>
struct complex_parts
{
    Float part[2];
};

// long_parts
//   type: the parts a constant expression's kernels compute in.
typedef complex_parts<long double> long_parts;

// pow2
//   function: 2 to a power, exactly, for a power whose result is normal.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
pow2(
    int _power
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_power_of_two<Float>(_power)
        : internal::libm::ldexp(static_cast<Float>(1), _power);
}

// abs
//   function: a value's magnitude, +0 for either zero.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
abs(
    Float _x
)
{
    const Float zero = static_cast<Float>(0);

    return re_std::is_constant_evaluated()
        ? ((_x < zero) ? -_x : ((_x == zero) ? zero : _x))
        : internal::libm::fabs(_x);
}

// copysign
//   function: a value's magnitude with another's sign, a zero's and a NaN's
// among them.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
copysign(
    Float _x,
    Float _sign
)
{
    return re_std::is_constant_evaluated()
        ? ((internal::constant_signbit(_x) ==
            internal::constant_signbit(_sign)) ? _x : -_x)
        : internal::libm::copysign(_x, _sign);
}

// scale
//   function: _x * 2 to the _power, rounded once: in steps that neither
// overflow nor underflow before the last, or by the C library's ldexp.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
Float
scale(
    Float _x,
    int   _power
)
{
    typedef numeric_limits<Float> limits;

    const int highest = limits::max_exponent - 1;
    const int lowest  = limits::min_exponent - 1;
    Float     value   = _x;
    int       left    = _power;

    if (left == 0)
    {
        return _x;
    }

    if (!re_std::is_constant_evaluated())
    {
        return internal::libm::ldexp(_x, _power);
    }

    // whole steps while more than one is left
    while (left > highest)
    {
        value = value * complex_kernel::pow2<Float>(highest);
        left  = left - highest;
    }

    while (left < lowest)
    {
        value = value * complex_kernel::pow2<Float>(lowest);
        left  = left - lowest;
    }

    return value * complex_kernel::pow2<Float>(left);
}

// split_product
//   function: _a * _b exactly, as high + low, by Dekker's product, each factor
// split by Veltkamp's constant. The factors are within 2^(max_exponent / 2 -
// digits) in magnitude and their product, where it is not 0, at least
// 2^(min_exponent + 2 digits), so that the low part is exact.
template<typename Float>
RE_STD_CONSTEXPR_CPP14
kernel::float_pair<Float>
split_product(
    Float _a,
    Float _b
)
{
    const Float split =
        complex_kernel::pow2<Float>((numeric_limits<Float>::digits + 1) / 2) +
        static_cast<Float>(1);
    const Float ta   = split * _a;
    const Float a_hi = ta - (ta - _a);
    const Float a_lo = _a - a_hi;
    const Float tb   = split * _b;
    const Float b_hi = tb - (tb - _b);
    const Float b_lo = _b - b_hi;

    kernel::float_pair<Float> result = { _a * _b, static_cast<Float>(0) };

    result.low = ((((a_hi * b_hi) - result.high) + (a_hi * b_lo)) +
                  (a_lo * b_hi)) +
                 (a_lo * b_lo);

    return result;
}

// run_time_product
//   function: split_product at run time: by a fused multiply-add where the
// target has one, whose compiler may fuse split_product's own steps, and by
// split_product elsewhere.
template<typename Float>
kernel::float_pair<Float>
run_time_product(
    Float _a,
    Float _b
)
{
    return complex_kernel::split_product<Float>(_a, _b);
}

#if RE_STD_HAS_FUSED_FLOAT

    template<>
    inline
    kernel::float_pair<float>
    run_time_product<float>(
        float _a,
        float _b
    )
    {
        kernel::float_pair<float> result = { _a * _b, 0.0f };

        result.low = __builtin_fmaf(_a, _b, -result.high);

        return result;
    }

#endif  // RE_STD_HAS_FUSED_FLOAT

#if RE_STD_HAS_FUSED_DOUBLE

    template<>
    inline
    kernel::float_pair<double>
    run_time_product<double>(
        double _a,
        double _b
    )
    {
        kernel::float_pair<double> result = { _a * _b, 0.0 };

        result.low = __builtin_fma(_a, _b, -result.high);

        return result;
    }

#endif  // RE_STD_HAS_FUSED_DOUBLE

// product
//   function: _a * _b exactly, as high + low (split_product, whose factors
// they are).
template<typename Float>
RE_STD_CONSTEXPR_CPP14
kernel::float_pair<Float>
product(
    Float _a,
    Float _b
)
{
    return re_std::is_constant_evaluated()
        ? complex_kernel::split_product<Float>(_a, _b)
        : complex_kernel::run_time_product<Float>(_a, _b);
}
'''

# the knobs before the namespace of the header that holds that text
COMPLEX_KNOBS = r'''
// RE_STD_EVALUATES_WIDE
//   constant: 1 where the target evaluates float or double wider than its
// type, as a 32-bit x87 does, or cannot say. A sum there is not rounded to the
// type, which the exact products need: they are taken in long double's.
#ifndef RE_STD_EVALUATES_WIDE
    #if !defined(__FLT_EVAL_METHOD__)
        #define RE_STD_EVALUATES_WIDE 0
    #elif ( (__FLT_EVAL_METHOD__ == 0) ||                                      \
            (__FLT_EVAL_METHOD__ >= 16) )
        #define RE_STD_EVALUATES_WIDE 0
    #else
        #define RE_STD_EVALUATES_WIDE 1
    #endif
#endif  // RE_STD_EVALUATES_WIDE

// RE_STD_HAS_FUSED_FLOAT
//   constant: 1 where the target has a fused multiply-add for float.
#ifndef RE_STD_HAS_FUSED_FLOAT
    #if ( defined(__GNUC__)           &&                                       \
          ( defined(__FP_FAST_FMAF)   ||                                       \
            defined(__FMA__)          ||                                       \
            defined(__aarch64__)      ||                                       \
            defined(__riscv_flen) ) )
        #define RE_STD_HAS_FUSED_FLOAT 1
    #else
        #define RE_STD_HAS_FUSED_FLOAT 0
    #endif
#endif  // RE_STD_HAS_FUSED_FLOAT

// RE_STD_HAS_FUSED_DOUBLE
//   constant: 1 where the target has a fused multiply-add for double.
#ifndef RE_STD_HAS_FUSED_DOUBLE
    #if ( defined(__GNUC__)          &&                                        \
          ( defined(__FP_FAST_FMA)   ||                                        \
            defined(__FMA__)         ||                                        \
            defined(__aarch64__)     ||                                        \
            defined(__riscv_d) ) )
        #define RE_STD_HAS_FUSED_DOUBLE 1
    #else
        #define RE_STD_HAS_FUSED_DOUBLE 0
    #endif
#endif  // RE_STD_HAS_FUSED_DOUBLE
'''

# what the math module's text gets wrong, and is mended here until it is there:
# a kernel's name, and of each mend the text, the text in its place and how
# often it stands there. Where the old text has gone, this script stops, and the
# mend can go too
COMPLEX_MENDS = {
    # an infinite power of a real or an imaginary base: its other part is the 0
    # the turn gives, not that 0 times an infinity; and a NaN is returned, since
    # none can be computed in a constant expression
    'pow': [
        ('return d_complex_mul_real_f(c, r);',
         'return d_internal_complex_stretched_f(c, r);', 2),
        ('a * y);', 'd_internal_complex_times_f(a, y));', 1)],
    'turn': [
        ('    const float half = _a / (float)2;\n',
         '    const float nan  = d_internal_math_nan_f();\n'
         '    const float half = _a / (float)2;\n', 1),
        ('    const float r    = _a - ((float)2 * k);\n',
         '    const float r    = d_internal_complex_is_inf_f(_a)\n'
         '                           ? (float)0\n'
         '                           : (_a - ((float)2 * k));\n\n'
         '    // an infinite angle has no direction\n'
         '    if (d_internal_complex_is_inf_f(_a))\n'
         '    {\n'
         '        return d_internal_complex_make_f(nan, nan);\n'
         '    }\n', 1)],
    'cosh_sinh_times': [(
        '''\
        const float half_c = d_internal_complex_exp_times_f(ax,
                                                            _c / (float)2);
        const float half_s = d_internal_complex_exp_times_f(ax,
                                                            _s / (float)2);
''',
        '''\
        // the half taken of e^(ax/2) and not of _c or _s, half of whose
        // least value is 0, and an infinite e^(ax/2) times that a NaN
        const float h      = d_math_exp_f(ax / (float)2);
        const float half_c = (h * _c) * (h / (float)2);
        const float half_s = (h * _s) * (h / (float)2);
''', 1)]}

# comments for the functions the math module describes in another's
COMPLEX_SAYS = {
    'is_inf': 'whether a value is an infinity of either sign.',
    'neg': 'function: -_z, part by part.',
    'mul_real': 'function: _z _x, a real factor taken as itself, so that an '
                'infinite _z by a finite _x is no NaN.',
    'sin': '-i sinh(i _z): Annex G\'s definition (G.6), so that its special '
           'values are the hyperbolic sine\'s, turned.',
    'cos': 'cosh(i _z), as Annex G defines it (G.6).',
    'tan': '-i tanh(i _z), as Annex G defines it (G.6).',
    'asin': '-i asinh(i _z), by the parts exchanged (Annex G, G.6).',
    'atan': '-i atanh(i _z), by the parts exchanged (Annex G, G.6).',
    'log10': 'the decimal logarithm of _z: log_in\'s.'}


def complex_struct(writer, found, name, kind):
    """One struct of the complex kernels, its members in columns."""
    lines = writer.rewrite(found.group(4), kind != 'constant').split('\n')
    members = [re.match(r' +(.+?) +(\w+);(?: +(// .*))?$', line) or line
               for line in lines if line.strip()]
    wide = max(len(member.group(1)) for member in members)
    body = ''
    for member in members:
        if member.group(3):
            body += '    %s\n' % member.group(3)
        body += '    %s %s;\n' % (member.group(1).ljust(wide),
                                 member.group(2))

    return '%s%sstruct %s\n{\n%s};\n' % (
        refill(writer.comment(found.group(1))),
        'template<typename Float>\n' if kind != 'constant' else '',
        COMPLEX_STRUCTS.get(name, name), body)


def complex_function(writer, found, name, kind):
    """One function of the complex kernels."""
    comment, result, _, parameters, body = found.groups()
    family = kind != 'constant'
    said = COMPLEX_SAYS.get(name)
    comment = '// %s\n//   %s\n' % (name, said) if said \
        else writer.comment(comment)
    if not comment:
        raise Unexpected('no comment on ' + name)
    # a list of names stands before a text on all of them
    names = re.match(r'// ((?:\w+, )+\w+,?)\n(?:// ((?:\w+, )*\w+)\n)?',
                     comment)
    if names:
        comment = '// %s\n' % name + comment[names.end():]
    comment = re.sub(r'^// \w+\n', '// %s\n' % name, comment)
    for old, new, count in COMPLEX_MENDS.get(name, ()):
        if body.count(old) != count:
            raise Unexpected('no text to mend in ' + name)
        body = body.replace(old, new)
    body = body.replace('#if D_MATH_FLT_EVAL_WIDE\n',
                        '#if RE_STD_EVALUATES_WIDE\n')
    body = re.sub(r'#(else|endif)  // D_MATH_FLT_EVAL_WIDE\n', lambda end:
                  '#else\n' if end.group(1) == 'else'
                  else '#endif  // RE_STD_EVALUATES_WIDE\n', body)
    if 'D_MATH' in re.sub(r'//.*', '', body):
        raise Unexpected('a conditional inside ' + name)
    body = fitted(writer.rewrite(body, family))
    if re.search(r'\blimits::', body):
        body = '    typedef numeric_limits<Float> limits;\n\n' + body
    head = {'part': 'template<typename Float>\nRE_STD_CONSTEXPR_CPP14\n',
            'kernel': 'template<typename Real,\n         typename Float>\n'
                      'RE_STD_CONSTEXPR_CPP14\n',
            'constant': 'RE_STD_CONSTEXPR_CPP14 inline\n'}[kind]
    listed = writer.rewrite(parameters or '', family).rstrip('\n')
    # the parameters' names in one column again
    pairs = [re.match(r' +(.+?) +(_\w+,?)$', line).groups()
             for line in listed.split('\n') if line]
    wide = max([len(pair[0]) for pair in pairs] or [0])
    listed = ''.join('    %s %s\n' % (pair[0].ljust(wide), pair[1])
                     for pair in pairs)

    return '%s%s%s\n%s(\n%s)\n{\n%s}\n' % (
        refill(comment), head, writer.rewrite(result, family), name, listed,
        body)


def complex_texts(tree):
    """The text to port of each kernel, helper and struct, by its name."""
    read = {}
    for name in COMPLEX_FILES:
        with open(os.path.join(tree, SOURCE, COMPLEX_SOURCE, name),
                  encoding='utf-8') as handle:
            text = handle.read().replace('\r\n', '\n')
        for found in COMPLEX_FUNCTION.finditer(text):
            read.setdefault(found.group(3), found)
        for found in COMPLEX_STRUCT.finditer(text):
            read.setdefault('struct ' + found.group(2) + '_' +
                            found.group(3), found)
    texts = {}
    for part in COMPLEX_PARTS:
        for _, kind, names in part[2]:
            for name in names:
                tag = 'ldbl' if kind == 'constant' else 'f'
                if 'struct %s_%s' % (name, tag) in read:
                    texts[name] = read['struct %s_%s' % (name, tag)]
                    continue
                if kind != 'kernel':
                    options = ['d_internal_complex_%s_' % name,
                               'd_complex_%s_' % name,
                               'd_internal_complex_%s_pure_' % name]
                    held = [read[option + tag] for option in options
                            if option + tag in read]
                    if not held:
                        raise Unexpected('no function ' + name)
                    texts[name] = held[0]
                    continue
                # a kernel's texts: three families' and the pure one's
                stem = 'd_internal_complex_' + name
                held = [read.get(stem + end) for end in
                        ('_f', '_dbl')] + \
                    [read.get(stem + '_kernel_lib_ldbl',
                              read.get(stem + '_lib_ldbl')),
                     read.get(stem + '_kernel_pure_ldbl',
                              read.get(stem + '_pure_ldbl'))]
                if None in held or len(set(complex_neutral(one.group(5))
                                           for one in held)) != 1:
                    raise Unexpected('the texts of complex %s differ' % name)
                texts[name] = held[0]

    return texts


def complex_part(part, texts, writer, date):
    """One header of the complex kernels."""
    name, holds, listed, others = part
    first = name == 'kernel_parts.hpp'
    sections = [(title, [
        complex_struct(writer, texts[each], each, kind)
        if texts[each].re is COMPLEX_STRUCT
        else complex_function(writer, texts[each], each, kind)
        for each in names]) for title, kind, names in listed]
    if first:
        sections.insert(0, ('WHAT THE KERNELS STAND ON', [COMPLEX_PRELUDE]))
    titles = [title for title, _ in sections]
    body = '\n'.join('\n//%s\n// %d.  %s\n//%s\n\n%s' % (
        '=' * 78, number, title, '=' * 78, '\n'.join(pieces))
        for number, (title, pieces) in enumerate(sections, 1))
    if first:
        # the configuration comes before the namespace, and is section 1
        titles.insert(0, 'CONFIGURATION')
        body = re.sub(r'(?m)^// (\d)\.  ', lambda found: '// %d.  ' % (
            int(found.group(1)) + 1), body)
    if name == 'kernel_constant.hpp':
        about = [
            holds[0].upper() + holds[1:] + ', in long double.',
            'GENERATED by scripts/re_std/port_math_kernels.py from djinterp\'s '
            'math module (complex_kernels_pure.h, '
            'complex_kernels_pure_functions.h): edit those and run the script, '
            'not this file.',
            'What re_std calls these in is a constant expression and nothing '
            'else: they are correct to the last place or so, and a thousand '
            'times too slow for a program. At run time power.hpp and '
            'exponential.hpp have their own.']
    else:
        about = [
            holds[0].upper() + holds[1:] + '.',
            'GENERATED by scripts/re_std/port_math_kernels.py from djinterp\'s '
            'math module (' + ('complex_arith.h' if first else
                               'complex_kernels_lib_f.h, held to the texts of '
                               'the other families and of the pure half') +
            '): edit those and run the script, not this file.']
        if not first:
            about.append(
                'One text serves both halves of a function. Real, its first '
                'template parameter, has the real functions it calls: '
                'library_real the C library\'s, for run time, and '
                'constant_real cmath\'s kernels, for a constant expression, '
                'which computes in long double and rounds once.')
            about.append(
                'The algorithms are the published ones, as each comment says: '
                'Kahan\'s, and Hull, Fairgrieve and Tang\'s as FreeBSD\'s '
                'catrig.c has them. The branch cuts and the values at the '
                'zeros, the infinities and the NaNs are C\'s Annex G\'s.')
    guard = 'RE_STD_COMPLEX_' + re.sub(r'\W', '_', name).upper()
    table = '\n'.join('%d.  %s\n    %s' % (number, title, '-' * len(title))
                      for number, title in enumerate(titles, 1))
    includes = aligned(
        ['#include "../../config.hpp"  // RE_STD_* configuration'] +
        ['#include "%s%s"  // %s' % ('' if other.startswith('.') else './',
                                     other, COMPLEX_HOLDS[other])
         for other in others])
    knobs = '' if not first else '\n//%s\n// 1.  CONFIGURATION\n//%s\n%s' % (
        '=' * 78, '=' * 78, COMPLEX_KNOBS)

    return ('%s\n/*\nTABLE OF CONTENTS\n=================\n%s\n*/\n\n'
            '#ifndef %s\n#define %s 1\n\n// re_std\n%s\n\n%s\n'
            'namespace re_std\n{\n\nnamespace internal\n{\n\n'
            '// complex_kernel\n//   namespace: the complex functions on '
            'their parts.\nnamespace complex_kernel\n{\n%s\n}  // '
            'complex_kernel\n\n}  // internal\n\n}  // re_std\n\n\n'
            '#endif  // %s\n'
            % (banner(name, None, about, date, 'complex', COMPLEX_TARGET),
               table, guard, guard, '\n'.join(includes), knobs, body, guard))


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
        texts = complex_texts(options.tree)
        writer = ComplexWriter(functions)
        written.update({'../complex/' + part[0]:
                        complex_part(part, texts, writer, options.date)
                        for part in COMPLEX_PARTS})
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
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8', newline='\n') as handle:
                handle.write(text)
    print('port_math_kernels: %d functions, %d headers, %d %s'
          % (len(names) + len(texts), len(written), changed,
             'differ' if options.check else 'written'))

    return 1 if options.check and changed else 0


if __name__ == '__main__':
    sys.exit(main())
