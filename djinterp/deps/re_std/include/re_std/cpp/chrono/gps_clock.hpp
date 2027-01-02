/*******************************************************************************
* re_std [chrono]                                                  gps_clock.hpp
*
* chrono::gps_clock, the time that GPS satellites send:
*   The seconds since 1980-01-06 00:00:00 UTC. No second has been put in since,
* so that it is ahead of UTC by those that were put in there: 18 since 2017. It
* is always 19 seconds behind TAI.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::gps_clock, gps_time and gps_seconds,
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
* path:      /include/re_std/cpp/chrono/gps_clock.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_GPS_CLOCK_HPP
#define RE_STD_CHRONO_GPS_CLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"              // duration
#include "./duration_arithmetic.hpp"   // sums and differences
#include "./duration_common_type.hpp"  // common_type
#include "./duration_typedefs.hpp"     // seconds
#include "./system_clock.hpp"          // system_clock, clock_steadiness
#include "./time_point.hpp"            // time_point
#include "./utc_clock.hpp"             // utc_clock, clock_time


namespace re_std
{

namespace chrono
{

    // gps_clock
    //   class: the time that GPS satellites send.
    class gps_clock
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
        typedef chrono::time_point<gps_clock> time_point;

        /**
         * @brief What time it is.
         *
         * @return It.
         */
        static
        time_point
        now()
        {
            return from_utc(utc_clock::now());
        }

        /**
         * @brief The time of utc_clock at a time of this one.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        static
        internal::clock_time<utc_clock, Duration>
        to_utc(
            const chrono::time_point<gps_clock, Duration>& _time
        )
        {
            typedef internal::clock_time<utc_clock, Duration> result;
            typedef typename result::duration                 common;

            return result(common(_time.time_since_epoch()) +
                          common(seconds(315964809)));
        }

        /**
         * @brief The time of this clock at a time of utc_clock.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        static
        internal::clock_time<gps_clock, Duration>
        from_utc(
            const chrono::time_point<utc_clock, Duration>& _time
        )
        {
            typedef internal::clock_time<gps_clock, Duration> result;
            typedef typename result::duration                 common;

            return result(common(_time.time_since_epoch()) -
                          common(seconds(315964809)));
        }
    };

    // gps_time
    //   type: a time of gps_clock, to the precision of a Duration.
    template<typename Duration>
    using gps_time = time_point<gps_clock, Duration>;

    // gps_seconds
    //   type: such a time, in seconds.
    typedef time_point<gps_clock, seconds> gps_seconds;

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_GPS_CLOCK_HPP
