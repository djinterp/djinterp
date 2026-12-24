/*******************************************************************************
* djinterp [re_std]                                           representation.hpp
*
* the functions that take a number apart and put it together:
*   frexp, ilogb, ldexp, logb, modf, scalbln and scalbn. C counts them among the
* exponential functions; none of them computes one. Each reads or changes the
* exponent, and all but a subnormal result is exact.
*
*   re_std's OWN, for constexpr: std has that from C++23 and re_std from C++14.
*
*   A SUBNORMAL RESULT OF ldexp IS ROUNDED ONCE, in a constant expression too:
* halving step by step would round at every step below the least normal value.
*
*   ldexp AND scalbn ARE ONE FUNCTION wherever the radix is two, which is
* everywhere re_std runs. OVERFLOW gives an infinity at run time and is no
* constant expression, and so is logb of zero.
*
* HOW TO USE
* ----------
*   Include this header for re_std::frexp, ilogb, ldexp, logb, modf, scalbln and
* scalbn, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/representation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  TAKING APART
    ------------
3.  PUTTING TOGETHER
    ----------------
4.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_REPRESENTATION_HPP
#define RE_STD_CMATH_REPRESENTATION_HPP 1

// re_std
#include "../../config.hpp"                     // RE_STD_* configuration
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "../type_traits/type_identity.hpp"      // type_identity
#include "./cmath_internal.hpp"                  // promoted, libm,
                                                 // constant_frexp,
                                                 // constant_ldexp


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Takes any value apart into a fraction and a power of two.
     *
     * @param[in]  _value     the value.
     * @param[out] _exponent  receives the power of two; 0 for a zero, an
     *                        infinity or a NaN.
     * @return the fraction, from one half up to but not one in magnitude.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_split(
        Float _value,
        int*  _exponent
    ) RE_STD_NOEXCEPT
    {
        const bool  negative  = internal::constant_signbit(_value);
        const Float magnitude = negative ? -_value : _value;

        *_exponent = 0;

        // a zero, an infinity or a NaN is its own fraction
        if ( (magnitude == static_cast<Float>(0)) ||
             (!(magnitude <= (numeric_limits<Float>::max)())) )
        {
            return _value;
        }

        int         exponent = 0;
        const Float fraction = internal::constant_frexp(magnitude, exponent);

        *_exponent = exponent;

        return negative ? -fraction : fraction;
    }

    /**
     * @brief Gives a value's exponent as an integer.
     *
     * @param[in] _value  the value.
     * @return the exponent e for which _value is 2 to the e times a number from
     *         1 up to 2; FP_ILOGBNAN for a NaN, FP_ILOGB0 for a zero, the
     *         greatest int for an infinity.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    int
    constant_ilogb(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        const Float magnitude = internal::constant_signbit(_value)
                                    ? -_value
                                    : _value;

        if (_value != _value)
        {
            return FP_ILOGBNAN;
        }

        if (magnitude == static_cast<Float>(0))
        {
            return FP_ILOGB0;
        }

        if (magnitude > (numeric_limits<Float>::max)())
        {
            return (numeric_limits<int>::max)();
        }

        int exponent = 0;

        internal::constant_frexp(magnitude, exponent);

        return exponent - 1;
    }

    /**
     * @brief Gives a value's exponent as a floating-point value.
     *
     * @param[in] _value  the value.
     * @return the exponent e for which _value is 2 to the e times a number from
     *         1 up to 2.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_logb(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        const Float magnitude = internal::constant_signbit(_value)
                                    ? -_value
                                    : _value;

        // a NaN comes back as it is, and an infinity positive
        if (!(magnitude <= (numeric_limits<Float>::max)()))
        {
            return magnitude;
        }

        // the pole: a division by zero, which the compiler reports
        if (magnitude == static_cast<Float>(0))
        {
            return static_cast<Float>(-1) / magnitude;
        }

        int exponent = 0;

        internal::constant_frexp(magnitude, exponent);

        return static_cast<Float>(exponent - 1);
    }

    /**
     * @brief Splits a value into its integer part and its fraction.
     *
     * @param[in]  _value  the value.
     * @param[out] _whole  receives the integer part, with the sign of _value.
     * @return the fraction, with the sign of _value; the subtraction is exact.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_modf(
        Float  _value,
        Float* _whole
    ) RE_STD_NOEXCEPT
    {
        const bool  negative = internal::constant_signbit(_value);
        const Float whole    = internal::constant_trunc(_value);
        const Float zero     = static_cast<Float>(0);

        *_whole = whole;

        // a NaN is both of its parts
        if (_value != _value)
        {
            return _value;
        }

        // an integer or an infinity has a zero of its sign for its fraction
        if (_value == whole)
        {
            return negative ? -zero : zero;
        }

        return _value - whole;
    }

}  // internal


//==============================================================================
// 2.  TAKING APART
//==============================================================================

/**
 * @brief Splits a value into a fraction and a power of two.
 *
 * @param[in]  _value     the value.
 * @param[out] _exponent  receives the power of two; 0 for a zero.
 * @return the fraction, in magnitude from one half up to but not one, so that
 *         it times 2 to the *_exponent is _value; a zero, an infinity or a NaN
 *         as it is.
 */
