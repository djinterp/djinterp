/*******************************************************************************
* djinterp [re_std]                                           classification.hpp
*
* the floating-point classification functions:
*   fpclassify, isfinite, isinf, isnan, isnormal and signbit.
*
*   BACK-PORT: std has them as functions from C++11 and constexpr from C++23.
* re_std has them from C++98, and constexpr from C++11.
*
*   FUNCTIONS, NOT MACROS. C spells these as macros, and <cmath> takes the
* macros away. Include <cmath> or this header, not <math.h>, and the names are
* functions in every order of includes.
*
*   AN INTEGER IS CLASSIFIED AS THE double IT CONVERTS TO, so isnan(1) is a call
* and not an ambiguity.
*
*   -ffast-math TELLS THE COMPILER THERE ARE NO NaNs, and it answers isnan with
* false. That is the flag's meaning, for std's functions too.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fpclassify, isfinite, isinf, isnan, isnormal
* and signbit, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/classification.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  CLASSIFICATION
    --------------
*/

#ifndef RE_STD_CMATH_CLASSIFICATION_HPP
#define RE_STD_CMATH_CLASSIFICATION_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_signbit

#if RE_STD_HAS_C99_MATH


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Tells whether a value is a NaN, which is unequal to itself.
     *
     * @param[in] _value  the value.
     * @return true if it is.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isnan(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return _value != _value;
    }

    /**
     * @brief Tells whether a value is finite.
     *
     * @param[in] _value  the value.
     * @return true if it lies between the least and the greatest finite value;
     *         a NaN is in no range.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isfinite(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return ( (_value <= (numeric_limits<Float>::max)())  &&
                 (_value >= -(numeric_limits<Float>::max)()) );
    }

    /**
     * @brief Tells whether a value is an infinity.
     *
     * @param[in] _value  the value.
     * @return true if it is past every finite value.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isinf(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return ( (_value > (numeric_limits<Float>::max)())  ||
                 (_value < -(numeric_limits<Float>::max)()) );
    }

    /**
     * @brief Tells whether a value is normal.
     *
     * @param[in] _value  the value.
     * @return true if it is finite and no smaller than the least normal value.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_isnormal(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return ( (internal::constant_isfinite(_value))         &&
                 ( (_value >= (numeric_limits<Float>::min)()) ||
                   (_value <= -(numeric_limits<Float>::min)()) ) );
    }

    /**
     * @brief Gives a value's class.
     *
     * @param[in] _value  the value.
     * @return one of <cmath>'s five FP_ macros.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    int
    constant_fpclassify(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return internal::constant_isnan(_value)
            ? FP_NAN
            : ( internal::constant_isinf(_value)
                  ? FP_INFINITE
                  : ( (_value == static_cast<Float>(0))
                        ? FP_ZERO
                        : ( internal::constant_isnormal(_value)
                              ? FP_NORMAL
                              : FP_SUBNORMAL ) ) );
    }

}  // internal


//==============================================================================
// 2.  CLASSIFICATION
//==============================================================================

/**
 * @brief Gives a value's class.
 *
 * @param[in] _value  the value.
 * @return FP_INFINITE, FP_NAN, FP_NORMAL, FP_SUBNORMAL or FP_ZERO.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<int, Number>::type
fpclassify(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_fpclassify(static_cast<float_type>(_value))
        : internal::libm::fpclassify(static_cast<float_type>(_value));
}

/**
 * @brief Tells whether a value is finite: a zero, a subnormal or a normal
 *        number.
 *
 * @param[in] _value  the value.
 * @return true if it is neither an infinity nor a NaN.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, Number>::type
isfinite(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isfinite(static_cast<float_type>(_value))
        : internal::libm::isfinite(static_cast<float_type>(_value));
}

/**
 * @brief Tells whether a value is an infinity, of either sign.
 *
 * @param[in] _value  the value.
 * @return true if it is.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, Number>::type
isinf(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isinf(static_cast<float_type>(_value))
        : internal::libm::isinf(static_cast<float_type>(_value));
}

/**
 * @brief Tells whether a value is a NaN.
 *
 * @param[in] _value  the value.
 * @return true if it is.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, Number>::type
isnan(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isnan(static_cast<float_type>(_value))
        : internal::libm::isnan(static_cast<float_type>(_value));
}

/**
 * @brief Tells whether a value is normal: finite, not zero and not subnormal.
 *
 * @param[in] _value  the value.
 * @return true if it is.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, Number>::type
isnormal(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_isnormal(static_cast<float_type>(_value))
        : internal::libm::isnormal(static_cast<float_type>(_value));
}

/**
 * @brief Tells whether the sign bit is set, for zeros, infinities and NaNs too.
 *
 * @param[in] _value  the value.
 * @return true if it is: for -0.0, where _value < 0 is false.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::result_if_promoted<bool, Number>::type
signbit(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_signbit(static_cast<float_type>(_value))
        : internal::libm::signbit(static_cast<float_type>(_value));
}

}  // re_std

#endif  // RE_STD_HAS_C99_MATH


#endif  // RE_STD_CMATH_CLASSIFICATION_HPP
