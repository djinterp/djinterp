/*******************************************************************************
* re_std [chrono]                                                 clock_cast.hpp
*
* chrono::clock_cast, a time of one clock as a time of another:
*   clock_cast<utc_clock>(system_clock::now()). It goes by way of system_clock
* or of utc_clock, or of both, where the two clocks do not know each other.
*
*   A CLOCK OF THE PROGRAM'S OWN is part of it once it has static to_sys and
* from_sys, or to_utc and from_utc; or once the program specialises
* clock_time_conversion for it. A clock that has both pairs is no better: which
* way is meant cannot be known, and the call does not compile, as std's does
* not.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::clock_cast and
* clock_time_conversion, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/clock_cast.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CLOCK_TIME_CONVERSION
    ---------------------
2.  CLOCK_CAST
    ----------
*/

#ifndef RE_STD_CHRONO_CLOCK_CAST_HPP
#define RE_STD_CHRONO_CLOCK_CAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"      // duration
#include "./system_clock.hpp"  // system_clock, clock_steadiness
#include "./time_point.hpp"    // time_point
#include "./utc_clock.hpp"     // utc_clock, clock_time


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  CLOCK_TIME_CONVERSION
//==============================================================================

    // clock_time_conversion
    //   struct: converts a time of the clock From into one of the clock To.
    // This one converts nothing: those below do, and a program's own.
    template<typename To,
             typename From>
    struct clock_time_conversion
    {};

    // clock_time_conversion<Clock, Clock>
    //   struct: from a clock to itself.
    template<typename Clock>
    struct clock_time_conversion<Clock, Clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        time_point<Clock, Duration>
        operator()(
            const time_point<Clock, Duration>& _time
        ) const
        {
            return _time;
        }
    };

    // clock_time_conversion<system_clock, system_clock>
    //   struct: the same, of system_clock.
    template<>
    struct clock_time_conversion<system_clock, system_clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        time_point<system_clock, Duration>
        operator()(
            const time_point<system_clock, Duration>& _time
        ) const
        {
            return _time;
        }
    };

    // clock_time_conversion<utc_clock, utc_clock>
    //   struct: the same, of utc_clock.
    template<>
    struct clock_time_conversion<utc_clock, utc_clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        time_point<utc_clock, Duration>
        operator()(
            const time_point<utc_clock, Duration>& _time
        ) const
        {
            return _time;
        }
    };

    // clock_time_conversion<utc_clock, system_clock>
    //   struct: from system_clock to utc_clock.
    template<>
    struct clock_time_conversion<utc_clock, system_clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        internal::clock_time<utc_clock, Duration>
        operator()(
            const time_point<system_clock, Duration>& _time
        ) const
        {
            return utc_clock::from_sys(_time);
        }
    };

    // clock_time_conversion<system_clock, utc_clock>
    //   struct: from utc_clock to system_clock.
    template<>
    struct clock_time_conversion<system_clock, utc_clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration>
        internal::clock_time<system_clock, Duration>
        operator()(
            const time_point<utc_clock, Duration>& _time
        ) const
        {
            return utc_clock::to_sys(_time);
        }
    };

    // clock_time_conversion<Clock, system_clock>
    //   struct: from system_clock to a Clock that has from_sys.
    template<typename Clock>
    struct clock_time_conversion<Clock, system_clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration,
                 typename Known = Clock>
        auto
        operator()(
            const time_point<system_clock, Duration>& _time
        ) const -> decltype(Known::from_sys(_time))
        {
            return Known::from_sys(_time);
        }
    };

    // clock_time_conversion<system_clock, Clock>
    //   struct: from a Clock that has to_sys to system_clock.
    template<typename Clock>
    struct clock_time_conversion<system_clock, Clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration,
                 typename Known = Clock>
        auto
        operator()(
            const time_point<Clock, Duration>& _time
        ) const -> decltype(Known::to_sys(_time))
        {
            return Known::to_sys(_time);
        }
    };

    // clock_time_conversion<Clock, utc_clock>
    //   struct: from utc_clock to a Clock that has from_utc.
    template<typename Clock>
    struct clock_time_conversion<Clock, utc_clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration,
                 typename Known = Clock>
        auto
        operator()(
            const time_point<utc_clock, Duration>& _time
        ) const -> decltype(Known::from_utc(_time))
        {
            return Known::from_utc(_time);
        }
    };

    // clock_time_conversion<utc_clock, Clock>
    //   struct: from a Clock that has to_utc to utc_clock.
    template<typename Clock>
    struct clock_time_conversion<utc_clock, Clock>
    {
        /**
         * @brief Converts a time.
         *
         * @param[in] _time  the time.
         * @return It.
         */
        template<typename Duration,
                 typename Known = Clock>
        auto
        operator()(
            const time_point<Clock, Duration>& _time
        ) const -> decltype(Known::to_utc(_time))
        {
            return Known::to_utc(_time);
        }
    };


