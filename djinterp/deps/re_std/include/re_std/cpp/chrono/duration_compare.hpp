/*******************************************************************************
* re_std [chrono]                                           duration_compare.hpp
*
* the six legacy duration comparison operators:
*   ==, !=, <, <=, > and >=, across mixed periods.
*
*   COMPARISON CONVERTS BOTH SIDES FIRST:
*   `seconds(1) == milliseconds(1000)` is TRUE. Both operands convert to
* the common period before the counts are compared, so the question asked
* is "are these the same length of time", not "are these the same value in
* the same unit". Anything else would make == disagree with - and the
* arithmetic operators.
*
*   ONLY == AND < CARRY LOGIC:
*   The other four reflect through them, which is the usual reason - one
* place to be correct - and one specific to durations: the conversion to
* the common type happens once per operator, so keeping the count of
* real implementations at two keeps the count of places a conversion
* could be written wrong at two.
*
*   PROVIDED ON EVERY TIER, INCLUDING C++20:
*   In C++20 std drops the four ordering operators and !=, synthesising
* them from operator<=> ([time.duration.comparisons]). re_std ships all
* six explicitly at every tier, matching the choice made for array and
* tuple: on C++11 through C++17 they are the only way to compare, and on
* C++20 they coexist with the three-way overload in
* duration_compare_three_way.hpp. A non-rewritten candidate is preferred
* over a rewritten one, so the explicit operators simply win and no
* ambiguity arises.
*
*   CONSTEXPR from C++11, matching std.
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
* path:      /include/re_std/cpp/chrono/duration_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_DURATION_COMPARE_HPP
#define RE_STD_CHRONO_DURATION_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                  // duration
#include "./duration_common_type.hpp"      // common_type
#include "../type_traits/common_type.hpp"  // common_type


namespace re_std
{

namespace chrono
{

    /**
     * @brief Tests whether two durations are the same length of time, whatever
     *        their periods.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return true when they are, compared in the common type.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    bool
    operator==(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(_lhs).count() == common_duration(_rhs).count();
    }

    /**
     * @brief Tests whether _lhs is the shorter length of time.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return true when it is, compared in the common type.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    bool
    operator<(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(_lhs).count() < common_duration(_rhs).count();
    }

    /**
     * @brief Tests two durations for inequality, by ==.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return !(_lhs == _rhs).
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Compares two durations with <=, by <.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return !(_rhs < _lhs).
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    bool
    operator<=(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        return !(_rhs < _lhs);
    }

    /**
     * @brief Compares two durations with >, by <.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return _rhs < _lhs.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    bool
    operator>(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        return _rhs < _lhs;
    }

    /**
     * @brief Compares two durations with >=, by <.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return !(_lhs < _rhs).
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    bool
    operator>=(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        return !(_lhs < _rhs);
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_DURATION_COMPARE_HPP
