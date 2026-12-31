/*******************************************************************************
* re_std [chrono]                                                 file_clock.hpp
*
* chrono::file_clock, the clock of files' times:
*   What the times of files are counted by. The standard leaves its epoch to the
* library; here it counts as system_clock does, so that the two convert into
* each other without a change.
*
*   IT IS NOT std's file_clock: a time that <filesystem> gives is one of that
* clock, and goes through its own to_sys.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::file_clock and file_time, part of
* re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/file_clock.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_FILE_CLOCK_HPP
#define RE_STD_CHRONO_FILE_CLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"      // duration
#include "./system_clock.hpp"  // system_clock, clock_steadiness
#include "./time_point.hpp"    // time_point


namespace re_std
{

namespace chrono
{

    // file_clock
    //   class: the clock of files' times.
    class file_clock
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
        typedef chrono::time_point<file_clock> time_point;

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
         * @return It.
         */
        template<typename Duration>
        static
        chrono::time_point<system_clock, Duration>
        to_sys(
            const chrono::time_point<file_clock, Duration>& _time
        )
        {
            return chrono::time_point<system_clock, Duration>(
                _time.time_since_epoch());
        }

        /**
         * @brief The time of this clock at a time of system_clock.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        static
        chrono::time_point<file_clock, Duration>
        from_sys(
            const chrono::time_point<system_clock, Duration>& _time
        )
        {
            return chrono::time_point<file_clock, Duration>(
                _time.time_since_epoch());
        }
    };

    // file_time
    //   type: a time of file_clock, to the precision of a Duration.
    template<typename Duration>
    using file_time = time_point<file_clock, Duration>;

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_FILE_CLOCK_HPP
