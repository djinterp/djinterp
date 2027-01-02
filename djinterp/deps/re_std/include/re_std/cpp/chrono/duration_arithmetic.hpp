/*******************************************************************************
* re_std [chrono]                                        duration_arithmetic.hpp
*
* the duration arithmetic operators:
*   +, -, *, / and % across mixed periods and against scalars.
*
*   MIXED-PERIOD ARITHMETIC GOES THROUGH THE COMMON TYPE:
*   `seconds(1) + milliseconds(5)` is not seconds and is not
* milliseconds - it is the finest period that represents both exactly,
* which common_type computes. Both operands convert into it first, so the
* addition happens in one unit and nothing truncates. That is why this
* header depends on duration_common_type.hpp.
*
*   DIVIDING TWO DURATIONS YIELDS A NUMBER, NOT A DURATION:
*   seconds / seconds is a dimensionless ratio - "how many times does
* this fit into that" - so the result is the common REPRESENTATION type.
* This is the one operator in the set whose return type is not a
* duration, and it is dimensional analysis working correctly rather than
* an inconsistency.
*
*   THE SCALAR OVERLOADS MUST EXCLUDE DURATIONS EXPLICITLY:
*   `operator/(duration, Rep2)` and `operator/(duration, duration)` are
* both viable for `d / d` unless the first is constrained, and the
* scalar form would win by being a better match on the second argument.
* The enable_if on !is_duration<Rep2> is what keeps the dimensional
* result from being silently replaced by a duration one.
*
*   MULTIPLICATION IS OFFERED BOTH WAYS ROUND (`d * 3` and `3 * d`)
* because scaling is commutative and requiring one order would be an
* arbitrary papercut. Division is not offered as `3 / d`: a number
* divided by a duration is a frequency, which this library has no type
* for.
*
*   CONSTEXPR: all of these are constexpr from C++11, matching std.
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
* path:      /include/re_std/cpp/chrono/duration_arithmetic.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DURATION AGAINST DURATION
    -------------------------
2.  DURATION AGAINST A SCALAR
    -------------------------
*/

#ifndef RE_STD_CHRONO_DURATION_ARITHMETIC_HPP
#define RE_STD_CHRONO_DURATION_ARITHMETIC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"                  // duration, rep
#include "./duration_common_type.hpp"      // common_type
#include "../type_traits/common_type.hpp"  // common_type
#include "../type_traits/enable_if.hpp"    // enable_if


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  DURATION AGAINST DURATION
//==============================================================================

    /**
     * @brief Adds two durations, in the common type of the two, the finest
     *        period that holds both.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return the sum.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    typename common_type< duration<Rep1, Period1>,
                          duration<Rep2, Period2> >::type
    operator+(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(common_duration(_lhs).count() +
                               common_duration(_rhs).count());
    }

    /**
     * @brief Subtracts two durations, in the common type of the two, the finest
     *        period that holds both.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return the difference.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    typename common_type< duration<Rep1, Period1>,
                          duration<Rep2, Period2> >::type
    operator-(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(common_duration(_lhs).count() -
                               common_duration(_rhs).count());
    }

    /**
     * @brief Counts how many times _rhs fits into _lhs.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return the quotient in the common representation: a number, not a
     *         duration.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    typename common_type<Rep1, Rep2>::type
    operator/(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(_lhs).count() / common_duration(_rhs).count();
    }

    /**
     * @brief Takes the remainder of _lhs by _rhs, in the common type of the
     *        two, the finest period that holds both.
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return the remainder.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    typename common_type< duration<Rep1, Period1>,
                          duration<Rep2, Period2> >::type
    operator%(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(common_duration(_lhs).count() %
                               common_duration(_rhs).count());
    }


//==============================================================================
// 2.  DURATION AGAINST A SCALAR
//==============================================================================

    /**
     * @brief Scales a duration up: the count moves, the period stays.
     *
     * @param[in] _d  the duration.
     * @param[in] _s  the scalar.
     * @return the product.
     */
    template<typename Rep1,
             typename Period,
             typename Rep2>
    RE_STD_CONSTEXPR
    duration<typename common_type<Rep1, Rep2>::type, Period>
    operator*(
        const duration<Rep1, Period>& _d,
        const Rep2&                   _s
    )
    {
        typedef duration<typename common_type<Rep1, Rep2>::type,
                         Period> common_duration;

        return common_duration(common_duration(_d).count() *
                               static_cast<typename common_duration::rep>(_s));
    }

    /**
     * @brief Scales a duration up, the scalar on the left, as 3 * d reads
     *        naturally.
     *
     * @param[in] _s  the scalar.
     * @param[in] _d  the duration.
     * @return _d * _s.
     */
    template<typename Rep1,
             typename Rep2,
             typename Period>
    RE_STD_CONSTEXPR
    duration<typename common_type<Rep1, Rep2>::type, Period>
    operator*(
        const Rep1&                   _s,
        const duration<Rep2, Period>& _d
    )
    {
        return _d * _s;
    }

    /**
     * @brief Scales a duration down by a scalar.
     *
     * @note    Only for a Rep2 that is not a duration, so duration / duration
     *          reaches the overload that gives a number.
     *
     * @param[in] _d  the duration.
     * @param[in] _s  the scalar.
     * @return the quotient.
     */
    template<typename Rep1,
             typename Period,
             typename Rep2>
    RE_STD_CONSTEXPR
    typename enable_if<
        !internal::is_duration<Rep2>::value,
        duration<typename common_type<Rep1, Rep2>::type, Period> >::type
    operator/(
        const duration<Rep1, Period>& _d,
        const Rep2&                   _s
    )
    {
        typedef duration<typename common_type<Rep1, Rep2>::type,
                         Period> common_duration;

        return common_duration(common_duration(_d).count() /
                               static_cast<typename common_duration::rep>(_s));
    }

    /**
     * @brief Takes the remainder of a duration by a scalar; constrained as the
     *        scalar operator/ is.
     *
     * @param[in] _d  the duration.
     * @param[in] _s  the scalar.
     * @return the remainder.
     */
    template<typename Rep1,
             typename Period,
             typename Rep2>
    RE_STD_CONSTEXPR
    typename enable_if<
        !internal::is_duration<Rep2>::value,
        duration<typename common_type<Rep1, Rep2>::type, Period> >::type
    operator%(
        const duration<Rep1, Period>& _d,
        const Rep2&                   _s
    )
    {
        typedef duration<typename common_type<Rep1, Rep2>::type,
                         Period> common_duration;

        return common_duration(common_duration(_d).count() %
                               static_cast<typename common_duration::rep>(_s));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_DURATION_ARITHMETIC_HPP
