#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                   gen_chrono_windows_zones.py
#
# Writes re_std's chrono/windows_zones.hpp: which time zone each of Windows's
# own names stands for.
#   They are read from the file windowsZones.xml of the Unicode Consortium's
# CLDR, common/supplemental/windowsZones.xml in its repository. Of the zones
# that it gives a name the one for the whole world, 001, is taken: Windows does
# not say which country it is in.
#
#   usage:   python3 scripts/re_std/gen_chrono_windows_zones.py --source FILE
#   options: --source FILE  windowsZones.xml
#            --check        compare with the header and write nothing
#            --tree DIR     the tree (default: the one this script is in)
#   exit:    0 when written, or when --check finds the same names; 1 when it
#            finds others; 2 when the file has none
#
#
# path:      /scripts/re_std/gen_chrono_windows_zones.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.24
#*******************************************************************************
import argparse
import os
import re
import sys

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
HEADER = 'inc/re_std/cpp/chrono/windows_zones.hpp'
ZONE = re.compile(r'<mapZone\s+other="([^"]+)"\s+territory="001"\s+'
                  r'type="([^" ]+)')

TOP = '''\
/*******************************************************************************
* djinterp [re_std]                                            windows_zones.hpp
*
* What Windows calls the time zones:
*   Windows has names of its own, Eastern Standard Time for America/New_York.
* This is the table from the one to the other, and only a program for Windows
* has it.
*
*   THE DATA IS THE UNICODE CONSORTIUM'S, windowsZones.xml of CLDR. Its licence
* is in docs/re_std/unicode_license_v3.txt and has to go with this file.
*
*   WRITTEN BY scripts/re_std/gen_chrono_windows_zones.py. Change that, not
* this.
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
* path:      /inc/re_std/cpp/chrono/windows_zones.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_WINDOWS_ZONES_HPP
#define RE_STD_CHRONO_WINDOWS_ZONES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_IS_CPP11_OR_HIGHER && defined(_WIN32) )


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief The time zone that a name of Windows's stands for.
     *
     * @param[in] _name  the name, the key of the zone in the registry.
     * @return The zone's name, or null.
     */
    inline
    const char*
    windows_zone_name(
        const wchar_t* _name
    ) RE_STD_NOEXCEPT
    {
        // one name after the other, each with its zone
        static const char* const names[][2] =
        {
'''
BOTTOM = '''\
        };

        for (int i = 0; i < %d; ++i)
        {
            const char* const name = names[i][0];
            int               at   = 0;

            while ( (name[at] != '\\0') &&
                    (_name[at] == static_cast<wchar_t>(name[at])) )
            {
                ++at;
            }

            if ( (name[at] == '\\0') &&
                 (_name[at] == L'\\0') )
            {
                return names[i][1];
            }
        }

        return nullptr;
    }

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER, _WIN32


#endif  // RE_STD_CHRONO_WINDOWS_ZONES_HPP
'''


def header(zones):
    """The header's text."""
    lines = [TOP]
    for index, (name, zone) in enumerate(zones):
        lines.append('            { "%s",\n              "%s" }%s\n'
                     % (name, zone, ',' if index + 1 < len(zones) else ''))
    lines.append(BOTTOM % len(zones))

    return ''.join(lines)


def main():
    """Writes or checks the header."""
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', required=True)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--tree', default=TREE)
    options = parser.parse_args()
    path = os.path.join(options.tree, HEADER)

    with open(options.source, encoding='utf-8') as file:
        zones = sorted(ZONE.findall(file.read()))

    if not zones:
        print('gen_chrono_windows_zones: no zone in %s' % options.source)

        return 2

    if options.check:
        with open(path, encoding='utf-8') as file:
            same = file.read() == header(zones)
        print('gen_chrono_windows_zones: %d zones, %s'
              % (len(zones), 'as written' if same else 'they differ'))

        return 0 if same else 1

    with open(path, 'w', encoding='utf-8', newline='\n') as file:
        file.write(header(zones))
    print('gen_chrono_windows_zones: %d zones' % len(zones))

    return 0


if __name__ == '__main__':
    sys.exit(main())
