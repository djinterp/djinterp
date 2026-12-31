/*******************************************************************************
* re_std [chrono]                               time_point_compare_three_way.hpp
*
* the time_point three-way comparison:
*   operator<=> between two points on the same clock. C++20 only - the
* spaceship operator is a language feature with no back-port.
*
*   The comparison delegates to the durations' three-way comparison, so
* the ordering category is the representation's: strong_ordering for the
* integral reps the predefined clocks use.
*
*   The single Clock parameter shared by both arguments keeps the
* mixed-clock case out, exactly as in the legacy operators.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/chrono/time_point_compare_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_TIME_POINT_COMPARE_THREE_WAY_HPP
#define RE_STD_CHRONO_TIME_POINT_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER


// std
//   required for the ordering types the builtin <=> yields.
// std
#include <compare>  // strong_ordering

// re_std
#include "./time_point.hpp"                  // time_point
#include "./duration_compare_three_way.hpp"  // duration_compare_three_way

namespace re_std
{

namespace chrono
{

    /**
     * @brief Orders two points of one clock (C++20).
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return their offsets' ordering.
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    auto
    operator<=>(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    ) -> decltype(_lhs.time_since_epoch() <=> _rhs.time_since_epoch())
    {
        return _lhs.time_since_epoch() <=> _rhs.time_since_epoch();
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CHRONO_TIME_POINT_COMPARE_THREE_WAY_HPP
