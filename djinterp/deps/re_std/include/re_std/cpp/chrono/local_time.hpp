/*******************************************************************************
* re_std [chrono]                                                 local_time.hpp
*
* chrono::local_time, a time of a clock on a wall:
*   A local_time is a time that no zone goes with: so many seconds since
* 1970-01-01 00:00, wherever that was. It cannot be mistaken for a sys_time,
* since the type of its clock, local_t, is another; and local_t cannot say what
* time it is.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::local_t, local_time, local_seconds
* and local_days, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/local_time.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LOCAL_TIME_HPP
#define RE_STD_CHRONO_LOCAL_TIME_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // seconds, days
#include "./time_point.hpp"         // time_point


namespace re_std
{

namespace chrono
{

    // local_t
    //   struct: what stands where a clock does in a local_time. It has no
    // now().
    struct local_t
    {};

    // local_time
    //   type: a time without a zone, to the precision of a Duration.
    template<typename Duration>
    using local_time = time_point<local_t, Duration>;

    // local_seconds
    //   type: such a time, in seconds.
    typedef time_point<local_t, seconds> local_seconds;

    // local_days
    //   type: such a time, in days: a date.
    typedef time_point<local_t, days> local_days;

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LOCAL_TIME_HPP
