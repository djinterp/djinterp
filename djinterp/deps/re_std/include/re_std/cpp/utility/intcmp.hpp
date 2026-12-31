/*******************************************************************************
* re_std [utility]                                                    intcmp.hpp
*
* sign-safe integer comparison functions:
*   cmp_equal, cmp_not_equal, cmp_less, cmp_greater, cmp_less_equal,
*   cmp_greater_equal, in_range.
*
* WHY THIS EXISTS:
*   Direct comparison of integers of different signedness applies
* implicit conversions that produce mathematically wrong answers:
*
*     int(-1) < unsigned(0)    // false: -1 converts to UINT_MAX
*     int(-1) == unsigned(-1)  // true:  both convert to UINT_MAX
*
*   The cmp_* family treats both arguments as their actual integer
* values, regardless of declared type. The implementation strategy
* is dispatch on the signedness pair:
*
*     same signedness         -> direct comparison (already correct)
*     signed cmp unsigned     -> if signed < 0, signed is "smaller";
*                                otherwise compare unsigned-vs-unsigned
*     unsigned cmp signed     -> mirror image
*
*   in_range<T>(_v) returns whether _v fits in T's range, computed
* via the cmp_* primitives so the same sign-safety holds.
*
* added in std C++20.
*
* DEPENDENCY NOTE:
*   uses std::is_signed and std::make_unsigned. re_std does NOT yet
* provide make_unsigned (it's not in the type_traits.hpp foundation
* that shipped). Documented as a localised, justified exception to
* the no-std-traits rule, same treatment as iterator_traits's
* tag-translation layer. To remove the std dependency, re_std would
* need to ship make_signed/make_unsigned (intrinsic-free, just a
* sequence of partial specs).
*
* HOW TO USE
* ----------
*   Include this header for re_std::intcmp, part of re_std's <utility>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/utility/intcmp.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_UTILITY_INTCMP_HPP
#define RE_STD_UTILITY_INTCMP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <limits>       // std::numeric_limits (for in_range)
    #include <type_traits>  // std::is_signed, std::make_unsigned - documented localised exception


namespace re_std
{
namespace internal
{

    // intcmp_eq
    //   trait: equality of two integers of the same signedness: a direct
    // comparison.
    template<typename T,
             typename U,
             bool TSigned = std::is_signed<T>::value,
             bool USigned = std::is_signed<U>::value>
    struct intcmp_eq
    {
        /**
         * @brief Tests two integers of one signedness for equality, directly.
         *
         * @param[in] _t  the first integer.
         * @param[in] _u  the second integer.
         * @return true when _t == _u.
         */
        static RE_STD_CONSTEXPR
        bool apply(
            T _t,
            U _u
        ) RE_STD_NOEXCEPT
        {
            return _t == _u;
        }
    };

    // intcmp_eq<T, U, true, false>
    //   trait: equality of a signed T and an unsigned U: never equal while T is
    // negative.
    template<typename T,
             typename U>
    struct intcmp_eq<T, U, true, false>
    {
        /**
         * @brief Tests a signed _t and an unsigned _u for equality: never equal
         *        while _t is negative.
         *
         * @param[in] _t  the signed integer.
         * @param[in] _u  the unsigned integer.
         * @return true when _t >= 0 and its unsigned value equals _u.
         */
        static RE_STD_CONSTEXPR
        bool apply(
            T _t,
            U _u
        ) RE_STD_NOEXCEPT
        {
            return _t >= 0
                && static_cast<typename std::make_unsigned<T>::type>(_t) == _u;
        }
    };

    // intcmp_eq<T, U, false, true>
    //   trait: equality of an unsigned T and a signed U: the mirror of the case
    // above.
    template<typename T,
             typename U>
    struct intcmp_eq<T, U, false, true>
    {
        /**
         * @brief Tests an unsigned _t and a signed _u for equality: never equal
         *        while _u is negative.
         *
         * @param[in] _t  the unsigned integer.
         * @param[in] _u  the signed integer.
         * @return true when _u >= 0 and _t equals its unsigned value.
         */
        static RE_STD_CONSTEXPR
        bool apply(
            T _t,
            U _u
        ) RE_STD_NOEXCEPT
        {
            return _u >= 0
                && _t == static_cast<typename std::make_unsigned<U>::type>(_u);
        }
    };

    // intcmp_lt
    //   trait: less-than of two integers of the same signedness: a direct
    // comparison.
    template<typename T,
             typename U,
             bool TSigned = std::is_signed<T>::value,
             bool USigned = std::is_signed<U>::value>
    struct intcmp_lt
    {
        /**
         * @brief Tests whether _t < _u, for two integers of one signedness,
         *        directly.
         *
         * @param[in] _t  the first integer.
         * @param[in] _u  the second integer.
         * @return true when _t < _u.
         */
        static RE_STD_CONSTEXPR
        bool apply(
            T _t,
            U _u
        ) RE_STD_NOEXCEPT
        {
            return _t < _u;
        }
    };

    // intcmp_lt<T, U, true, false>
    //   trait: less-than of a signed T and an unsigned U: true when T is
    // negative, else when its unsigned value is less.
    template<typename T,
             typename U>
    struct intcmp_lt<T, U, true, false>
    {
        /**
         * @brief Tests whether a signed _t < an unsigned _u.
         *
         * @param[in] _t  the signed integer.
         * @param[in] _u  the unsigned integer.
         * @return true when _t is negative, else when its unsigned value is
         *         less than _u.
         */
        static RE_STD_CONSTEXPR
        bool apply(
            T _t,
            U _u
        ) RE_STD_NOEXCEPT
        {
            return _t < 0
                || static_cast<typename std::make_unsigned<T>::type>(_t) < _u;
        }
    };

    // intcmp_lt<T, U, false, true>
    //   trait: less-than of an unsigned T and a signed U: true only when U is
    // positive and T is less than its unsigned value.
    template<typename T,
             typename U>
    struct intcmp_lt<T, U, false, true>
    {
        /**
         * @brief Tests whether an unsigned _t < a signed _u.
         *
         * @param[in] _t  the unsigned integer.
         * @param[in] _u  the signed integer.
         * @return true only when _u is positive and _t is less than its
         *         unsigned value.
         */
        static RE_STD_CONSTEXPR
        bool apply(
            T _t,
            U _u
        ) RE_STD_NOEXCEPT
        {
            return _u >= 0
                && _t < static_cast<typename std::make_unsigned<U>::type>(_u);
        }
    };

}  // internal
// =====================================================================
// Public cmp_* functions.
// =====================================================================

