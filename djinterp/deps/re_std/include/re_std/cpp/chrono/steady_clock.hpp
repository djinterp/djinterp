/*******************************************************************************
* re_std [chrono]                                               steady_clock.hpp
*
* the steady_clock class:
*   The clock for measuring intervals. Its epoch is unspecified - often
* system boot - so a single reading means nothing on its own. The
* guarantee is the one that matters for timing: it never jumps and never
* runs backwards. Subtract two readings and the difference is the elapsed
* time, with no NTP correction or daylight-saving transition able to
* corrupt it.
*
*   Because the epoch is unspecified there is no to_time_t here, and no
* conversion to system_clock. That absence is the point: a steady reading
* cannot be turned into a date, and any interface that appeared to do so
* would be lying.
*
*   is_steady IS COMPUTED, NOT ASSERTED:
*   Where a monotonic source exists, is_steady is true and now() reads
* it. Where none does, the class falls back to the wall clock - and
* is_steady becomes FALSE, because on that platform the guarantee is
* genuinely not being met.
*
*   Reporting false is the whole design decision here. The alternative -
* claiming steadiness while silently reading a clock that jumps - would
* let a caller's `assert(end >= start)` hold in testing and fail in
* production during a leap-second smear. A caller can test is_steady and
* choose; a caller lied to cannot.
*
*   The fallback is reached only on a non-POSIX platform below C++17 (in
* practice: older MSVC). CLOCK_MONOTONIC covers every Unix.
*
*   PRECISION: nanoseconds. Unlike system_clock, the range concern does
* not apply - an interval clock counts from boot, so int64 nanoseconds
* covers 292 years of uptime.
*
* HOW TO USE
* ----------
*   Include this header for re_std::steady_clock, re_std::rep, re_std::period
* and re_std::duration, part of re_std's <chrono>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/chrono/steady_clock.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_STEADY_CLOCK_HPP
#define RE_STD_CHRONO_STEADY_CLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <ctime>  // time_t

// re_std
#include "./duration.hpp"               // duration, rep, period
#include "./duration_arithmetic.hpp"    // duration_arithmetic
#include "./duration_cast.hpp"          // duration_cast
#include "./duration_compare.hpp"       // duration_compare
#include "./duration_typedefs.hpp"      // seconds, nanoseconds
#include "./time_point.hpp"             // time_point, rep, period, duration
#include "./system_clock.hpp"           // system_clock,
                                        // RE_STD_HAS_POSIX_CLOCK_GETTIME, rep,
                                        // period
#include "../ratio/ratio_typedefs.hpp"  // nano
#include "../cstdint/cstdint.hpp"       // int_least64_t


// RE_STD_HAS_MONOTONIC_CLOCK
//   constant: 1 if a genuinely monotonic time source is available. Drives
// steady_clock::is_steady - do not define it to 1 on a platform that
// cannot honour it.
#ifndef RE_STD_HAS_MONOTONIC_CLOCK
    #if RE_STD_HAS_POSIX_CLOCK_GETTIME && defined(CLOCK_MONOTONIC)
        #define RE_STD_HAS_MONOTONIC_CLOCK  1
    #else
        #define RE_STD_HAS_MONOTONIC_CLOCK  0
    #endif
#endif

namespace re_std
{

namespace chrono
{

    // steady_clock
    //   class: monotonic interval clock, counting nanoseconds from an
    // unspecified epoch. Its is_steady comes from its base: true only where
    // a monotonic source compiled in. See the header comment: this is
    // reported honestly rather than asserted.
    class steady_clock
        : public internal::clock_steadiness<(RE_STD_HAS_MONOTONIC_CLOCK != 0)>
    {
    public:
        // rep
        //   type: int_least64_t, the type of a tick count.
        typedef int_least64_t rep;

        // period
        //   type: nano: the clock's fixed precision is a nanosecond.
        typedef nano period;

        // duration
        //   type: a duration of rep ticks of period.
        typedef chrono::duration<rep, period> duration;

        // time_point
        //   type: a point on this clock.
        typedef chrono::time_point<steady_clock> time_point;

        /**
         * @brief Reads the monotonic clock: meaningful only as a difference
         *        from another reading.
         *
         * @note    Without a monotonic source it reads the wall clock, and
         *          is_steady is false to say so.
         *
         * @return the reading; the epoch if clock_gettime fails.
         */
        static
        time_point now() RE_STD_NOEXCEPT
        {
#if RE_STD_HAS_MONOTONIC_CLOCK

            ::timespec ts;  // filled before it is read
            if (::clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
            {
                return time_point(duration::zero());
            }

            return time_point(seconds(static_cast<rep>(ts.tv_sec)) +
                              nanoseconds(static_cast<rep>(ts.tv_nsec)));

#else

            // no monotonic source. is_steady is false to match; the
            // reading is the wall clock's, re-tagged onto this clock's
            // timeline.
            return time_point(duration_cast<duration>(
                                  system_clock::now().time_since_epoch()));

#endif
        }
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_STEADY_CLOCK_HPP
