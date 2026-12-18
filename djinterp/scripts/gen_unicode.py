#!/usr/bin/env python3
#*******************************************************************************
# djinterp [parse.lex]                                            gen_unicode.py
#
# Writes lex_unicode_data.h, the lexer's identifier and normalization tables
# (decision 38 of 2026.12.14), from two kinds of input:
#   - three files of the Unicode Character Database, in the directory given:
#     DerivedCoreProperties.txt (XID_Start, XID_Continue, UAX #31),
#     DerivedNormalizationProps.txt (NFC_QC, Full_Composition_Exclusion) and
#     UnicodeData.txt (canonical combining classes and decompositions);
#   - scripts/gen_unicode_annexes.txt, the C standards' identifier annexes:
#     C99 Annex D and its digits, C11 D.1 and D.2.
# The banner it writes names this script, the Unicode version, which
# DerivedCoreProperties.txt's first line gives, and each input's SHA-256,
# so the tables can be made again and checked.
#   usage:   python3 -I scripts/gen_unicode.py UCD_DIR > \
#                src/djinterp/modules/parse/c/lex/lex_unicode_data.h
#   exit:    0 written; 1 an input missing, unreadable or malformed
#
#
# path:      /scripts/gen_unicode.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
#                                                            revised: 2026.12.14
#*******************************************************************************
import hashlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ANNEXES = os.path.join(HERE, 'gen_unicode_annexes.txt')
SECTIONS = ('C99 D', 'C99 D digits', 'C11 D.1', 'C11 D.2')


def fail(message):
    """Says what went wrong and stops with 1."""
    sys.stderr.write('gen_unicode: %s\n' % message)
    sys.exit(1)


def read(path):
    """The file's text and its SHA-256."""
    try:
        data = open(path, 'rb').read()
    except OSError as e:
        fail(str(e))
    return data.decode('utf-8'), hashlib.sha256(data).hexdigest()


def code_points(field):
    """The code points of a UCD field: one, or a range A..B."""
    first, _, last = field.strip().partition('..')
    return range(int(first, 16), int(last or first, 16) + 1)


def property_set(text, name, value=None):
    """The code points a derived property file gives a property, or a
    property's value."""
    found = set()
    for line in text.split('\n'):
        fields = [f.strip() for f in line.split('#')[0].split(';')]
        if len(fields) < 2 or fields[1] != name:
            continue
        if value is not None and (len(fields) < 3 or fields[2] != value):
            continue
        found.update(code_points(fields[0]))
    return found


def ranges(points):
    """Sorted code points as closed ranges, adjacent ones joined."""
    out = []
    for c in sorted(points):
        if out and out[-1][1] == c - 1:
            out[-1][1] = c
        else:
            out.append([c, c])
    return out


def annexes(text):
    """Each section of the annexes' text, as a set of code points."""
    sets = dict((s, set()) for s in SECTIONS)
    section = None
    for number, line in enumerate(text.split('\n'), 1):
        line = line.split('#')[0].strip()
        if not line:
            continue
        m = re.match(r'^\[(.+)\]$', line)
        if m:
            if m.group(1) not in sets:
                fail('annexes line %d: no section %s' % (number, m.group(1)))
            section = m.group(1)
            continue
        if section is None:
            fail('annexes line %d: code points before a section' % number)
        for token in line.split():
            if not re.match(r'^[0-9A-F]{4,6}(\.\.[0-9A-F]{4,6})?$', token):
                fail('annexes line %d: %s' % (number, token))
            sets[section].update(code_points(token))
    return sets


def range_table(name, comment, rows):
    """A table of ranges, four a line."""
    out = ['// %s' % name] + comment
    out.append('static const struct dj_lex_unicode_range %s[] =' % name)
    out.append('{')
    cells = ['{0x%05X,0x%05X},' % (a, b) for a, b in rows]
    for i in range(0, len(cells), 4):
        out.append('    ' + ' '.join(cells[i:i + 4]))
    out.append('};')
    out.append('')
    return out


