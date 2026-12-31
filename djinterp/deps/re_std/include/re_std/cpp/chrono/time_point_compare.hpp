/*******************************************************************************
* re_std [chrono]                                         time_point_compare.hpp
*
* the six legacy time_point comparison operators:
*   ==, !=, <, <=, > and >= between two points on the SAME clock, at
* possibly different precisions.
*
*   Each compares the offsets from the shared epoch, so a millisecond
* point and a second point compare correctly against each other. Points
* on different clocks do not match these templates - the single Clock
* parameter appears in both arguments - so mixed-clock comparison is a
* compile error rather than a comparison of unrelated epochs.
*
*   Only == and < carry logic; the other four reflect through them.
*
*   As with duration, all six are provided on every tier including C++20,
* where std synthesises them from operator<=>. See
* duration_compare.hpp's header for the reasoning; the three-way overload
* lives in time_point_compare_three_way.hpp.
*
* HOW TO USE
* ----------
*   Include this header for re_std::operator, part of re_std's <chrono>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/chrono/time_point_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_TIME_POINT_COMPARE_HPP
#define RE_STD_CHRONO_TIME_POINT_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./time_point.hpp"        // time_point
#include "./duration_compare.hpp"  // operator


namespace re_std
{

namespace chrono
{

    /**
     * @brief Tests whether two points of one clock are the same instant,
     *        whatever their precisions.
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return true when they are.
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    bool
    operator==(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    )
    {
        return _lhs.time_since_epoch() == _rhs.time_since_epoch();
    }

    /**
     * @brief Tests whether _lhs is the earlier point.
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return true when it is.
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    bool
    operator<(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    )
    {
        return _lhs.time_since_epoch() < _rhs.time_since_epoch();
    }

    /**
     * @brief Tests two time points for inequality, by ==.
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return !(_lhs == _rhs).
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Compares two time points with <=, by <.
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return !(_rhs < _lhs).
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    bool
    operator<=(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    )
    {
        return !(_rhs < _lhs);
    }

    /**
     * @brief Compares two time points with >, by <.
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return _rhs < _lhs.
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    bool
    operator>(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    )
    {
        return _rhs < _lhs;
    }

    /**
     * @brief Compares two time points with >=, by <.
     *
     * @param[in] _lhs  the left time point.
     * @param[in] _rhs  the right time point.
     * @return !(_lhs < _rhs).
     */
    template<typename Clock,
             typename Duration1,
             typename Duration2>
    RE_STD_CONSTEXPR
    bool
    operator>=(
        const time_point<Clock, Duration1>& _lhs,
        const time_point<Clock, Duration2>& _rhs
    )
    {
        return !(_lhs < _rhs);
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TIME_POINT_COMPARE_HPP
