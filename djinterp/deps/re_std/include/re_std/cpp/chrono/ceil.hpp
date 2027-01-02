/*******************************************************************************
* re_std [chrono]                                                       ceil.hpp
*
* chrono::ceil for durations and time_points:
*   Converts to a coarser precision, always rounding TOWARD POSITIVE
* INFINITY - later in time, larger in value.
*
*       ceil<seconds>(milliseconds(1001))  ->  2s
*       ceil<seconds>(milliseconds(-1999)) -> -1s
*
*   THE NATURAL FUNCTION FOR TIMEOUTS AND DEADLINES:
*   A wait that is truncated is a wait that returns early, and a caller
* who asked to wait 1500 milliseconds and was given 1 second has been
* given the wrong answer in the direction that causes spurious timeouts.
* Rounding up is the safe direction for any "at least this long"
* quantity, which is why the standard's own wait_for overloads are
* specified in these terms.
*
*   HOW IT WORKS: cast, then step forward one tick if the cast undershot.
* The truncating cast moves toward zero, so the correction applies only
* to positive values, and never by more than one tick.
*
*   BACK-PORT: C++17 in std, C++11 here.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <chrono> at once: it
* includes each header of its folder, chrono/.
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
* path:      /include/re_std/cpp/chrono/ceil.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_CEIL_HPP
#define RE_STD_CHRONO_CEIL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                // duration
#include "./duration_cast.hpp"           // duration_cast
#include "./duration_arithmetic.hpp"     // duration_arithmetic
#include "./duration_compare.hpp"        // duration_compare
#include "./time_point.hpp"              // time_point, duration
#include "../type_traits/enable_if.hpp"  // enable_if


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief Steps a truncated cast one tick up when it landed below the true
     *        value.
     *
     * @param[in] _t  the truncated result.
     * @param[in] _d  the true value.
     * @return _t, or _t plus one tick.
     */
    template<typename To,
             typename Rep,
             typename Period>
    RE_STD_CONSTEXPR
    To
    ceil_adjust(
        const To&                    _t,
        const duration<Rep, Period>& _d
    )
    {
        return (_t < _d) ? To(_t.count() + 1) : _t;
    }

}  // internal

    /**
     * @brief Coarsens a duration to To, rounding toward positive infinity.
     *
     * @param[in] _d  the duration.
     * @return the smallest To not less than _d.
     */
    template<typename To,
             typename Rep,
             typename Period>
    RE_STD_CONSTEXPR
    typename enable_if<internal::is_duration<To>::value, To>::type
    ceil(
        const duration<Rep, Period>& _d
    )
    {
        return internal::ceil_adjust(duration_cast<To>(_d),
                                     _d);
    }

    /**
     * @brief Coarsens a time point to duration To, rounding toward the future.
     *
     * @param[in] _t  the time point.
     * @return the earliest point in To not before _t.
     */
    template<typename To,
             typename Clock,
             typename Duration>
    RE_STD_CONSTEXPR
    typename enable_if< internal::is_duration<To>::value,
                        time_point<Clock, To> >::type
    ceil(
        const time_point<Clock, Duration>& _t
    )
    {
        return time_point<Clock, To>(ceil<To>(_t.time_since_epoch()));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CEIL_HPP
