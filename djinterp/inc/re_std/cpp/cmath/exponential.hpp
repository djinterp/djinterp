/*******************************************************************************
* djinterp [re_std]                                              exponential.hpp
*
* the exponential and logarithmic functions:
*   exp, exp2, expm1, log, log10, log1p and log2.
*
*   TWO HALVES. At run time each is the C library's function, whose last digit
* is the library's own business and differs between libraries. In a constant
* expression, where no library can be called, it is a kernel in pure arithmetic
* from djinterp's math module, correctly rounded but where the exact value lies
* within the kernel's error of a midpoint. So a constant and a run-time call can
* differ in the last place, as they do in any compiler that folds such calls.
*
*   constexpr FROM C++14, on every compiler that has is_constant_evaluated. std
* asks it from C++26. A result std would report an error for, a NaN from numbers
* or an overflow, is no constant expression.
*
*   BACK-PORT: std has exp2, expm1, log1p and log2 from C++11, and re_std from
* C++98.
*
*   expm1 AND log1p ARE FOR SMALL VALUES: exp(x) - 1 loses every digit x has
* below the precision of 1, and expm1(x) loses none.
*
* HOW TO USE
* ----------
*   Include this header for re_std::exp, exp2, expm1, log, log10, log1p and
* log2, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/exponential.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EXPONENTIALS AND LOGARITHMS
    ---------------------------
2.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_EXPONENTIAL_HPP
#define RE_STD_CMATH_EXPONENTIAL_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_result
#include "./kernel_exponential.hpp"  // kernel::*


namespace re_std
{


//==============================================================================
// 1.  EXPONENTIALS AND LOGARITHMS
//==============================================================================

/**
 * @brief Raises e to a power.
 *
 * @param[in] _value  the exponent.
 * @return e to the _value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
exp(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::exp<float_type>(value),
                                    value,
                                    value)
        : internal::libm::exp(value);
}

/**
 * @brief Takes the natural logarithm.
 *
 * @param[in] _value  the value; not negative.
 * @return the logarithm; minus infinity for a zero.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
log(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::log<float_type>(value),
                                    value,
                                    value)
        : internal::libm::log(value);
}

/**
 * @brief Takes the logarithm to base 10.
 *
 * @param[in] _value  the value; not negative.
 * @return the logarithm; minus infinity for a zero.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
log10(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::log10<float_type>(value),
                                    value,
                                    value)
        : internal::libm::log10(value);
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Raises 2 to a power.
 *
 * @param[in] _value  the exponent.
 * @return 2 to the _value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
exp2(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::exp2<float_type>(value),
                                    value,
                                    value)
        : internal::libm::exp2(value);
}

/**
 * @brief Raises e to a power and takes 1 away, without losing a small result.
 *
 * @param[in] _value  the exponent.
 * @return e to the _value, minus 1.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
expm1(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::expm1<float_type>(value),
                                    value,
                                    value)
        : internal::libm::expm1(value);
}

/**
 * @brief Takes the natural logarithm of 1 plus a value, without losing a small
 *        one.
 *
 * @param[in] _value  what to add to 1; at least -1.
 * @return log(1 + _value).
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
log1p(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::log1p<float_type>(value),
                                    value,
                                    value)
        : internal::libm::log1p(value);
}

/**
 * @brief Takes the logarithm to base 2.
 *
 * @param[in] _value  the value; not negative.
 * @return the logarithm; minus infinity for a zero.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
log2(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::log2<float_type>(value),
                                    value,
                                    value)
        : internal::libm::log2(value);
}

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 2.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // expf / expl / exp2f / exp2l / expm1f / expm1l / logf / logl / log10f /
    // log10l / log1pf / log1pl / log2f / log2l
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::expf;
    using ::expl;
    using ::exp2f;
    using ::exp2l;
    using ::expm1f;
    using ::expm1l;
    using ::logf;
    using ::logl;
    using ::log10f;
    using ::log10l;
    using ::log1pf;
    using ::log1pl;
    using ::log2f;
    using ::log2l;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_EXPONENTIAL_HPP