template<typename Number>
RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
frexp(
    Number _value,
    int*   _exponent
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_split(static_cast<float_type>(_value),
                                   _exponent)
        : internal::libm::frexp(static_cast<float_type>(_value),
                                _exponent);
}

/**
 * @brief Splits a value into its integer part and its fraction.
 *
 * @note    The type is the pointer's alone, as an overload set with one pointer
 *          type each would have it, so modf(3, &whole) is a call.
 *
 * @param[in]  _value  the value.
 * @param[out] _whole  receives the integer part, with the sign of _value.
 * @return the fraction, with the sign of _value.
 */
template<typename Float>
RE_STD_CONSTEXPR_CPP14
typename enable_if<is_floating_point<Float>::value, Float>::type
modf(
    typename type_identity<Float>::type _value,
    Float*                              _whole
) RE_STD_NOEXCEPT
{
    return re_std::is_constant_evaluated()
        ? internal::constant_modf(_value,
                                  _whole)
        : internal::libm::modf(_value,
                               _whole);
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Gives a value's exponent as an integer.
 *
 * @param[in] _value  the value.
 * @return floor(log2(|_value|)); FP_ILOGB0 for a zero, FP_ILOGBNAN for a NaN,
 *         the greatest int for an infinity.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::result_if_promoted<int, Number>::type
ilogb(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_ilogb(static_cast<float_type>(_value))
        : internal::libm::ilogb(static_cast<float_type>(_value));
}

/**
 * @brief Gives a value's exponent as a floating-point value.
 *
 * @param[in] _value  the value.
 * @return floor(log2(|_value|)); minus infinity for a zero.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
logb(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_logb(static_cast<float_type>(_value))
        : internal::libm::logb(static_cast<float_type>(_value));
}

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 3.  PUTTING TOGETHER
//==============================================================================

/**
 * @brief Multiplies a value by a power of two, rounding once at most.
 *
 * @param[in] _value     the value.
 * @param[in] _exponent  the power of two.
 * @return _value times 2 to the _exponent.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
ldexp(
    Number _value,
    int    _exponent
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_ldexp(static_cast<float_type>(_value),
                                   _exponent)
        : internal::libm::ldexp(static_cast<float_type>(_value),
                                _exponent);
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Multiplies a value by a power of FLT_RADIX, given as a long.
 *
 * @param[in] _value     the value.
 * @param[in] _exponent  the power of two.
 * @return _value times 2 to the _exponent.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
scalbln(
    Number _value,
    long   _exponent
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_ldexp(static_cast<float_type>(_value),
                                   _exponent)
        : internal::libm::scalbln(static_cast<float_type>(_value),
                                  _exponent);
}

/**
 * @brief Multiplies a value by a power of FLT_RADIX, which is two.
 *
 * @param[in] _value     the value.
 * @param[in] _exponent  the power of two.
 * @return _value times 2 to the _exponent.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
scalbn(
    Number _value,
    int    _exponent
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_ldexp(static_cast<float_type>(_value),
                                   _exponent)
        : internal::libm::scalbn(static_cast<float_type>(_value),
                                 _exponent);
}

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 4.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // frexpf / frexpl / ilogbf / ilogbl / ldexpf / ldexpl / logbf / logbl /
    // modff / modfl / scalblnf / scalblnl / scalbnf / scalbnl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::frexpf;
    using ::frexpl;
    using ::ilogbf;
    using ::ilogbl;
    using ::ldexpf;
    using ::ldexpl;
    using ::logbf;
    using ::logbl;
    using ::modff;
    using ::modfl;
    using ::scalblnf;
    using ::scalblnl;
    using ::scalbnf;
    using ::scalbnl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_REPRESENTATION_HPP
