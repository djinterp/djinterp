/*******************************************************************************
* djinterp [re_std]                                                remainder.hpp
*
* the remainder functions:
*   fmod, remainder and remquo.
*
*   TWO REMAINDERS. All three give _dividend - n * _divisor, exactly. For fmod,
* n is the quotient cut toward zero, so the result has the dividend's sign and
* is smaller than the divisor. For remainder and remquo, n is the nearest
* integer, an even one on a tie, so the result is at most half the divisor and
* may be of either sign: fmod(5, 3) is 2 and remainder(5, 3) is -1.
*
*   re_std's OWN, for constexpr: std has that from C++23 and re_std from C++14.
* A dividend 2 to the 1000 times the divisor takes a thousand steps, well inside
* what compilers allow a constant expression.
*
*   A DIVISOR OF ZERO OR AN INFINITE DIVIDEND is a domain error: a NaN at run
* time, and no constant expression.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fmod, remainder and remquo, part of re_std's
* <cmath>.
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
* path:      /inc/re_std/cpp/cmath/remainder.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  REMAINDER
    ---------
3.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_REMAINDER_HPP
#define RE_STD_CMATH_REMAINDER_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_divide


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Divides and keeps the remainder of the quotient cut toward zero.
     *
     * @param[in] _dividend  what to divide.
     * @param[in] _divisor   what to divide by.
     * @return the remainder, exact, with _dividend's sign.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_fmod(
        Float _dividend,
        Float _divisor
    ) RE_STD_NOEXCEPT
    {
        const Float zero     = static_cast<Float>(0);
        const Float largest  = (numeric_limits<Float>::max)();
        const bool  negative = internal::constant_signbit(_dividend);
        const bool  inverse  = internal::constant_signbit(_divisor);
        const Float dividend = negative ? -_dividend : _dividend;
        const Float divisor  = inverse ? -_divisor : _divisor;

        // a NaN comes back as it is
        if (_dividend != _dividend)
        {
            return _dividend;
        }

        if (_divisor != _divisor)
        {
            return _divisor;
        }

        // a domain error: the division is invalid, and the compiler says so
        if ( (dividend > largest) ||
             (divisor == zero) )
        {
            return (dividend - dividend) / (divisor - divisor);
        }

        // an infinity goes into nothing finite
        if (divisor > largest)
        {
            return _dividend;
        }

        unsigned    quotient = 0u;
        const Float rest     = internal::constant_divide(dividend,
                                                         divisor,
                                                         quotient);

        return negative ? -rest : rest;
    }

    /**
     * @brief Divides and keeps the remainder of the quotient rounded to
     *        nearest, halves to even.
     *
     * @param[in]  _dividend  what to divide.
     * @param[in]  _divisor   what to divide by.
     * @param[out] _quotient  receives the quotient's sign and its low three
     *                        bits.
     * @return the remainder, exact; a zero has _dividend's sign.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_remquo(
        Float _dividend,
        Float _divisor,
        int*  _quotient
    ) RE_STD_NOEXCEPT
    {
        const Float zero     = static_cast<Float>(0);
        const Float largest  = (numeric_limits<Float>::max)();
        const bool  negative = internal::constant_signbit(_dividend);
        const bool  inverse  = internal::constant_signbit(_divisor);
        const bool  opposite = (inverse != negative);
        const Float dividend = negative ? -_dividend : _dividend;
        const Float divisor  = inverse ? -_divisor : _divisor;

        *_quotient = 0;

        // a NaN comes back as it is
        if (_dividend != _dividend)
        {
            return _dividend;
        }

        if (_divisor != _divisor)
        {
            return _divisor;
        }

        // a domain error: the division is invalid, and the compiler says so
        if ( (dividend > largest) ||
             (divisor == zero) )
        {
            return (dividend - dividend) / (divisor - divisor);
        }

        // an infinity goes into nothing finite
        if (divisor > largest)
        {
            return _dividend;
        }

        unsigned quotient = 0u;
        Float    rest     = internal::constant_divide(dividend,
                                                      divisor,
                                                      quotient);

        // past the half, or at it with an odd quotient, the next one is nearer
        if ( (rest > (divisor - rest)) ||
             ( (rest == (divisor - rest)) &&
               ((quotient % 2u) != 0u) ) )
        {
            rest     -= divisor;
            quotient += 1u;
        }

        const int low = static_cast<int>(quotient % 8u);

        *_quotient = opposite ? -low : low;

        return negative ? -rest : rest;
    }

    /**
     * @brief Divides as constant_remquo does and drops the quotient.
     *
     * @param[in] _dividend  what to divide.
     * @param[in] _divisor   what to divide by.
     * @return the remainder.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_remainder(
        Float _dividend,
        Float _divisor
    ) RE_STD_NOEXCEPT
    {
        int quotient = 0;

        return internal::constant_remquo(_dividend,
                                         _divisor,
                                         &quotient);
    }

}  // internal


//==============================================================================
// 2.  REMAINDER
//==============================================================================

/**
 * @brief Divides and returns the remainder of the quotient cut toward zero.
 *
 * @param[in] _dividend  what to divide.
 * @param[in] _divisor   what to divide by.
 * @return the remainder, exact, with _dividend's sign.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
fmod(
    First  _dividend,
    Second _divisor
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_fmod(static_cast<float_type>(_dividend),
                                  static_cast<float_type>(_divisor))
        : internal::libm::fmod(static_cast<float_type>(_dividend),
                               static_cast<float_type>(_divisor));
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Divides and returns the remainder of the quotient rounded to nearest,
 *        halves to even.
 *
 * @param[in] _dividend  what to divide.
 * @param[in] _divisor   what to divide by.
 * @return the remainder, exact; at most half of _divisor either way.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
remainder(
    First  _dividend,
    Second _divisor
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_remainder(static_cast<float_type>(_dividend),
                                       static_cast<float_type>(_divisor))
        : internal::libm::remainder(static_cast<float_type>(_dividend),
                                    static_cast<float_type>(_divisor));
}

/**
 * @brief Divides as remainder does, and gives the low bits of the quotient too.
 *
 * @param[in]  _dividend  what to divide.
 * @param[in]  _divisor   what to divide by.
 * @param[out] _quotient  receives the quotient's sign and at least its low
 *                        three bits.
 * @return the remainder, exact.
 */
template<typename First,
         typename Second>
RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
remquo(
    First  _dividend,
    Second _divisor,
    int*   _quotient
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_remquo(static_cast<float_type>(_dividend),
                                    static_cast<float_type>(_divisor),
                                    _quotient)
        : internal::libm::remquo(static_cast<float_type>(_dividend),
                                 static_cast<float_type>(_divisor),
                                 _quotient);
}

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 3.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // fmodf / fmodl / remainderf / remainderl / remquof / remquol
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::fmodf;
    using ::fmodl;
    using ::remainderf;
    using ::remainderl;
    using ::remquof;
    using ::remquol;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_REMAINDER_HPP
