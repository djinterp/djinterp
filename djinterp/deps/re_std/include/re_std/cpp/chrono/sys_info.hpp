/*******************************************************************************
* re_std [chrono]                                                   sys_info.hpp
*
* chrono::sys_info, what a time zone does for a while:
*   How far it is from UTC, what it is called, and from when to when.
*
*   THE save IS A GUESS where the zone file does not say: it is how much of the
* offset is for daylight saving, and a compiled file says only whether some of
* it is. It is then taken from what the zone was before and after.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::sys_info, part of re_std's <chrono>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/chrono/sys_info.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_SYS_INFO_HPP
#define RE_STD_CHRONO_SYS_INFO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration_typedefs.hpp"        // seconds, minutes
#include "./system_clock.hpp"             // sys_seconds
#include "../string/string_typedefs.hpp"  // string


namespace re_std
{

namespace chrono
{

    // sys_info
    //   struct: what a time zone does from begin up to end.
    struct sys_info
    {
        sys_seconds begin;   // from when; -32767-01-01 for always
        sys_seconds end;     // till when; 32767-12-31 for ever
        seconds     offset;  // how far it is from UTC, to the east
        minutes     save;    // how much of that is for daylight saving
        string      abbrev;  // what it is called
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_SYS_INFO_HPP
