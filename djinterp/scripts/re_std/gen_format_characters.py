#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                     gen_format_characters.py
#
# Writes re_std's format/format_characters.hpp: what <format> needs to know of
# each Unicode character, to count the columns a text takes and to write a
# string's characters out as an escaped literal does.
#   Of each character: its Grapheme_Cluster_Break, whether it is
# Extended_Pictographic, and its Indic_Conjunct_Break, by which UAX #29 parts a
# text into what a reader takes for characters; whether it is two columns wide,
# by the standard's rule ([format.string.std]); and whether an escaped text
# spells it by its number, by its General_Category and its Grapheme_Extend
# ([format.string.escaped]).
#   Characters that follow each other and have all of this in common are one
# entry, which gives the first of them. The Hangul syllables, which would be
# 798 entries, are one: the header's reader works out the two kinds of them.
#
#   The properties come from two packages of PyPI's, which hold the Unicode
# Character Database: regex for the first three and Grapheme_Extend, and
# unicodedata2 for the widths and the categories. A version of either brings the
# Unicode version it brings; the script stops where the two have not the same.
#
#   usage:   python3 scripts/re_std/gen_format_characters.py [options]
#   options: --check    compare with the header and write nothing
#            --tree DIR the tree (default: the one this script is in)
#   exit:    0 when written, or when --check finds no difference; 1 when it
#            finds one; 2 when a package is missing or the two disagree
#
#
# path:      /scripts/re_std/gen_format_characters.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.23
#*******************************************************************************
import argparse
import os
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
HEADER = 'inc/re_std/cpp/format/format_characters.hpp'
COUNT = 0x110000

# the classes of Grapheme_Cluster_Break, by number; 0 is any other
CLASSES = ('CR', 'LF', 'Control', 'Extend', 'ZWJ', 'Regional_Indicator',
           'Prepend', 'SpacingMark', 'L', 'V', 'T')
CONJUNCTS = ('Consonant', 'Linker', 'Extend')
HANGUL = 12

# where each property begins in an entry, above the character's 21 bits
CLASS, PICTOGRAPH, CONJUNCT, WIDE, HIDDEN, EXTENDS = 21, 25, 26, 28, 29, 30

# what the standard counts as wide beside East_Asian_Width's W and F
ALSO_WIDE = ((0x4DC0, 0x4DFF), (0x1F300, 0x1F5FF), (0x1F900, 0x1F9FF))

TOP = '''\
/*******************************************************************************
* djinterp [re_std]                                        format_characters.hpp
*
* What <format> knows of each Unicode character:
*   Characters that follow each other and are alike are one entry of the table:
* the first of them, and above its 21 bits their Grapheme_Cluster_Break, whether
* they are Extended_Pictographic, their Indic_Conjunct_Break, whether each is
* two columns wide, and whether an escaped text spells it by its number: by its
* category, or, being Grapheme_Extend, by what stands before it.
*   Unicode %s, %d entries.
*
*   THE DATA IS THE UNICODE CONSORTIUM'S, the Unicode Character Database. Its
* licence is in docs/re_std/unicode_license_v3.txt and has to go with this file.
*
*   WRITTEN BY scripts/re_std/gen_format_characters.py. Change that, not this.
*
* HOW TO USE
* ----------
*   Not included directly: format_unicode.hpp includes it and reads it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/format/format_characters.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_FORMAT_CHARACTERS_HPP
#define RE_STD_FORMAT_CHARACTERS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../cstdint/cstdint.hpp"  // uint_least32_t


namespace re_std
{

namespace internal
{

    // format_character_count
    //   constant: how many entries the table has.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int format_character_count = %d;

    // format_characters
    //   table: the entries, by the first character of each.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    uint_least32_t format_characters[%d] =
    {
'''

BOTTOM = '''\
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_CHARACTERS_HPP
'''


def with_property(regex, name):
    """The characters that have a property, as regex names it."""
    pattern = regex.compile(r'\p{%s}' % name)
    return {code for code in range(COUNT)
            if not 0xD800 <= code < 0xE000 and pattern.match(chr(code))}


def entries(regex, data):
    """The table: each run of characters that are alike, by its first."""
    values = [0] * COUNT
    for number, name in enumerate(CLASSES, 1):
        for code in with_property(regex, 'Grapheme_Cluster_Break=' + name):
            values[code] |= number << CLASS
    for code in range(0xAC00, 0xD7A4):
        values[code] |= HANGUL << CLASS
    for code in with_property(regex, 'Extended_Pictographic'):
        values[code] |= 1 << PICTOGRAPH
    for number, name in enumerate(CONJUNCTS, 1):
        for code in with_property(regex, 'Indic_Conjunct_Break=' + name):
            values[code] |= number << CONJUNCT
    for code in with_property(regex, 'Grapheme_Extend'):
        values[code] |= 1 << EXTENDS
    for code in range(COUNT):
        if (data.east_asian_width(chr(code)) in 'WF' or
                any(least <= code <= most for least, most in ALSO_WIDE)):
            values[code] |= 1 << WIDE
        if code != 0x20 and data.category(chr(code))[0] in 'ZC':
            values[code] |= 1 << HIDDEN
    return [code | value for code, value in enumerate(values)
            if code == 0 or value != values[code - 1]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--tree', default=TREE)
    options = parser.parse_args()

    try:
        import regex
        import unicodedata2 as data
    except ImportError as error:
        print('gen_format_characters: %s; pip install regex unicodedata2'
              % error)
        return 2

    # a character one of them has and the other has not
    unassigned = {code for code in range(COUNT)
                  if data.category(chr(code)) == 'Cn'}
    if unassigned != with_property(regex, 'Cn'):
        print('gen_format_characters: regex and unicodedata2 have not one '
              'Unicode version')
        return 2

    table = entries(regex, data)
    lines = []
    for first in range(0, len(table), 5):
        lines.append('        ' + ', '.join(
            '0x%08Xu' % entry for entry in table[first:first + 5]))
    text = (TOP % (data.unidata_version, len(table), len(table), len(table)) +
            ',\n'.join(lines) + '\n' + BOTTOM)

    path = os.path.join(options.tree, HEADER)
    if options.check:
        with open(path, encoding='utf-8') as file:
            same = file.read() == text
        print('gen_format_characters: %d entries, %s'
              % (len(table), 'as written' if same else 'the header differs'))
        return 0 if same else 1

    with open(path, 'w', encoding='utf-8', newline='\n') as file:
        file.write(text)
    print('gen_format_characters: %d entries of Unicode %s'
          % (len(table), data.unidata_version))
    return 0


if __name__ == '__main__':
    sys.exit(main())
