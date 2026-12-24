#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                       gen_charconv_powers.py
#
# Writes re_std's charconv/charconv_powers.hpp: the powers of ten that
# <charconv>'s fast paths multiply by, each to 128 bits.
#   An entry is 5^n, a power of two taken out, as a 128-bit integer with its
# top bit set. It is cut and not rounded, so that the true value is never
# below it and less than one unit above; from n = 0 to 55 it is exact, since
# 5^55 still fits. That is all the error analysis the fast paths need.
#   The range is what they use: 10^-342 is the least that a double can be read
# with, and 10^324 the greatest one is written with.
#   An entry is written as four 32-bit halves, because C++98 has no 64-bit
# literal.
#
#   usage:   python3 scripts/re_std/gen_charconv_powers.py [options]
#   options: --check    compare with the header and write nothing
#            --tree DIR the tree (default: the one this script is in)
#   exit:    0 when written, or when --check finds no difference; 1 when it
#            finds one
#
#
# path:      /scripts/re_std/gen_charconv_powers.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.23
#*******************************************************************************
import argparse
import os
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
HEADER = 'inc/re_std/cpp/charconv/charconv_powers.hpp'
LEAST = -342
MOST = 324
BITS = 128

TOP = '''\
/*******************************************************************************
* djinterp [re_std]                                          charconv_powers.hpp
*
* The powers of ten <charconv>'s fast paths multiply by, to 128 bits:
*   Row n - charconv_least_power is 5^n with a power of two taken out, as an
* integer whose top bit is set, in four 32-bit halves, the greatest first. It is
* cut and not rounded, so the true value is never below it and less than one
* unit above; from n = 0 to 55 it is exact.
*
*   WRITTEN BY scripts/re_std/gen_charconv_powers.py. Change that, not this.
*
* HOW TO USE
* ----------
*   Not included directly: re_std's <charconv> includes it.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/charconv/charconv_powers.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_CHARCONV_POWERS_HPP
#define RE_STD_CHARCONV_POWERS_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"  // uint_least32_t


namespace re_std
{

namespace internal
{

    // charconv_least_power, charconv_most_power
    //   constant: the first row's power of ten, and the last's.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_least_power = %d;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_most_power  = %d;

    // charconv_powers
    //   table: the powers.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    uint_least32_t charconv_powers[%d][4] =
    {
'''
BOTTOM = '''\
    };

}  // internal

}  // re_std


#endif  // RE_STD_CHARCONV_POWERS_HPP
'''


def power(exponent):
    """5^exponent as an integer of BITS bits, cut."""
    if exponent >= 0:
        value = 5 ** exponent
        spare = value.bit_length() - BITS

        return value >> spare if spare > 0 else value << -spare

    under = 5 ** -exponent
    value = (1 << (BITS + under.bit_length())) // under
    spare = value.bit_length() - BITS

    return value >> spare


def header():
    """The header's text."""
    lines = [TOP % (LEAST, MOST, MOST - LEAST + 1)]
    for exponent in range(LEAST, MOST + 1):
        value = power(exponent)
        halves = ', '.join('0x%08Xu' % ((value >> shift) & 0xFFFFFFFF)
                           for shift in (96, 64, 32, 0))
        comma = ',' if exponent < MOST else ' '
        lines.append('        { %s }%s  // %d\n' % (halves, comma, exponent))
    lines.append(BOTTOM)

    return ''.join(lines)


def main():
    """Writes or checks the header."""
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--tree', default=TREE)
    options = parser.parse_args()
    path = os.path.join(options.tree, HEADER)
    text = header()

    if options.check:
        with open(path, encoding='utf-8') as file:
            same = file.read() == text
        print('gen_charconv_powers: %d powers, %s'
              % (MOST - LEAST + 1, 'as written' if same else 'they differ'))

        return 0 if same else 1

    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as file:
        file.write(text)
    print('gen_charconv_powers: %d powers' % (MOST - LEAST + 1))

    return 0


if __name__ == '__main__':
    sys.exit(main())
