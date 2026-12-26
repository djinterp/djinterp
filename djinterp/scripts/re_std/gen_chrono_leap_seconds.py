#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                    gen_chrono_leap_seconds.py
#
# Writes re_std's chrono/leap_second_table.hpp: the leap seconds that utc_clock
# counts.
#   They are read from the file `leapseconds` of the time zone database, whose
# lines are those of IERS's announcements. A system keeps it in
# /usr/share/zoneinfo, and the Python package tzdata has it too. The header says
# which day the list was true till, for whoever comes to renew it: a new one
# has the same 27 lines until a second is announced.
#
#   usage:   python3 scripts/re_std/gen_chrono_leap_seconds.py [options]
#   options: --source FILE  the file to read (default: the first one found of the
#                           package's and the system's)
#            --check        compare with the header and write nothing
#            --tree DIR     the tree (default: the one this script is in)
#   exit:    0 when written, or when --check finds the same seconds; 1 when it
#            finds others; 2 when there is no file to read
#
#
# path:      /scripts/re_std/gen_chrono_leap_seconds.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.24
#*******************************************************************************
import argparse
import datetime
import importlib.util
import os
import re
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
HEADER = 'inc/re_std/cpp/chrono/leap_second_table.hpp'
SYSTEM = '/usr/share/zoneinfo/leapseconds'
EPOCH = datetime.date(1970, 1, 1)
MONTHS = ('Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct',
          'Nov', 'Dec')
LEAP = re.compile(r'^Leap\s+(\d+)\s+(\w+)\s+(\d+)\s+\S+\s+([+-])')
EXPIRES = re.compile(r'^#expires\s+\d+\s+\((\S+)')

TOP = '''\
/*******************************************************************************
* djinterp [re_std]                                        leap_second_table.hpp
*
* The leap seconds that utc_clock counts:
*   One entry for each second that was put in since 1970: the start of the day
* after it, in seconds since 1970 without leap seconds, and 1. A second that is
* left out would be -1; there has been none.
*
*   THE LIST IS TRUE till %s. A second announced later is not in it:
* scripts/re_std/gen_chrono_leap_seconds.py writes this header again, from a
* newer time zone database.
*
*   WRITTEN BY scripts/re_std/gen_chrono_leap_seconds.py. Change that, not this.
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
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
* path:      /inc/re_std/cpp/chrono/leap_second_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LEAP_SECOND_TABLE_HPP
#define RE_STD_CHRONO_LEAP_SECOND_TABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace chrono
{

namespace internal
{

    // leap_second_entry
    //   struct: a leap second.
    struct leap_second_entry
    {
        long long date;   // the start of the day after it
        int       value;  // 1, or -1 for one that was left out
    };

    // leap_second_table
    //   struct: all of them, the first one first.
    struct leap_second_table
    {
        // count
        //   constant: how many they are.
        enum : int
        {
            count = %d
        };

        /**
         * @brief One of them.
         *
         * @param[in] _index  which one, from 0.
         * @return It.
         */
        static
        leap_second_entry
        entry(
            int _index
        ) RE_STD_NOEXCEPT
        {
            static const leap_second_entry entries[count] =
            {
'''
BOTTOM = '''\
            };

            return entries[_index];
        }
    };

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LEAP_SECOND_TABLE_HPP
'''


def find():
    """The path of a leapseconds file, or None."""
    package = importlib.util.find_spec('tzdata')
    if package is not None and package.origin:
        path = os.path.join(os.path.dirname(package.origin), 'zoneinfo',
                            'leapseconds')
        if os.path.exists(path):
            return path

    return SYSTEM if os.path.exists(SYSTEM) else None


def read(path):
    """The seconds of the file, as (last day, value), and its last true day."""
    seconds = []
    expires = 'a day that the file does not say'
    with open(path, encoding='utf-8') as file:
        for line in file:
            leap = LEAP.match(line)
            if leap:
                day = datetime.date(int(leap[1]), MONTHS.index(leap[2]) + 1,
                                    int(leap[3]))
                seconds.append((day, 1 if leap[4] == '+' else -1))
            until = EXPIRES.match(line)
            if until:
                expires = until[1]

    return seconds, expires


def header(seconds, expires):
    """The header's text."""
    lines = [TOP % (expires, len(seconds))]
    for index, (day, value) in enumerate(seconds):
        after = (day - EPOCH).days + 1
        lines.append('                { %dLL, %d }%s  // %s\n'
                     % (after * 86400, value,
                        ',' if index + 1 < len(seconds) else ' ',
                        day.isoformat()))
    lines.append(BOTTOM)

    return ''.join(lines)


def main():
    """Writes or checks the header."""
    parser = argparse.ArgumentParser()
    parser.add_argument('--source')
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--tree', default=TREE)
    options = parser.parse_args()
    source = options.source or find()
    path = os.path.join(options.tree, HEADER)

    if source is None:
        print('gen_chrono_leap_seconds: no leapseconds file; give --source')

        return 2

    seconds, expires = read(source)
    if not seconds:
        print('gen_chrono_leap_seconds: no leap second in %s' % source)

        return 2

    if options.check:
        entry = re.compile(r'\{ (\d+)LL, (-?\d+) \}')
        with open(path, encoding='utf-8') as file:
            have = entry.findall(file.read())
        same = have == entry.findall(header(seconds, expires))
        print('gen_chrono_leap_seconds: %d seconds, %s'
              % (len(seconds), 'as written' if same else 'they differ'))

        return 0 if same else 1

    with open(path, 'w', encoding='utf-8', newline='\n') as file:
        file.write(header(seconds, expires))
    print('gen_chrono_leap_seconds: %d seconds' % len(seconds))

    return 0


if __name__ == '__main__':
    sys.exit(main())
