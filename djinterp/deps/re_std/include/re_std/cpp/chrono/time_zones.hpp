/*******************************************************************************
* re_std [chrono]                                                 time_zones.hpp
*
* All of <chrono>'s time zones:
*   The database, its zones and links, what a zone does and when, and a time in
* a zone: zoned_time<seconds>("America/New_York", now).
*
*   THE UMBRELLA LEAVES THEM OUT, for they need <string>, and the files of the
* system: five times what the rest of <chrono> is.
*
*   THE ZONES ARE THE SYSTEM'S own, its folder of compiled zone files, which its
* updates keep up to date. ./zone_files.hpp says where they are looked for, and
* what a program for Windows brings with it.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header, beside <chrono>, for the whole of time zones. With
* re_std's <format>, or ./chrono_ostream.hpp, their formatters come too,
* whichever is first.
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
* path:      /include/re_std/cpp/chrono/time_zones.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_TIME_ZONES_HPP
#define RE_STD_CHRONO_TIME_ZONES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./ambiguous_local_time.hpp"    // ambiguous_local_time
#include "./choose.hpp"                  // choose
#include "./leap_second.hpp"             // leap_second
#include "./local_info.hpp"              // local_info
#include "./nonexistent_local_time.hpp"  // nonexistent_local_time
#include "./sys_info.hpp"                // sys_info
#include "./time_zone.hpp"               // time_zone
#include "./time_zone_link.hpp"          // time_zone_link
#include "./tzdb.hpp"                    // tzdb
#include "./tzdb_list.hpp"               // tzdb_list, get_tzdb, locate_zone ...
#include "./zone_hash.hpp"               // hash
#include "./zoned_time.hpp"              // zoned_time
#include "./zoned_traits.hpp"            // zoned_traits

#if defined(RE_STD_FORMAT_FORMATTER_HPP)
    #include "./zone_format.hpp"  // the formatters
#endif  // RE_STD_FORMAT_FORMATTER_HPP

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TIME_ZONES_HPP