//==============================================================================
// 2.  CLOCK_CAST
//==============================================================================

namespace internal
{

    // clock_way
    //   struct: how good a way from one clock to another is: the greater its
    // number, the fewer the clocks between.
    template<int Rank>
    struct clock_way
        : clock_way<Rank - 1>
    {};

    template<>
    struct clock_way<0>
    {};

    /**
     * @brief Converts a time straight on.
     *
     * @param[in] _time  the time.
     * @return It.
     */
    template<typename To,
             typename From,
             typename Duration>
    auto
    clock_convert(
        const time_point<From, Duration>& _time,
        clock_way<2>
    ) -> decltype(clock_time_conversion<To, From>()(
            _time))
    {
        return clock_time_conversion<To, From>()(
            _time);
    }

    /**
     * @brief Converts a time by way of system_clock.
     *
     * @param[in] _time  the time.
     * @return It.
     */
    template<typename To,
             typename From,
             typename Duration>
    auto
    clock_convert(
        const time_point<From, Duration>& _time,
        clock_way<1>
    ) -> decltype(clock_time_conversion<To, system_clock>()(
            clock_time_conversion<system_clock, From>()(
                _time)))
    {
        return clock_time_conversion<To, system_clock>()(
            clock_time_conversion<system_clock, From>()(
                _time));
    }

    /**
     * @brief Converts a time by way of utc_clock.
     *
     * @param[in] _time  the time.
     * @return It.
     */
    template<typename To,
             typename From,
             typename Duration>
    auto
    clock_convert(
        const time_point<From, Duration>& _time,
        clock_way<1>
    ) -> decltype(clock_time_conversion<To, utc_clock>()(
            clock_time_conversion<utc_clock, From>()(
                _time)))
    {
        return clock_time_conversion<To, utc_clock>()(
            clock_time_conversion<utc_clock, From>()(
                _time));
    }

    /**
     * @brief Converts a time by way of system_clock, then of utc_clock.
     *
     * @param[in] _time  the time.
     * @return It.
     */
    template<typename To,
             typename From,
             typename Duration>
    auto
    clock_convert(
        const time_point<From, Duration>& _time,
        clock_way<0>
    ) -> decltype(clock_time_conversion<To, utc_clock>()(
            clock_time_conversion<utc_clock, system_clock>()(
                clock_time_conversion<system_clock, From>()(
                    _time))))
    {
        return clock_time_conversion<To, utc_clock>()(
            clock_time_conversion<utc_clock, system_clock>()(
                clock_time_conversion<system_clock, From>()(
                    _time)));
    }

    /**
     * @brief Converts a time by way of utc_clock, then of system_clock.
     *
     * @param[in] _time  the time.
     * @return It.
     */
    template<typename To,
             typename From,
             typename Duration>
    auto
    clock_convert(
        const time_point<From, Duration>& _time,
        clock_way<0>
    ) -> decltype(clock_time_conversion<To, system_clock>()(
            clock_time_conversion<system_clock, utc_clock>()(
                clock_time_conversion<utc_clock, From>()(
                    _time))))
    {
        return clock_time_conversion<To, system_clock>()(
            clock_time_conversion<system_clock, utc_clock>()(
                clock_time_conversion<utc_clock, From>()(
                    _time)));
    }

}  // internal

    /**
     * @brief A time of one clock as a time of another.
     *
     * @param[in] _time  the time.
     * @return It, on the clock To.
     */
    template<typename To,
             typename From,
             typename Duration>
    auto
    clock_cast(
        const time_point<From, Duration>& _time
    ) -> decltype(internal::clock_convert<To>(_time,
                                              internal::clock_way<2>()))
    {
        return internal::clock_convert<To>(_time,
                                           internal::clock_way<2>());
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CLOCK_CAST_HPP
