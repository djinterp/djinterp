/*******************************************************************************
* djinterp [re_std]                                               hyperbolic.hpp
*
* the hyperbolic functions:
*   acosh, asinh, atanh, cosh, sinh and tanh.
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
*   BACK-PORT: std has the three inverses from C++11, and re_std from C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::acosh, asinh, atanh, cosh, sinh and tanh,
* part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/hyperbolic.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HYPERBOLIC FUNCTIONS
    --------------------
2.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_HYPERBOLIC_HPP
#define RE_STD_CMATH_HYPERBOLIC_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_result
#include "./kernel_hyperbolic.hpp"  // kernel::*


namespace re_std
{


//==============================================================================
// 1.  HYPERBOLIC FUNCTIONS
//==============================================================================

/**
 * @brief Takes the hyperbolic cosine.
 *
 * @param[in] _value  the value.
 * @return the result, at least 1.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
cosh(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::cosh<float_type>(value),
                                    value,
                                    value)
        : internal::libm::cosh(value);
}

/**
 * @brief Takes the hyperbolic sine.
 *
 * @param[in] _value  the value.
 * @return the result.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
sinh(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::sinh<float_type>(value),
                                    value,
                                    value)
        : internal::libm::sinh(value);
}

/**
 * @brief Takes the hyperbolic tangent.
 *
 * @param[in] _value  the value.
 * @return the result, from -1 to 1.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
tanh(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::tanh<float_type>(value),
                                    value,
                                    value)
        : internal::libm::tanh(value);
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Takes the inverse hyperbolic cosine.
 *
 * @param[in] _value  the value; at least 1.
 * @return the result, not negative.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
acosh(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::acosh<float_type>(value),
                                    value,
                                    value)
        : internal::libm::acosh(value);
}

/**
 * @brief Takes the inverse hyperbolic sine.
 *
 * @param[in] _value  the value.
 * @return the result.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
asinh(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::asinh<float_type>(value),
                                    value,
                                    value)
        : internal::libm::asinh(value);
}

/**
 * @brief Takes the inverse hyperbolic tangent.
 *
 * @param[in] _value  the value; from -1 to 1.
 * @return the result; an infinity at either end.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
atanh(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::atanh<float_type>(value),
                                    value,
                                    value)
        : internal::libm::atanh(value);
}

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 2.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // acoshf / acoshl / asinhf / asinhl / atanhf / atanhl / coshf / coshl /
    // sinhf / sinhl / tanhf / tanhl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::acoshf;
    using ::acoshl;
    using ::asinhf;
    using ::asinhl;
    using ::atanhf;
    using ::atanhl;
    using ::coshf;
    using ::coshl;
    using ::sinhf;
    using ::sinhl;
    using ::tanhf;
    using ::tanhl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_HYPERBOLIC_HPP
