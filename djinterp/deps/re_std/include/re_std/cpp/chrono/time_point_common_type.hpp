/*******************************************************************************
* re_std [chrono]                                     time_point_common_type.hpp
*
* the common_type specialisation for two time_points:
*   Two points on the SAME clock with different duration precisions have
* a common type: the same clock, with the durations' common type.
*
*   THE SPECIALISATION IS DELIBERATELY WRITTEN OVER ONE CLOCK PARAMETER:
*
*       common_type< time_point<Clock, Duration1>,
*                    time_point<Clock, Duration2> >
*
*   Both arguments name the same Clock, so a pair of time_points from
* DIFFERENT clocks does not match this specialisation at all. It falls
* through to the primary template, which finds no conversion between them
* and so has no `type` member - and because it has no member rather than
* a hard error, the failure is SFINAE-friendly: mixed-clock arithmetic
* removes itself from overload resolution instead of exploding inside the
* library. That is the mechanism behind "you cannot subtract a
* steady_clock reading from a system_clock reading".
*
* HOW TO USE
* ----------
*   Include this header for re_std::common_type, part of re_std's <chrono>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/chrono/time_point_common_type.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_TIME_POINT_COMMON_TYPE_HPP
#define RE_STD_CHRONO_TIME_POINT_COMMON_TYPE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./time_point.hpp"                // time_point
#include "./duration_common_type.hpp"      // common_type
#include "../type_traits/common_type.hpp"  // common_type


namespace re_std
{

    // common_type< chrono::time_point, chrono::time_point >
    //   trait: specialisation for two points on the same clock.
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    struct common_type< chrono::time_point<Clock, Duration1>,
                        chrono::time_point<Clock, Duration2> >
    {
        // type
        //   type: a time point on Clock whose duration is the common type of
        // the two.
        typedef chrono::time_point<
                    Clock,
                    typename common_type<Duration1, Duration2>::type > type;
    };

    // common_type< chrono::time_point >
    //   trait: one-argument form, normalising the duration for the same
    // reason the duration specialisation does.
    template<typename Clock,
             typename Duration>
    struct common_type< chrono::time_point<Clock, Duration> >
    {
        // type
        //   type: a time point on Clock whose duration is
        // common_type<Duration>.
        typedef chrono::time_point<
                    Clock,
                    typename common_type<Duration>::type > type;
    };

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TIME_POINT_COMMON_TYPE_HPP
