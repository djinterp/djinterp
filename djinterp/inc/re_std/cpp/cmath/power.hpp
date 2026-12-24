/*******************************************************************************
* djinterp [re_std]                                                    power.hpp
*
* the power and root functions:
*   cbrt, pow and sqrt. hypot has a header of its own.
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
*   sqrt IS CORRECTLY ROUNDED EVERYWHERE, as IEEE 754 asks, so its two halves
* agree to the last bit.
*
*   BACK-PORT: std has cbrt from C++11, and re_std from C++98.
*
*   pow(2.0f, 3) IS A double AT EVERY LEVEL, as std has it from C++11. At C++98
* std's own gives a float.
*
* HOW TO USE
* ----------
*   Include this header for re_std::cbrt, pow and sqrt, part of re_std's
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
* path:      /inc/re_std/cpp/cmath/power.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POWERS AND ROOTS
    ----------------
2.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_POWER_HPP
#define RE_STD_CMATH_POWER_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_result
#include "./kernel_power.hpp"     // kernel::*


namespace re_std
{


//==============================================================================
// 1.  POWERS AND ROOTS
//==============================================================================

/**
 * @brief Raises a value to a power.
 *
 * @param[in] _base      the base; negative only for a whole _exponent.
 * @param[in] _exponent  the exponent.
 * @return _base to the _exponent; 1 where _exponent is 0 or _base is 1, even
 *         beside a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
pow(
    First  _base,
    Second _exponent
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    const float_type base     = static_cast<float_type>(_base);
    const float_type exponent = static_cast<float_type>(_exponent);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(
              internal::kernel::pow<float_type>(base,
                                                exponent),
              base,
              exponent)
        : internal::libm::pow(base,
                              exponent);
}

/**
 * @brief Takes the square root.
 *
 * @param[in] _value  the value; not negative.
 * @return the root, correctly rounded; a zero as it is.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
sqrt(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::sqrt<float_type>(value),
                                    value,
                                    value)
        : internal::libm::sqrt(value);
}

#if RE_STD_HAS_C99_MATH

/**
 * @brief Takes the cube root.
 *
 * @param[in] _value  the value, of either sign.
 * @return the root, with the sign of _value.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<Number>::type
cbrt(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    const float_type value = static_cast<float_type>(_value);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(internal::kernel::cbrt<float_type>(value),
                                    value,
                                    value)
        : internal::libm::cbrt(value);
}

#endif  // RE_STD_HAS_C99_MATH


//==============================================================================
// 2.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // cbrtf / cbrtl / powf / powl / sqrtf / sqrtl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::cbrtf;
    using ::cbrtl;
    using ::powf;
    using ::powl;
    using ::sqrtf;
    using ::sqrtl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_POWER_HPP
