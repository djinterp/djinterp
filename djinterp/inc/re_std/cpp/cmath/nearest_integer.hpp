/*******************************************************************************
* djinterp [re_std]                                          nearest_integer.hpp
*
* the nearest-integer functions:
*   ceil, floor, round, trunc, lround and llround, whose direction is fixed, and
* nearbyint, rint, lrint and llrint, which follow the rounding mode.
*
*   THE FIRST SIX ARE re_std's OWN, for constexpr: std has that from C++23 and
* re_std from C++14, on every compiler that has is_constant_evaluated. At run
* time each is the C library's function, so nothing is slower. In a constant
* expression it is worked out by exact steps, and gives the same bits.
*
*   THE OTHER FOUR READ THE ROUNDING MODE, which belongs to the running thread,
* so no standard makes them constexpr. They are std's from C++11, and at C++98
* the compiler's builtins.
*
*   round IS NOT rint. round takes 2.5 to 3 and -2.5 to -3; rint in the default
* mode takes them to 2 and -2, the even neighbour, as arithmetic does.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ceil, floor, round, trunc, lround, llround,
* nearbyint, rint, lrint and llrint, part of re_std's <cmath>.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/cmath/nearest_integer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  A FIXED DIRECTION
    -----------------
3.  THE CURRENT ROUNDING MODE
    -------------------------
4.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_NEAREST_INTEGER_HPP
#define RE_STD_CMATH_NEAREST_INTEGER_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_trunc


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Rounds down.
     *
     * @note    A fraction left over is below 2 to the digits - 1, where one
     *          less is exact.
     *
     * @param[in] _value  the value.
     * @return the greatest integer not above _value.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_floor(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        const Float whole = internal::constant_trunc(_value);

        return (_value < whole) ? (whole - static_cast<Float>(1)) : whole;
    }

    /**
     * @brief Rounds up.
     *
     * @param[in] _value  the value.
     * @return the least integer not below _value; -0.0 for a value between -1
     *         and 0.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_ceil(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        const Float whole = internal::constant_trunc(_value);

        return (_value > whole) ? (whole + static_cast<Float>(1)) : whole;
    }

    /**
     * @brief Rounds to the nearest integer, halves away from zero.
     *
     * @note    The fraction is exact, so a half is a half. Adding a half and
     *          rounding down is not this: it takes the value next below 0.5 to
     *          1.
     *
     * @param[in] _value  the value.
     * @return the nearest integer, with the sign of _value.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_round(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        const Float whole = internal::constant_trunc(_value);
        const Float half  = static_cast<Float>(0.5);
        const Float one   = static_cast<Float>(1);

        // an integer, an infinity or a NaN has no fraction to look at
        if (!( (_value < whole) ||
               (_value > whole) ))
        {
            return whole;
        }

        const Float fraction = _value - whole;

        if (fraction >= half)
        {
            return whole + one;
        }

        return (fraction <= -half) ? (whole - one) : whole;
    }

}  // internal


//==============================================================================
// 2.  A FIXED DIRECTION
//==============================================================================

/**
 * @brief Rounds up to an integer.
 *
 * @param[in] _value  the value.
 * @return the least integer not below _value, as a floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
ceil(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_ceil(static_cast<float_type>(_value))
        : internal::libm::ceil(static_cast<float_type>(_value));
}

/**
 * @brief Rounds down to an integer.
 *
 * @param[in] _value  the value.
 * @return the greatest integer not above _value, as a floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
floor(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_floor(static_cast<float_type>(_value))
        : internal::libm::floor(static_cast<float_type>(_value));
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Rounds to the nearest integer, halves away from zero, whatever the
 *        rounding mode.
 *
 * @param[in] _value  the value.
 * @return the nearest integer, as a floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
round(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_round(static_cast<float_type>(_value))
        : internal::libm::round(static_cast<float_type>(_value));
}

/**
 * @brief Drops the fraction.
 *
 * @param[in] _value  the value.
 * @return the integer nearest _value that is no farther from zero, as a
 *         floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
trunc(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_trunc(static_cast<float_type>(_value))
        : internal::libm::trunc(static_cast<float_type>(_value));
}

/**
 * @brief Rounds to the nearest integer, halves away from zero, and converts it
 *        to long.
 *
 * @param[in] _value  the value.
 * @pre    The rounded value is in long's range: outside it the result is
 *         unspecified, and the call is no constant expression.
 * @return the integer.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::result_if_promoted<long, Number>::type
lround(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? static_cast<long>(
              internal::constant_round(static_cast<float_type>(_value)))
        : internal::libm::lround(static_cast<float_type>(_value));
}

#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Rounds to the nearest integer, halves away from zero, and converts it
 *        to long long.
 *
 * @param[in] _value  the value.
 * @pre    The rounded value is in long long's range: outside it the result is
 *         unspecified, and the call is no constant expression.
 * @return the integer.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::result_if_promoted<long long, Number>::type
llround(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? static_cast<long long>(
              internal::constant_round(static_cast<float_type>(_value)))
        : internal::libm::llround(static_cast<float_type>(_value));
}

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 3.  THE CURRENT ROUNDING MODE
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // nearbyint / rint / lrint / llrint
    //   function: rounding in the current mode; std's own.
    using ::std::nearbyint;
    using ::std::rint;
    using ::std::lrint;
    using ::std::llrint;

#elif RE_STD_HAS_C99_MATH

/**
 * @brief Rounds to an integer in the current rounding mode, without raising
 *        FE_INEXACT.
 *
 * @param[in] _value  the value.
 * @return the integer, as a floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::promoted<Number>::type
nearbyint(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::nearbyint(static_cast<float_type>(_value));
}

/**
 * @brief Rounds to an integer in the current rounding mode.
 *
 * @param[in] _value  the value.
 * @return the integer, as a floating-point value.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::promoted<Number>::type
rint(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::rint(static_cast<float_type>(_value));
}

/**
 * @brief Rounds to an integer in the current rounding mode and converts it to
 *        long.
 *
 * @param[in] _value  the value.
 * @return the integer.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::result_if_promoted<long, Number>::type
lrint(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::lrint(static_cast<float_type>(_value));
}

#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Rounds to an integer in the current rounding mode and converts it to
 *        long long.
 *
 * @param[in] _value  the value.
 * @return the integer.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::result_if_promoted<long long, Number>::type
llrint(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::llrint(static_cast<float_type>(_value));
}

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG

#endif


//==============================================================================
// 4.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // ceilf / ceill / floorf / floorl / roundf / roundl / truncf / truncl /
    // lroundf / lroundl / llroundf / llroundl / nearbyintf / nearbyintl / rintf
    // / rintl / lrintf / lrintl / llrintf / llrintl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::ceilf;
    using ::ceill;
    using ::floorf;
    using ::floorl;
    using ::roundf;
    using ::roundl;
    using ::truncf;
    using ::truncl;
    using ::lroundf;
    using ::lroundl;
    using ::llroundf;
    using ::llroundl;
    using ::nearbyintf;
    using ::nearbyintl;
    using ::rintf;
    using ::rintl;
    using ::lrintf;
    using ::lrintl;
    using ::llrintf;
    using ::llrintl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_NEAREST_INTEGER_HPP