def row_table(kind, name, comment, rows, form):
    """A table of rows, one a line."""
    out = ['// %s' % name] + comment
    out.append('static const struct %s %s[] =' % (kind, name))
    out.append('{')
    out.extend('    ' + form % tuple(r) + ',' for r in rows)
    out.append('};')
    out.append('')
    return out


HEAD = '''
#ifndef DJINTERP_C_PARSE_LEX_UNICODE_DATA_H
#define DJINTERP_C_PARSE_LEX_UNICODE_DATA_H 1

// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
// dj_lex_unicode_range
//   struct: one closed range of code points, the element of every table.
struct dj_lex_unicode_range
{
    uint32_t first;
    uint32_t last;
};

// dj_lex_unicode_class
//   struct: a range sharing one canonical combining class.
struct dj_lex_unicode_class
{
    uint32_t first;
    uint32_t last;
    uint32_t value;
};

// dj_lex_unicode_pair
//   struct: a code point and the two it maps to or from; `second` is
// zero for a singleton decomposition.
struct dj_lex_unicode_pair
{
    uint32_t key;
    uint32_t first;
    uint32_t second;
};

// D_INTERNAL_UNICODE_VERSION
//   constant: the UCD release the tables were built from.
#define D_INTERNAL_UNICODE_VERSION "%s"
'''


def banner(version, inputs):
    """The banner: what made the file, from what, by SHA-256."""
    out = ['/' + '*' * 79,
           '* djinterp [parse.lex]%s' % 'lex_unicode_data.h'.rjust(58),
           '*',
           '* Identifier and normalization tables for lex_unicode.c.',
           '*   Auto-generated. Do not edit by hand.',
           '*   Generated by scripts/gen_unicode.py from the Unicode %s'
           % version,
           '* Character Database and scripts/gen_unicode_annexes.txt.',
           '* Inputs, by SHA-256:']
    for name, sha in inputs:
        out.append('*   %s' % name)
        out.append('*     %s' % sha)
    out += ['*',
            '*',
            '* path:      /src/djinterp/modules/parse/c/lex/lex_unicode_data.h',
            '* link(s):   TBA',
            "* author(s): Samuel 'teer' Neal-Blim                         "
            'created: 2026.09.22',
            '*' + ' ' * 60 + 'revised: 2026.12.14',
            '*' * 79 + '/']
    return out


