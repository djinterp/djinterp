/*******************************************************************************
* re_std [chrono]                                                  utc_clock.hpp
*
* chrono::utc_clock, a clock that counts leap seconds:
*   The time since 1970-01-01 00:00:00 UTC with every second that was put in
* since. system_clock leaves them out: for it a day has 86,400 seconds, always.
* The two are 27 seconds apart since 2017.
*
*   23:59:60 is a time of this clock and of no other. As a time of system_clock
* it is the last one before midnight.
*
*   THE LEAP SECONDS are those of leap_second_table.hpp.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::utc_clock, utc_time and utc_seconds,
* part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/utc_clock.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_UTC_CLOCK_HPP
#define RE_STD_CHRONO_UTC_CLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                  // duration
#include "./duration_arithmetic.hpp"       // sums and differences
#include "./duration_common_type.hpp"      // common_type
#include "./duration_typedefs.hpp"         // seconds
#include "./floor.hpp"                     // floor
#include "./leap_second_info.hpp"          // leap_second_info, leap_seconds_at
#include "./system_clock.hpp"              // system_clock, clock_steadiness
#include "./time_point.hpp"                // time_point
#include "./time_point_arithmetic.hpp"     // sums and differences
#include "../type_traits/common_type.hpp"  // common_type


namespace re_std
{

namespace chrono
{

namespace internal
{

    // clock_time
    //   type: a time of a Clock, as precise as a Duration, but at least in
    // seconds.
    template<typename Clock,
             typename Duration>
    using clock_time =
        time_point<Clock, typename common_type<Duration, seconds>::type>;

}  // internal

    // utc_clock
    //   class: a clock that counts leap seconds.
    class utc_clock
        : public internal::clock_steadiness<false>
    {
    public:
        // rep, period, duration
        //   type: those of system_clock, which they all read.
        typedef system_clock::rep      rep;
        typedef system_clock::period   period;
        typedef system_clock::duration duration;

        // time_point
        //   type: a time of this clock.
        typedef chrono::time_point<utc_clock> time_point;

        /**
         * @brief What time it is.
         *
         * @return It.
         */
        static
        time_point
        now()
        {
            return from_sys(system_clock::now());
        }

        /**
         * @brief The time of system_clock at a time of this one.
         *
         * @param[in] _time  the time.
         * @return It; in a second that was put in, the last time before the
         *         next day.
         */
        template<typename Duration>
        static
        internal::clock_time<system_clock, Duration>
        to_sys(
            const chrono::time_point<utc_clock, Duration>& _time
        )
        {
            typedef internal::clock_time<system_clock, Duration> result;
            typedef typename result::duration                    common;

            const leap_second_info info =
                internal::leap_seconds_at(_time.time_since_epoch());
            const result           time =
                result(common(_time.time_since_epoch()) - common(info.elapsed));

            if (!info.is_leap_second)
            {
                return time;
            }

            const seconds whole =
                chrono::floor<seconds>(time.time_since_epoch());

            return result(common(whole) + common(seconds(1)) - common(1));
        }

        /**
         * @brief The time of this clock at a time of system_clock.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        static
        internal::clock_time<utc_clock, Duration>
        from_sys(
            const chrono::time_point<system_clock, Duration>& _time
        )
        {
            typedef internal::clock_time<utc_clock, Duration> result;
            typedef typename result::duration                 common;

            return result(common(_time.time_since_epoch()) +
                          common(internal::leap_seconds_before(
                                     _time.time_since_epoch())));
        }
    };

    // utc_time
    //   type: a time of utc_clock, to the precision of a Duration.
    template<typename Duration>
    using utc_time = time_point<utc_clock, Duration>;

    // utc_seconds
    //   type: such a time, in seconds.
    typedef time_point<utc_clock, seconds> utc_seconds;

    /**
     * @brief What is known of the leap seconds at a time.
     *
     * @param[in] _time  the time.
     * @return Whether it is in one that was put in, and how many have been.
     */
    template<typename Duration>
    leap_second_info
    get_leap_second_info(
        const time_point<utc_clock, Duration>& _time
    )
    {
        return internal::leap_seconds_at(_time.time_since_epoch());
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_UTC_CLOCK_HPP