/**
 * @brief Tests _t == _u by their mathematical values, whatever their signedness
 *        (C++20).
 *
 * @param[in] _t  the first integer.
 * @param[in] _u  the second integer.
 * @return true when _t == _u as integers, with no conversion surprises.
 */
template<typename T,
         typename U>
RE_STD_CONSTEXPR
bool
cmp_equal(
    T _t,
    U _u
) RE_STD_NOEXCEPT
{
    return internal::intcmp_eq<T, U>::apply(_t,
                                            _u);
}

/**
 * @brief Tests _t != _u by their mathematical values, whatever their signedness
 *        (C++20).
 *
 * @param[in] _t  the first integer.
 * @param[in] _u  the second integer.
 * @return true when _t != _u as integers, with no conversion surprises.
 */
template<typename T,
         typename U>
RE_STD_CONSTEXPR
bool
cmp_not_equal(
    T _t,
    U _u
) RE_STD_NOEXCEPT
{
    return !re_std::cmp_equal(_t,
                              _u);
}

/**
 * @brief Tests _t < _u by their mathematical values, whatever their signedness
 *        (C++20).
 *
 * @param[in] _t  the first integer.
 * @param[in] _u  the second integer.
 * @return true when _t < _u as integers, with no conversion surprises.
 */
template<typename T,
         typename U>
RE_STD_CONSTEXPR
bool
cmp_less(
    T _t,
    U _u
) RE_STD_NOEXCEPT
{
    return internal::intcmp_lt<T, U>::apply(_t,
                                            _u);
}

/**
 * @brief Tests _t > _u by their mathematical values, whatever their signedness
 *        (C++20).
 *
 * @param[in] _t  the first integer.
 * @param[in] _u  the second integer.
 * @return true when _t > _u as integers, with no conversion surprises.
 */
template<typename T,
         typename U>
RE_STD_CONSTEXPR
bool
cmp_greater(
    T _t,
    U _u
) RE_STD_NOEXCEPT
{
    return re_std::cmp_less(_u,
                            _t);
}

/**
 * @brief Tests _t <= _u by their mathematical values, whatever their signedness
 *        (C++20).
 *
 * @param[in] _t  the first integer.
 * @param[in] _u  the second integer.
 * @return true when _t <= _u as integers, with no conversion surprises.
 */
template<typename T,
         typename U>
RE_STD_CONSTEXPR
bool
cmp_less_equal(
    T _t,
    U _u
) RE_STD_NOEXCEPT
{
    return !re_std::cmp_less(_u,
                             _t);
}

/**
 * @brief Tests _t >= _u by their mathematical values, whatever their signedness
 *        (C++20).
 *
 * @param[in] _t  the first integer.
 * @param[in] _u  the second integer.
 * @return true when _t >= _u as integers, with no conversion surprises.
 */
template<typename T,
         typename U>
RE_STD_CONSTEXPR
bool
cmp_greater_equal(
    T _t,
    U _u
) RE_STD_NOEXCEPT
{
    return !re_std::cmp_less(_t,
                             _u);
}

// =====================================================================
// in_range<R>(_v): whether _v fits in R's representable range.
// =====================================================================

/**
 * @brief Tests whether _t's value fits in the integer type R (C++20).
 *
 * @param[in] _t  the integer.
 * @return true when R's range holds _t's value.
 */
template<typename R,
         typename T>
RE_STD_CONSTEXPR
bool
in_range(
    T _t
) RE_STD_NOEXCEPT
{
    return re_std::cmp_greater_equal(_t, (std::numeric_limits<R>::min)())
        && re_std::cmp_less_equal(_t, (std::numeric_limits<R>::max)());
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_INTCMP_HPP