def main():
    if len(sys.argv) != 2:
        fail('usage: gen_unicode.py UCD_DIR')
    ucd = sys.argv[1]
    core, core_sha = read(os.path.join(ucd, 'DerivedCoreProperties.txt'))
    norm, norm_sha = read(os.path.join(ucd, 'DerivedNormalizationProps.txt'))
    data, data_sha = read(os.path.join(ucd, 'UnicodeData.txt'))
    annex, annex_sha = read(ANNEXES)
    m = re.search(r'DerivedCoreProperties-(\d+\.\d+\.\d+)\.txt', core)
    if not m:
        fail('DerivedCoreProperties.txt names no version')
    version = m.group(1)

    # the combining classes and the one-level canonical decompositions
    ccc = {}
    decomposition = []
    for line in data.split('\n'):
        f = line.split(';')
        if len(f) < 6:
            continue
        cp = int(f[0], 16)
        if int(f[3]) != 0:
            ccc[cp] = int(f[3])
        if f[5] and not f[5].startswith('<'):
            parts = [int(x, 16) for x in f[5].split()]
            decomposition.append((cp, parts[0],
                                  parts[1] if len(parts) > 1 else 0))
    classes = []
    for cp in sorted(ccc):
        if classes and classes[-1][1] == cp - 1 and \
                classes[-1][2] == ccc[cp]:
            classes[-1][1] = cp
        else:
            classes.append([cp, cp, ccc[cp]])
    excluded = property_set(norm, 'Full_Composition_Exclusion')
    composition = sorted((a, b, cp) for cp, a, b in decomposition
                         if b and cp not in excluded)

    # the annexes: a digit may continue an identifier, never begin one
    sets = annexes(annex)
    c99_digit = sets['C99 D digits']
    if not c99_digit <= sets['C99 D'] | c99_digit:
        fail('annexes: C99 digits')
    c99_start = sets['C99 D'] - c99_digit
    c11_nostart = sets['C11 D.2']
    if not c11_nostart <= sets['C11 D.1']:
        fail('annexes: C11 D.2 is not within D.1')
    c11_start = sets['C11 D.1'] - c11_nostart

    xid_start = ranges(property_set(core, 'XID_Start'))
    xid_continue = ranges(property_set(core, 'XID_Continue'))
    nfc_no = ranges(property_set(norm, 'NFC_QC', 'N'))
    nfc_maybe = ranges(property_set(norm, 'NFC_QC', 'M'))
    c99_start_rows = ranges(c99_start)
    c99_digit_rows = ranges(c99_digit)
    c11_start_rows = ranges(c11_start)
    c11_nostart_rows = ranges(c11_nostart)

    out = banner(version, [('DerivedCoreProperties.txt', core_sha),
                           ('DerivedNormalizationProps.txt', norm_sha),
                           ('UnicodeData.txt', data_sha),
                           ('gen_unicode_annexes.txt', annex_sha)])
    out += (HEAD % version).split('\n')
    out += range_table('dj_internal_xid_start',
                       ['//   constant: UAX #31 XID_Start; %d ranges.'
                        % len(xid_start)], xid_start)
    out += range_table('dj_internal_xid_continue',
                       ['//   constant: UAX #31 XID_Continue, a superset of '
                        'XID_Start; %d ranges.' % len(xid_continue)],
                       xid_continue)
    out += range_table('dj_internal_nfc_no',
                       ['//   constant: NFC_QC=No: never appears in NFC text; '
                        '%d ranges.' % len(nfc_no)], nfc_no)
    out += range_table('dj_internal_nfc_maybe',
                       ['//   constant: NFC_QC=Maybe: may compose with what '
                        'precedes it; %d ranges.' % len(nfc_maybe)], nfc_maybe)
    out += range_table('dj_internal_c99_start',
                       ['//   constant: C99 Annex D, allowed anywhere in an '
                        'identifier; %d ranges.' % len(c99_start_rows)],
                       c99_start_rows)
    out += range_table('dj_internal_c99_digit',
                       ['//   constant: C99 Annex D digits, allowed but not '
                        'initially; %d ranges.' % len(c99_digit_rows)],
                       c99_digit_rows)
    out += range_table('dj_internal_c11_start',
                       ['//   constant: C11 D.1 less D.2, allowed anywhere in '
                        'an identifier; %d ranges.' % len(c11_start_rows)],
                       c11_start_rows)
    out += range_table('dj_internal_c11_nostart',
                       ['//   constant: C11 D.2, allowed but not initially; '
                        '%d ranges.' % len(c11_nostart_rows)],
                       c11_nostart_rows)
    out += row_table('dj_lex_unicode_class', 'dj_internal_ccc',
                     ['//   constant: non-zero canonical combining classes; '
                      '%d ranges.' % len(classes)],
                     classes, '{0x%05X,0x%05X,%3d}')
    out += row_table('dj_lex_unicode_pair', 'dj_internal_decomposition',
                     ['//   constant: canonical decompositions, one level, by '
                      'code point; %d rows.' % len(decomposition)],
                     decomposition, '{0x%05X,0x%05X,0x%05X}')
    out += row_table('dj_lex_unicode_pair', 'dj_internal_composition',
                     ["//   constant: primary composites, keyed by the pair's "
                      'first code point then',
                      "// its second; `key` holds the first, `first` the "
                      'second, `second` the',
                      '// composite; %d rows.' % len(composition)],
                     composition, '{0x%05X,0x%05X,0x%05X}')
    out.append('#endif  // DJINTERP_C_PARSE_LEX_UNICODE_DATA_H')

    # LF here; a checkout's line endings are git's to set
    sys.stdout.write('\n'.join(out) + '\n')


if __name__ == '__main__':
    main()
