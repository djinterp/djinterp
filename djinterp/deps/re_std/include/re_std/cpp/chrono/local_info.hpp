/*******************************************************************************
* re_std [chrono]                                                 local_info.hpp
*
* chrono::local_info, what a time on a wall is in a time zone:
*   A time between 02:00 and 03:00 may be there once, not at all, or twice, as
* the clocks are changed. first is what the zone did at the time, or before the
* change; second, what it did after it.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::local_info, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/local_info.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LOCAL_INFO_HPP
#define RE_STD_CHRONO_LOCAL_INFO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./sys_info.hpp"  // sys_info


namespace re_std
{

namespace chrono
{

    // local_info
    //   struct: what a time on a wall is in a time zone.
    struct local_info
    {
        // unique, nonexistent, ambiguous
        //   constant: that the time is there once, not at all, or twice.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        static constexpr int unique      = 0;
        static constexpr int nonexistent = 1;
        static constexpr int ambiguous   = 2;
    #else
        enum : int
        {
            unique      = 0,
            nonexistent = 1,
            ambiguous   = 2
        };
    #endif

        int      result;  // one of them
        sys_info first;   // that of the time, or that before the change
        sys_info second;  // that after the change, unless the time is unique
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LOCAL_INFO_HPP
