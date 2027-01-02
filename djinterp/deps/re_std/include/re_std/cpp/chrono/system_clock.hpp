/*******************************************************************************
* re_std [chrono]                                               system_clock.hpp
*
* the system_clock class:
*   The wall clock. Its epoch is the Unix epoch - 1970-01-01 00:00:00
* UTC - which C++20 finally made a requirement and which every known
* implementation had already adopted. re_std guarantees it at every tier,
* so to_time_t and from_time_t are exact on both sides.
*
*   THIS CLOCK IS NOT STEADY, AND is_steady SAYS SO:
*   NTP corrections, manual clock changes and daylight-saving transitions
* all move it, backwards included. Two successive now() calls can
* therefore return a DECREASING pair, which makes this the wrong clock
* for measuring how long something took - a negative elapsed time is a
* real outcome, not a hypothetical one. Use steady_clock for intervals
* and this clock only for time of day.
*
*   THE TIME SOURCE IS NECESSARILY PLATFORM CODE:
*   Everything else in re_std is portable C++. A clock cannot be: the
* current time exists outside the program. Three tiers are tried, best
* first, and each is a compile-time choice with no run-time dispatch:
*
*     1. POSIX clock_gettime(CLOCK_REALTIME)  - nanosecond source
*     2. C++17 std::timespec_get(TIME_UTC)    - standard, nanosecond API
*     3. std::time()                          - ONE SECOND resolution
*
*   Tier 3 is the honest floor. On a pre-C++17 non-POSIX platform there
* is no portable sub-second source, so now() returns whole seconds. It is
* still a correct system_clock - just a coarse one. RE_STD_CLOCK_SOURCE
* reports which tier compiled in, so a program that needs better can
* detect the situation rather than discover it in its measurements.
*
*   Windows is where tier 3 bites: QueryPerformanceCounter and
* GetSystemTimeAsFileTime would both do better, and neither can be
* reached without including <windows.h> - a header re_std will not pull
* into every translation unit that wants a duration. On C++17 and later
* MSVC reaches tier 2, which is fine.
*
*   THE PRECISION OF THE TYPE IS NOT THE PRECISION OF THE SOURCE:
*   duration is microseconds regardless of which tier compiled in. A
* microsecond period was chosen over nanoseconds because int64
*   nanoseconds since 1970 runs out in 2262, and a wall clock that cannot
* represent the next three centuries is a worse trade than a thousand-fold
* precision reduction no wall-clock source delivers anyway.
*
* HOW TO USE
* ----------
*   Include this header for re_std::system_clock, re_std::rep, re_std::period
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
* path:      /include/re_std/cpp/chrono/system_clock.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_SYSTEM_CLOCK_HPP
#define RE_STD_CHRONO_SYSTEM_CLOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <ctime>  // time, timespec, time_t

// re_std
#include "./duration.hpp"               // duration, rep, period
#include "./duration_arithmetic.hpp"    // duration_arithmetic
#include "./duration_cast.hpp"          // duration_cast
#include "./duration_compare.hpp"       // duration_compare
#include "./duration_typedefs.hpp"      // seconds, nanoseconds, days
#include "./time_point.hpp"             // time_point, rep, period, duration
#include "../ratio/ratio_typedefs.hpp"  // micro
#include "../cstdint/cstdint.hpp"       // int_least64_t


// RE_STD_HAS_POSIX_CLOCK_GETTIME
//   constant: 1 if ::clock_gettime and CLOCK_REALTIME are available.
#ifndef RE_STD_HAS_POSIX_CLOCK_GETTIME
    #if ( defined(__unix__) || defined(__linux__) || defined(__APPLE__) ||    \
          defined(__QNX__)  || defined(_POSIX_VERSION) )
        #define RE_STD_HAS_POSIX_CLOCK_GETTIME  1
    #else
        #define RE_STD_HAS_POSIX_CLOCK_GETTIME  0
    #endif
#endif

#if RE_STD_HAS_POSIX_CLOCK_GETTIME
    // POSIX declares clock_gettime in <time.h>, at global scope. <ctime>
    // is only required to put the C++98 subset in std::, so the POSIX
    // header is included directly for this one call.
    // std
    #include <time.h>  // CLOCK_REALTIME, time, timespec, time_t
#endif

// RE_STD_CLOCK_SOURCE
//   constant: which time source compiled in. 3 = POSIX clock_gettime,
// 2 = C++17 timespec_get, 1 = std::time (one-second resolution).
#ifndef RE_STD_CLOCK_SOURCE
    #if RE_STD_HAS_POSIX_CLOCK_GETTIME
        #define RE_STD_CLOCK_SOURCE  3
    #elif RE_STD_LANG_IS_CPP17_OR_HIGHER
        #define RE_STD_CLOCK_SOURCE  2
    #else
        #define RE_STD_CLOCK_SOURCE  1
    #endif
#endif

// the macro above is user-overridable, which means it can be set to a
// tier the translation unit cannot actually support - forcing 2 on
// C++11, where std::timespec and std::timespec_get do not exist, or
// forcing 3 where clock_gettime is not declared. Rather than let that
// become a compile error inside now(), an unsupportable choice is
// DEMOTED to the best tier that does work. Degrade or omit, never error.
#if RE_STD_CLOCK_SOURCE == 3 && !RE_STD_HAS_POSIX_CLOCK_GETTIME
    #undef RE_STD_CLOCK_SOURCE
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        #define RE_STD_CLOCK_SOURCE  2
    #else
        #define RE_STD_CLOCK_SOURCE  1
    #endif
#endif

// TIME_UTC is a macro of the C library's that comes with timespec_get: a C++17
// compiler over an older library, as MinGW is over msvcrt, has neither
#if ( (RE_STD_CLOCK_SOURCE == 2) &&                                            \
      ( !(RE_STD_LANG_IS_CPP17_OR_HIGHER) || !defined(TIME_UTC) ) )
    #undef RE_STD_CLOCK_SOURCE
    #define RE_STD_CLOCK_SOURCE  1
#endif

namespace re_std
{

namespace chrono
{

namespace internal
{

    // clock_steadiness
    //   struct: a clock's is_steady, a base of the clock. A class
    // template's static member may be defined in a header, where a plain
    // class's may not before C++17: two units that include the header would
    // each define it, and not link.
    template<bool Steady>
    struct clock_steadiness
    {
        // is_steady
        //   constant: whether the clock never goes back.
        static RE_STD_CONSTEXPR const bool is_steady = Steady;
    };

    // out-of-class definition. Before C++17 an odr-used static const
    // member still needs one; from C++17 the in-class initialiser is the
    // definition and repeating it is deprecated. Same gate as ratio's.
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    template<bool Steady>
    const bool clock_steadiness<Steady>::is_steady;
#endif

}  // namespace internal

    // system_clock
    //   class: the wall clock, counting microseconds from the Unix epoch.
    // Not steady - see the header comment. Its is_steady, false, comes
    // from its base.
    class system_clock : public internal::clock_steadiness<false>
    {
    public:
        // rep
        //   type: int_least64_t, the type of a tick count.
        typedef int_least64_t rep;

        // period
        //   type: micro: the clock's fixed precision is a microsecond; the
        // header comment says why not a nanosecond.
        typedef micro period;

        // duration
        //   type: a duration of rep ticks of period.
        typedef chrono::duration<rep, period> duration;

        // time_point
        //   type: a point on this clock.
        typedef chrono::time_point<system_clock> time_point;

        /**
         * @brief Reads the wall clock; its resolution depends on the source
         *        RE_STD_CLOCK_SOURCE picked.
         *
         * @return the current time; from time(), to the second, where a finer
         *         source fails.
         */
        static
        time_point now() RE_STD_NOEXCEPT
        {
#if RE_STD_CLOCK_SOURCE == 3

            ::timespec ts;  // filled before it is read
            if (::clock_gettime(CLOCK_REALTIME, &ts) != 0)
            {
                // A failing CLOCK_REALTIME means the platform lied about
                // supporting it. Fall back rather than return garbage.
                return from_time_t(::std::time(RE_STD_NULLPTR));
            }

            return time_point(duration_cast<duration>(
                                  seconds(static_cast<rep>(ts.tv_sec)) +
                                  nanoseconds(static_cast<rep>(ts.tv_nsec))));

#elif RE_STD_CLOCK_SOURCE == 2

            ::std::timespec ts;  // filled before it is read
            if (::std::timespec_get(&ts, TIME_UTC) != TIME_UTC)
            {
                return from_time_t(::std::time(RE_STD_NULLPTR));
            }

            return time_point(duration_cast<duration>(
                                  seconds(static_cast<rep>(ts.tv_sec)) +
                                  nanoseconds(static_cast<rep>(ts.tv_nsec))));

#else

            // one-second resolution. Correct, just coarse.
            return from_time_t(::std::time(RE_STD_NULLPTR));

#endif
        }

        /**
         * @brief Converts a time point to a C time_t, truncating to whole
         *        seconds toward the epoch; exact otherwise, as the epochs
         *        agree.
         *
         * @param[in] _t  the time point.
         * @return the time_t.
         */
        static
        ::std::time_t to_time_t(
            const time_point& _t
        ) RE_STD_NOEXCEPT
        {
            return static_cast< ::std::time_t >(
                duration_cast<seconds>(_t.time_since_epoch()).count());
        }

        /**
         * @brief Converts a C time_t to a time point; exact, as time_t has no
         *        fraction of a second to lose.
         *
         * @param[in] _t  the time_t.
         * @return the time point.
         */
        static
        time_point from_time_t(
            ::std::time_t _t
        ) RE_STD_NOEXCEPT
        {
            return time_point(
                duration_cast<duration>(seconds(static_cast<rep>(_t))));
        }
    };

    // sys_time / sys_seconds / sys_days
    //   typedef: C++20 spellings for a system_clock time_point at a given
    // precision, back-ported. sys_days is the type the calendar is built
    // on.
#if RE_STD_LANG_HAS_ALIAS_TEMPLATES
    template<typename Duration>
    using sys_time = time_point<system_clock, Duration>;
#endif

    // sys_seconds
    //   type: a system_clock time point in seconds.
    typedef time_point<system_clock, seconds> sys_seconds;

    // sys_days
    //   type: a system_clock time point in days: the type the calendar is built
    // on.
    typedef time_point<system_clock, days> sys_days;

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_SYSTEM_CLOCK_HPP
