/*******************************************************************************
* re_std [chrono]                                          local_time_format.hpp
*
* chrono::local_time_format, a local time with its zone's name:
*   What a format string gives the zone's name and its offset from UTC for:
* format("{:%H:%M %Z}", local_time_format(time, &name)). A local_time by itself
* has neither, and a %Z or a %z for it does not compile.
*
*   THE TWO ARE POINTED TO, not kept: they have to be there till the text is
* written. One that is null is an error where a conversion asks for it.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::local_time_format, part of re_std's
* <chrono>. <chrono> and <format> together bring it.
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
* path:      /include/re_std/cpp/chrono/local_time_format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LOCAL_TIME_FORMAT_HPP
#define RE_STD_CHRONO_LOCAL_TIME_FORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration_typedefs.hpp"        // seconds
#include "./local_time.hpp"               // local_t
#include "./time_point.hpp"               // time_point
#include "../string/string_typedefs.hpp"  // string


namespace re_std
{

namespace chrono
{

namespace internal
{

    // local_time_format_t
    //   struct: a local time, and what its zone is called and how far it is
    // from UTC, or null.
    template<typename Duration>
    struct local_time_format_t
    {
        time_point<local_t, Duration> time;
        const string*                 abbrev;
        const seconds*                offset_sec;
    };

}  // internal

    /**
     * @brief Gives a local time its zone's name and offset, to be formatted.
     *
     * @param[in] _time        the time.
     * @param[in] _abbrev      the name, or null.
     * @param[in] _offset_sec  how far from UTC the zone is, or null.
     * @return What a formatter takes.
     */
    template<typename Duration>
    inline
    internal::local_time_format_t<Duration>
    local_time_format(
        time_point<local_t, Duration> _time,
        const string*                 _abbrev     = nullptr,
        const seconds*                _offset_sec = nullptr
    )
    {
        return internal::local_time_format_t<Duration>
        {
            _time,
            _abbrev,
            _offset_sec
        };
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LOCAL_TIME_FORMAT_HPP
