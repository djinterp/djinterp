/*******************************************************************************
* re_std [chrono]                                           leap_second_info.hpp
*
* chrono::leap_second_info, and what it is asked of:
*   Whether a time of UTC is in a second that was put in, and how many have been
* put in by then.
*
*   THE TABLE that it reads is leap_second_table.hpp's: the seconds that IERS
* had announced when that header was written. A program built with it does not
* hear of one that is announced later.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::leap_second_info and
* get_leap_second_info, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/leap_second_info.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LEAP_SECOND_INFO_HPP
#define RE_STD_CHRONO_LEAP_SECOND_INFO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"             // duration
#include "./duration_arithmetic.hpp"  // sums
#include "./duration_compare.hpp"     // whether one is less
#include "./duration_typedefs.hpp"    // seconds
#include "./leap_second_table.hpp"    // leap_seconds
#include "./time_point.hpp"           // time_point


namespace re_std
{

namespace chrono
{

    // leap_second_info
    //   struct: what is known of the leap seconds at a time.
    struct leap_second_info
    {
        bool    is_leap_second;  // whether the time is in one that was put in
        seconds elapsed;         // how many have been put in, it included
    };

namespace internal
{

    /**
     * @brief The leap seconds that had been put in by a time of the system
     *        clock.
     *
     * @param[in] _time  the time since 1970, without leap seconds.
     * @return How many: one at its very end counts.
     */
    template<typename Duration>
    seconds
    leap_seconds_before(
        const Duration& _time
    )
    {
        seconds elapsed = seconds::zero();

        for (int i = 0; i < leap_second_table::count; ++i)
        {
            const leap_second_entry entry = leap_second_table::entry(i);

            if (_time < seconds(entry.date))
            {
                break;
            }

            elapsed += seconds(entry.value);
        }

        return elapsed;
    }

    /**
     * @brief What is known of the leap seconds at a time of UTC.
     *
     * @param[in] _time  the time since 1970, with leap seconds.
     * @return It.
     */
    template<typename Duration>
    leap_second_info
    leap_seconds_at(
        const Duration& _time
    )
    {
        leap_second_info info =
        {
            false,
            seconds::zero()
        };

        for (int i = 0; i < leap_second_table::count; ++i)
        {
            const leap_second_entry entry = leap_second_table::entry(i);
            const seconds           start = seconds(entry.date) + info.elapsed;

            if (entry.value > 0)
            {
                if (_time < start)
                {
                    break;
                }

                info.elapsed += seconds(entry.value);

                if (_time < start + seconds(entry.value))
                {
                    info.is_leap_second = true;

                    break;
                }
            }
            else
            {
                // a second left out: the times after it are one less
                if (_time < start + seconds(entry.value))
                {
                    break;
                }

                info.elapsed += seconds(entry.value);
            }
        }

        return info;
    }

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LEAP_SECOND_INFO_HPP
